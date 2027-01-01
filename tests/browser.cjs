// Optional smoke test of the actual installed site. No listening port required.
const { chromium, firefox } = require("playwright-core");
const assert = require("node:assert/strict");
const { readdirSync } = require("node:fs");
const { resolve } = require("node:path");
const { pathToFileURL } = require("node:url");

const root = resolve(process.argv[2] || "build/html");
const files = new Map(readdirSync(root, { recursive: true }).map(name =>
  ["/play/" + name.replaceAll("\\", "/"), resolve(root, name)]));
const site = "https://game.test/play/index.html";

async function check(browser) {
  const page = await browser.newPage({ viewport: { width: 1000, height: 640 } });
  const errors = [];
  page.on("pageerror", error => errors.push(error.message));
  let missing = false;
  await page.route("https://game.test/**", route => {
    const path = new URL(route.request().url()).pathname;
    if (!files.has(path) || (missing && path.endsWith("/snow.png")))
      return route.fulfill({ status: 404 });
    return route.fulfill({ path: files.get(path) });
  });

  // Control the browser clock and read rendered text without exporting game internals.
  await page.addInitScript(() => {
    // Keep the Story route reproducible when std::random_device seeds rival and fish placement.
    Crypto.prototype.getRandomValues = bytes => bytes.fill(3);
    // Observe real buffer sources in the embedded player, including the score
    // continuing across footsteps and bites and the pause on focus loss.
    window.sounds = [];
    const source = AudioBufferSourceNode.prototype;
    const { start, stop } = source;
    source.start = function (...args) {
      window.sounds.push({ seconds: this.buffer.duration, loop: this.loop });
      if (Math.abs(this.buffer.duration - 6.635) < .001) {
        window.wind = this;
        this.addEventListener("ended", () => {
          if (window.wind === this) window.wind = null;
        });
      }
      window.context = this.context;
      return start.apply(this,args);
    };
    source.stop = function (...args) {
      if (this === window.wind) window.wind = null;
      return stop.apply(this,args);
    };
    const ctx = CanvasRenderingContext2D.prototype;
    const { fillText, clearRect, drawImage } = ctx;
    // Inspect the actual tile destination after the camera translation.
    window.tileOrigins = [];
    let newFrame = false;
    ctx.drawImage = function (image, ...args) {
      // The cub uses the same bear sheet at a smaller scale on both platforms.
      if (image.naturalWidth === 384 && args[6] < 64)
        window.cubX = args[4] + args[6] / 2;
      if (newFrame && image.width === 256 && image.height === 256 && args.length === 8) {
        const { e, f } = this.getTransform();
        window.tileOrigins.push([e + args[4], f + args[5]]);
        newFrame = false;
      }
      return drawImage.call(this, image, ...args);
    };
    window.labels = [];
    ctx.clearRect = function (...args) {
      if (this.canvas.id === "game") {
        window.labels = [];
        window.cubX = null;
        newFrame = true;
      }
      return clearRect.apply(this, args);
    };
    ctx.fillText = function (text, ...args) {
      if (this.canvas.id === "game") window.labels.push(text);
      return fillText.call(this, text, ...args);
    };
    let time = 0, render;
    window.requestAnimationFrame = callback => { render = callback; return 1; };
    window.step = (count = 1) => {
      for (let i = 0; i < count; ++i) render(time += 100);
      return window.labels.join("\n");
    };
  });

  await page.setContent('<button>Outside</button><iframe width="960" height="540" allowfullscreen src="' + site + '"></iframe>');
  const game = page.frames()[1];
  const ready = frame => frame.waitForSelector("#cover[hidden]", { state: "attached", timeout: 10000 });
  await ready(game);
  const step = (count = 1) => game.evaluate(n => window.step(n), count);
  const press = async key => { await page.keyboard.press(key); return step(); };
  const click = async (x, y) => {
    await game.locator("#game").click({ position: { x, y } });
    return step();
  };
  assert.match(await step(), /Two bears/);
  await game.locator("#game").focus();
  const help = await press("3");
  assert.match(help, /How to play/);
  for (const key of ["W", "A", "S", "D", "E", "R", "Q", "Space", "Esc", "M", "F"]) {
    assert.ok(help.split("\n").includes(key), "Missing keycap " + key);
  }
  assert.match(help, /Your cub eats first/);
  assert.match(help, /E\nSurvival only +\/ +Eat a stored fish/);
  assert.match(help, /Hold/);
  assert.match(help, /automatically at 25/);
  assert.equal(help.split("\n").filter(label => label === "Q").length, 1);
  await game.locator("#game").click({ position: { x: 650, y: 470 } });
  assert.match(await step(), /Unmute/);
  await press("m");
  assert.match(await press("Escape"), /Fullscreen/);
  assert.match(await click(755, 510), /Sound off/);
  assert.match(await click(755, 510), /Sound on/);
  assert.match(await press("m"), /Sound off/);
  assert.match(await press("m"), /Sound on/);
  await game.locator("#game").click({ position: { x: 700, y: 159 } });
  const storyOnly = text => assert.doesNotMatch(text, /\b(E|Stored|XP|Level|Ready)\b|Rivals defeated|Fish caught/i);
  const intro = await step();
  assert.match(intro, /Your first winter/);
  assert.match(intro, /Extra fish restore stamina/);
  storyOnly(intro);
  await game.locator("#game").click({ position: { x: 420, y: 420 } });
  const start = await step();
  assert.match(start, /Chapter 1 \/ 3/);
  assert.match(start, /Feed your cub/);
  storyOnly(start);
  const soundState = expected => game.waitForFunction(
    state => window.context?.state === state, expected, { polling: 50, timeout: 5000 });
  await soundState("running");
  await press("m");
  await soundState("suspended");
  await press("m");
  await soundState("running");
  const beside = await game.evaluate(() => window.cubX);
  assert.ok(Number.isFinite(beside), "Missing cub beside adult");
  for (const key of ["d", "s", "w", "a"]) {
    await page.keyboard.press(key);
    await step(5);
    if (key === "d") {
      const behind = await game.evaluate(() => window.cubX);
      assert.ok(Number.isFinite(behind) && behind < beside, "Cub did not fall in behind");
    }
  }
  await page.keyboard.down("s");
  await step(4);
  const origins = await game.evaluate(() => window.tileOrigins);
  for (const axis of [0, 1]) {
    const offsets = origins.map(pair => pair[axis]);
    assert.ok(new Set(offsets).size > 1, "Camera did not move");
    assert.ok(offsets.every(Number.isInteger), "Fractional tile coordinates: " + offsets);
  }
  await page.click("button");
  await page.keyboard.up("s");
  const paused = await step();
  assert.match(paused, /Paused/);
  await soundState("suspended");
  storyOnly(paused);
  assert.equal(await step(20), paused);
  await game.locator("#game").focus();
  assert.doesNotMatch(await press("Space"), /Paused/);
  await soundState("running");
  const loss = await step(1100);
  assert.match(loss, /first winter together ended early/);
  assert.match(loss, /Retry chapter/);
  assert.match(loss, /Start over/);
  storyOnly(loss);
  assert.equal(await press("r"), loss);
  assert.match(await press("Enter"), /Chapter 1 \/ 3/);
  assert.ok(await game.evaluate(() => !window.wind), "Previous chapter's wind carried over into retry");
  assert.match(await step(1100), /Retry chapter/);
  await game.locator("#game").click({ position: { x: 530, y: 496 } });
  assert.match(await step(), /Chapter 1 \/ 3/);
  assert.ok(await game.evaluate(() => !window.wind), "Previous chapter's wind carried over into a new run");
  const walk = async (key, tiles) => {
    await page.keyboard.down(key);
    const text = await step(tiles * 3);
    await page.keyboard.up(key);
    return text;
  };
  const hungry = await press("e");
  assert.match(hungry, /Cub\nHungry\nYou\nHungry/);
  assert.doesNotMatch(hungry, /Catch a fish for your cub first/);
  storyOnly(hungry);
  const cub = await walk("d", 3);
  assert.match(cub, /Cub\nFed\nYou\nHungry/);
  assert.match(cub, /^Cub fed!$/m);
  assert.match(cub, /Left 6 tiles +\/ +Down 1/);
  storyOnly(cub);
  await walk("a", 6);
  const eaten = await walk("s", 1);
  assert.match(eaten, /Cub\nFed\nYou\nFed/);
  assert.match(eaten, /Return to the gold house/);
  assert.match(eaten, /^You ate!$/m);
  storyOnly(eaten);
  assert.match(await press("e"), /^You ate!$/m);
  await walk("w", 1);
  assert.match(await press("q"), /Return to the gold house/);
  assert.match(await walk("d", 3), /Hold Q to hibernate/);
  await page.keyboard.down("q");
  assert.match(await step(2), /Keep holding Q/);
  assert.match(await step(55), /The Melt/);
  await page.keyboard.up("q");
  const sounds = await game.evaluate(() => window.sounds);
  assert.ok(sounds.some(s => s.loop && s.seconds === 36), "Score never started");
  assert.ok(sounds.filter(s => !s.loop && Math.abs(s.seconds - .73) < .001).length >= 2, "Missing bites");
  for (const length of [.5, 1.077, .592, 6.635])
    assert.ok(sounds.some(s => Math.abs(s.seconds - length) < .001), "Missing effect " + length);
  assert.match(await press("Space"), /Choose one fish/);
  await press("Space");
  await soundState("suspended");
  assert.ok(await game.evaluate(() => !!window.wind), "Pause should preserve the winter wind");
  await press("Escape");
  assert.ok(await game.evaluate(() => !window.wind), "Winter wind resumed in the menu");
  const survival = await press("2");
  assert.match(survival, /Ten winters/);
  assert.match(survival, /E\nEat for stamina/);
  const winter = await press("Enter");
  assert.match(winter, /Year 1 \/ 10/);
  assert.match(winter, /Stored +0/);
  assert.match(await press("e"), /Catch a fish for your cub first/);
  assert.match(await press("Space"), /Level .*XP .*[\s\S]*E +Eat/);
  assert.match(await click(695, 346), /Two bears/);

  // Follow the marked fish and cub. Numbers wait for the next fish in 100 ms frames.
  const chapter = async (...route) => {
    for (const part of route) {
      if (typeof part === "number") await step(part);
      else for (const key of part) {
        await page.keyboard.press(key);
        await step(3);
      }
    }
    await page.keyboard.down("q");
    const result = await step(54);
    await page.keyboard.up("q");
    return result;
  };
  const firstWinter = async () => {
    await press("1");
    await press("Enter");
    assert.match(await chapter("dddaaaaaasdddw"), /The Melt/);
  };
  await firstWinter();
  assert.match(await click(741, 395), /Two bears/); // End of "Leave run".
  await firstWinter();
  assert.match(await click(520, 395), /Choose one fish/);
  assert.match(await chapter("dddd", 39, "assssss"), /What's Left/);
  await press("Space");
  assert.match(await chapter(21, "dddddsssssaaww", 18, "ddaa"), /Enter to skip/);
  await page.click("button");
  assert.match(await step(120), /Enter to skip/);
  assert.match(await click(400, 200), /Enter to skip/); // Refocus without skipping.
  assert.match(await press("Enter"), /You both survived/);
  assert.match(await click(248, 496), /Chapter 1 \/ 3/); // Start of "Enter".
  await press("d");
  await press("Space");
  const steps = () => game.evaluate(() => window.sounds.filter(s => s.seconds === .5).length);
  const beforeResume = await steps();
  await press("Space");
  assert.equal(await steps(), beforeResume + 1, "Missing first footstep after resume");
  assert.deepEqual(errors, []);

  if (process.argv[3]) {
    const offline = await browser.newPage();
    offline.on("pageerror", error => errors.push(error.message));
    await offline.context().setOffline(true);
    await offline.goto(pathToFileURL(resolve(process.argv[3])).href);
    await ready(offline);
    assert.equal(await offline.evaluate(() => document.fonts.check("16px Komika")), true);
    await offline.close();
  }

  missing = true;
  await page.goto(site);
  await page.waitForSelector("#reload", { timeout: 8000 });
  assert.match(await page.textContent("#message"), /reload/i);
  assert.deepEqual(errors, []);
  console.log("Browser startup, audio, focus, controls, food, shelter, both modes, loss, retry and missing-asset recovery passed.");
}

(async () => {
  const engine = process.env.BROWSER === "firefox" ? firefox : chromium;
  const browser = await engine.launch({ executablePath: process.env.BROWSER_PATH });
  try { await check(browser); }
  finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
