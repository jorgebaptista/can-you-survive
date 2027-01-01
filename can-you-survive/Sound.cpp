#include "Engine.h"
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
EM_JS(void, playEffect, (const unsigned char* samples, int length), {
    Module.playEffect(HEAPU8.subarray(samples, samples + length));
});
#endif

#if defined(_WIN32) || defined(__EMSCRIPTEN__)
#include <cmath>
#include <cstring>

namespace {
// Short original sweeps and noise bursts in 8-bit mono PCM. PlaySound needs
// the complete buffer to remain alive until asynchronous playback finishes.
using Clip = std::array<unsigned char, 44 + 3200>;
Clip effect(float hz, float sweep, float noise, float volume = 34)
{
    Clip data{};
    auto put = [&](int i, unsigned v, int bytes) {
        while (bytes--) { data[i++] = static_cast<unsigned char>(v); v >>= 8; }
    };
    std::memcpy(data.data(), "RIFF", 4);
    put(4, unsigned(data.size())-8, 4);
    std::memcpy(data.data()+8, "WAVEfmt ", 8);
    put(16,16,4); put(20,1,2); put(22,1,2);
    put(24,16000,4); put(28,16000,4); put(32,1,2); put(34,8,2);
    std::memcpy(data.data()+36, "data", 4);
    put(40,3200,4);
    std::mt19937 rng(42);
    for (int i = 0; i < 3200; ++i) {
        float t = i/16000.f;
        float value = std::sin(6.283185f*t*(hz + sweep*t))
                    + noise*std::uniform_real_distribution<float>(-1,1)(rng);
        data[44+i] = static_cast<unsigned char>(128 + volume*value*std::exp(-21*t));
    }
    return data;
}
}
#endif

void Engine::sound(Cue cue)
{
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
    static const std::array<Clip,9> clips{
        effect(510,1400,.2f), effect(105,-190,1.8f), effect(350,-420,.1f),
        effect(170,-230,.1f), effect(230,520,.5f), effect(680,-860,.06f),
        effect(820,-1150,.09f,16), effect(310,-410,.35f), effect(670,1700,.04f)
    };
    if (cue == Cue::None) return;
    const auto& clip = clips.at(int(cue)-1);
#ifdef __EMSCRIPTEN__
    playEffect(clip.data() + 44, int(clip.size()) - 44);
#else
    PlaySoundA(reinterpret_cast<const char*>(clip.data()), nullptr,
               SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#endif
#endif
}
