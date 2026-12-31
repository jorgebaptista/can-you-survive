// The canvas owns keyboard focus, so embedding pages retain their shortcuts.
window.startGame = function startGame(game, canvas, fail) {
  "use strict";
  let stopped = false;
  let previous;
  let audio;
  let sound;
  game.fail = message => {
    stopped = true;
    fail(message);
  };

  function unlockAudio() {
    if (!window.AudioContext || audio === null) return;
    try {
      audio ??= new AudioContext();
      if (audio.state === "suspended") audio.resume().catch(() => { audio = null; });
    } catch (error) {
      console.warn("Sound unavailable", error);
      audio = null;
    }
  }

  game.playEffect = samples => {
    if (audio?.state !== "running") return;
    const buffer = audio.createBuffer(1, samples.length, 16000);
    const channel = buffer.getChannelData(0);
    for (let i = 0; i < samples.length; ++i) channel[i] = (samples[i] - 128) / 128;
    sound?.stop();
    sound = audio.createBufferSource();
    sound.buffer = buffer;
    sound.connect(audio.destination);
    sound.start();
  };

  game.toggleScreen = async () => {
    try {
      if (document.fullscreenElement) await document.exitFullscreen();
      else await document.documentElement.requestFullscreen();
    } catch {
      const note = document.getElementById("status");
      note.hidden = false;
      setTimeout(() => { note.hidden = true; }, 3000);
    }
    canvas.focus({ preventScroll: true });
  };

  // Named key codes match Keys.h. Prefer key labels with non-QWERTY keyboards.
  const named = new Map(Object.entries({
    Enter: 13, Escape: 27, " ": 32,
    ArrowLeft: 37, ArrowUp: 38, ArrowRight: 39, ArrowDown: 40
  }));
  function key(event) {
    if (stopped || event.isComposing) return;
    const down = event.type === "keydown";
    if (down && (event.altKey || event.metaKey || event.ctrlKey)) return;
    const letter = event.key.toUpperCase();
    const code = named.get(event.key) ?? (/^[1-5ADEFMQRSW]$/.test(letter) ? letter.charCodeAt(0) : 0);
    if (!code) return;
    event.preventDefault();
    if (event.repeat) return;
    if (down) {
      unlockAudio();
      if (letter === "M") sound?.stop();
    }
    game._button(code, Number(down));
  }

  function focus(event) {
    previous = undefined;
    const active = event.type !== "blur" && !document.hidden &&
      document.hasFocus() && document.activeElement === canvas;
    if (!active) sound?.stop();
    game._focusGame(Number(active));
  }

  function pointer(event) {
    const click = event.type === "click";
    if (click) {
      canvas.focus({ preventScroll: true });
      unlockAudio();
    }
    const rect = canvas.getBoundingClientRect();
    game._pointer((event.clientX - rect.left) * canvas.width / rect.width,
                  (event.clientY - rect.top) * canvas.height / rect.height, Number(click));
  }

  function frame(now) {
    if (stopped) return;
    try {
      game._frame(previous === undefined ? 0 : (now - previous) / 1000);
      previous = now;
      requestAnimationFrame(frame);
    } catch (error) {
      console.error(error);
      game.fail("The game stopped. Reload to try again.");
    }
  }

  game._start();
  if (stopped) return;
  canvas.addEventListener("keydown", key);
  canvas.addEventListener("keyup", key);
  canvas.addEventListener("pointermove", pointer);
  canvas.addEventListener("click", pointer);
  for (const target of [window, canvas]) {
    target.addEventListener("focus", focus);
    target.addEventListener("blur", focus);
  }
  document.addEventListener("visibilitychange", focus);
  requestAnimationFrame(frame);
};
