(() => {
  "use strict";

  const canvas = document.getElementById("game");
  const cover = document.getElementById("cover");
  const reload = document.getElementById("reload");
  // The optional single-file edition contains the same files as the web ZIP.
  const embedded = window.embeddedGame;
  const asset = path => embedded ? embedded[path] : path;
  cover.style.backgroundImage = 'url("' + asset("graphics/menu.png") + '")';
  let failed = false;

  reload.addEventListener("click", () => location.reload());

  // An abort can also reject the module promise. Keep the first diagnosis.
  function fail(message) {
    if (failed) return;
    failed = true;
    console.error("Can You Survive?", message);
    canvas.inert = true;
    cover.hidden = false;
    document.getElementById("loading").hidden = true;
    document.getElementById("failure").hidden = false;
    document.getElementById("message").textContent =
      typeof message === "string" && message.trim()
        ? message
        : "The game stopped. Reload to try again.";
    reload.focus({ preventScroll: true });
  }

  async function loadImages() {
    const names = ["menu", "attack", "snow", "ice", "water", "fishland", "fishsea"];
    for (const direction of ["up", "down", "left", "right"]) {
      names.push("player/" + direction, "enemy/" + direction);
    }

    const images = {};
    await Promise.all(names.map(async name => {
      const path = "graphics/" + name + ".png";
      const image = new Image();
      image.src = asset(path);
      try {
        await image.decode();
      } catch (error) {
        throw new Error("Cannot decode " + path, { cause: error });
      }
      images[path] = image;
    }));
    return images;
  }

  async function boot() {
    if (typeof createGame !== "function" || typeof window.startGame !== "function") {
      fail("Game files are missing. Check your connection and reload.");
      return;
    }

    const font = new FontFace("Komika", 'url("' + asset("fonts/KOMIKAP_.ttf") + '")');
    document.fonts.add(await font.load());
    const images = await loadImages();
    const module = await createGame({
      canvas,
      images,
      ...(embedded && { wasmBinary: Uint8Array.from(atob(embedded.wasm), c => c.charCodeAt(0)) }),
      onAbort(reason) {
        console.error("WebAssembly aborted", reason);
        fail("The game stopped. Reload to try again.");
      }
    });
    if (failed) return;
    window.startGame(module, canvas, fail);
    if (failed) return;
    cover.hidden = true;
    canvas.focus({ preventScroll: true });
  }

  document.addEventListener("DOMContentLoaded", () => {
    boot().catch(error => {
      console.error(error);
      fail("The game couldn’t start. Check your connection and reload. If it keeps happening, try another browser.");
    });
  }, { once: true });
})();
