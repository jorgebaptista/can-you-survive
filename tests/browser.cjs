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
  assert.match(await step(), /Ten winters/);
  await game.locator("#game").focus();
  const help = await press("3");
  assert.match(help, /How to play/);
  for (const key of ["W", "A", "S", "D", "E", "R", "Q", "Space", "Esc", "M", "F"]) {
    assert.ok(help.split("\n").includes(key), "Missing keycap " + key);
  }
  assert.match(help, /Your cub eats first/);
  assert.match(help, /Hold/);
  assert.match(help, /Tap/);
  assert.equal(help.split("\n").filter(label => label === "Q").length, 2);
  await game.locator("#game").click({ position: { x: 650, y: 470 } });
  assert.match(await step(), /Unmute/);
  await press("m");
  assert.match(await press("Escape"), /Fullscreen/);
  assert.match(await press("m"), /Sound off/);
  assert.match(await press("m"), /Sound on/);
  await game.locator("#game").click({ position: { x: 700, y: 185 } });
  assert.match(await step(), /Your first winter/);
  await game.locator("#game").click({ position: { x: 420, y: 420 } });
  const start = await step();
  assert.match(start, /Year 1 \/ 10/);
  assert.match(start, /Need two meals/);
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
  assert.equal(await step(20), paused);
  await game.locator("#game").focus();
  assert.doesNotMatch(await press("Space"), /Paused/);
  const loss = await step(1100);
  assert.match(loss, /first winter together ended early/);
  assert.match(loss, /Retry winter/);
  assert.match(loss, /Start over/);
  assert.equal(await press("r"), loss);
  assert.match(await press("Enter"), /Year 1 \/ 10/);
  assert.match(await step(1100), /Retry winter/);
  await game.locator("#game").click({ position: { x: 530, y: 496 } });
  assert.match(await step(), /Year 1 \/ 10/);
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
  console.log("Browser startup, focus, controls, loss, retry and missing-asset recovery passed.");
}

(async () => {
  const engine = process.env.BROWSER === "firefox" ? firefox : chromium;
  const browser = await engine.launch({ executablePath: process.env.BROWSER_PATH });
  try { await check(browser); }
  finally { await browser.close(); }
})().catch(error => { console.error(error); process.exitCode = 1; });
