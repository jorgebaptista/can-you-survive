// The canvas owns keyboard focus, so embedding pages retain their shortcuts.
window.startGame = function startGame(game, canvas, fail) {
  "use strict";
  let stopped = false;
  let previous;
  let audio;
  let enabled = true;
  const clips = new Map(), voices = new Map();
  let music;
  let musicLevel = 0;
  game.fail = message => {
    stopped = true;
    audio?.close().catch(() => {});
    fail(message);
  };

  function unlockAudio() {
    if (!window.AudioContext || audio === null) return;
    try {
      if (!audio) {
        audio = new AudioContext();
        music = audio.createGain();
        music.gain.value = musicLevel;
        music.connect(audio.destination);
      }
      if (enabled && audio.state === "suspended") audio.resume().catch(() => {});
    } catch (error) {
      console.warn("Sound unavailable", error);
      audio = null;
    }
  }

  game.enableSound = active => {
    enabled = active;
    if (audio) (active ? audio.resume() : audio.suspend()).catch(() => {});
  };
  game.stopClips = () => {
    for (const voice of voices.values()) voice.stop();
    voices.clear();
  };
  game.scoreGain = level => {
    musicLevel = level;
    if (music) music.gain.setTargetAtTime(level, audio.currentTime, .04);
    if (!level) voices.get(0)?.stop();
  };
  game.playClip = (id, samples, pitch) => {
    if (!enabled || !audio) return;
    if (!clips.has(id)) {
      const buffer = audio.createBuffer(1, samples.length, 24000);
      const channel = buffer.getChannelData(0);
      for (let i = 0; i < samples.length; ++i) channel[i] = samples[i] / 32768;
      clips.set(id, buffer);
    }
    // Keep at most one voice per sound. The score is voice zero.
    voices.get(id)?.stop();
    const sound = audio.createBufferSource();
    sound.buffer = clips.get(id);
    sound.playbackRate.value = pitch;
    sound.loop = id === 0;
    sound.connect(sound.loop ? music : audio.destination);
    sound.onended = () => {
      if (voices.get(id) === sound) voices.delete(id);
      sound.disconnect();
    };
    voices.set(id, sound);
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
    const code = named.get(event.key) ?? (/^[1-6ADEFMQRSW]$/.test(letter) ? letter.charCodeAt(0) : 0);
    if (!code) return;
    event.preventDefault();
    if (event.repeat) return;
    if (down) unlockAudio();
    game._button(code, Number(down));
  }

  function focus(event) {
    previous = undefined;
    const active = event.type !== "blur" && !document.hidden &&
      document.hasFocus() && document.activeElement === canvas;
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
