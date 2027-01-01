#include "Sound.h"
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <random>
#include <stdexcept>
#include <vector>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <xaudio2.h>
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
EM_JS(void, playClip, (int id, const short* samples, int length, double pitch), {
    Module.playClip(id, HEAP16.subarray(samples >> 1, (samples >> 1) + length), pitch);
});
EM_JS(void, enableSound, (int active), { Module.enableSound(!!active); });
EM_JS(void, stopClips, (), { Module.stopClips(); });
EM_JS(void, scoreGain, (double gain), { Module.scoreGain(gain); });
#endif

namespace {
constexpr int Rate = 24000;
constexpr int Count = int(Sample::Count);
using Clip = std::vector<int16_t>;

// The shipped effects and score are canonical mono PCM16 WAVs without metadata.
Clip load(const std::string& name)
{
    const auto path = "audio/" + name + ".wav";
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const auto bytes = in.tellg();
    in.seekg(0);
    char header[44];
    const auto bad = [&] { return std::runtime_error("Missing or invalid sound - " + path); };
    if (!in.read(header,44) || bytes <= 44 || bytes > 4000000 ||
        std::memcmp(header,"RIFF",4) || std::memcmp(header+8,"WAVEfmt ",8) ||
        std::memcmp(header+36,"data",4)) throw bad();
    auto field = [&](int index) {
        uint32_t value;
        std::memcpy(&value,header+index,4);
        return value;
    };
    const auto size = field(40);
    if (field(16) != 16 || field(20) != 0x00010001 || field(24) != Rate ||
        field(32) != 0x00100002 || size != bytes - std::streamoff(44) || size%2) throw bad();
    Clip clip(size/2);
    if (!in.read(reinterpret_cast<char*>(clip.data()),size)) throw bad();
    return clip;
}

// Retain the game's brief synthesized cues for actions without a field recording.
Clip effect(float hz, float sweep, float noise, float level = 4600)
{
    Clip clip(Rate/5);
    std::mt19937 rng(42);
    for (int i = 0; i < int(clip.size()); ++i) {
        const float t = float(i)/Rate;
        const float wave = std::sin(6.283185f*t*(hz + sweep*t))
                         + noise*std::uniform_real_distribution<float>(-1,1)(rng);
        clip[i] = int16_t(level*wave*std::exp(-21*t));
    }
    return clip;
}
}

struct Sound::Output {
    std::array<Clip, Count> clips{
        load("theme"), load("step"), load("splash"), load("bite"), load("wind"), load("crack"),
        effect(105,-190,1.8f), effect(170,-230,.1f), effect(670,1700,.04f), effect(680,-860,.06f),
        effect(820,-1150,.09f,1900)
    };
#ifdef _WIN32
    bool com = SUCCEEDED(CoInitializeEx(nullptr,COINIT_MULTITHREADED));
    IXAudio2* engine = nullptr;
    IXAudio2MasteringVoice* master = nullptr;
    std::array<IXAudio2SourceVoice*, Count> voices{};
    Output()
    {
        // A missing playback device must not prevent a game from starting.
        if (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master))) return;
        const WAVEFORMATEX format{WAVE_FORMAT_PCM,1,Rate,Rate*2,2,16,0};
        for (auto& voice : voices) engine->CreateSourceVoice(&voice,&format);
    }
    ~Output()
    {
        for (auto voice : voices) if (voice) voice->DestroyVoice();
        if (master) master->DestroyVoice();
        if (engine) engine->Release();
        if (com) CoUninitialize();
    }
#endif
};

Sound::Sound() : output(std::make_unique<Output>()) {}
Sound::~Sound() = default;

void Sound::stopAll()
{
    volume = 0;
#ifdef _WIN32
    for (auto voice : output->voices) {
        if (!voice) continue;
        voice->Stop();
        voice->FlushSourceBuffers();
    }
#elif defined(__EMSCRIPTEN__)
    stopClips();
#endif
}

void Sound::enable(bool audible)
{
    if (audible == enabled) return;
    enabled = audible;
#ifdef _WIN32
    if (!output->master) return;
    if (enabled) output->engine->StartEngine();
    else output->engine->StopEngine();
#elif defined(__EMSCRIPTEN__)
    enableSound(enabled);
#endif
}

void Sound::play(Sample id, float pitch)
{
    if (!enabled) return;
    const auto& clip = output->clips[int(id)];
#ifdef _WIN32
    auto voice = output->voices[int(id)];
    if (!voice) return;
    voice->Stop();
    voice->FlushSourceBuffers();
    XAUDIO2_BUFFER buffer{};
    buffer.AudioBytes = UINT32(clip.size()*2);
    buffer.pAudioData = reinterpret_cast<const BYTE*>(clip.data());
    buffer.Flags = XAUDIO2_END_OF_STREAM;
    if (id == Sample::Theme) buffer.LoopCount = XAUDIO2_LOOP_INFINITE;
    voice->SetFrequencyRatio(pitch);
    voice->SubmitSourceBuffer(&buffer);
    voice->Start();
#elif defined(__EMSCRIPTEN__)
    playClip(int(id),clip.data(),int(clip.size()),pitch);
#endif
}

void Sound::score(float gain)
{
    if (volume == gain || (!enabled && gain > 0)) return;
    const bool start = !volume && gain > 0;
    volume = gain;
#ifdef _WIN32
    if (auto theme = output->voices[int(Sample::Theme)]) {
        theme->SetVolume(gain);
        if (!gain) theme->Stop();
    }
#elif defined(__EMSCRIPTEN__)
    scoreGain(gain);
#endif
    if (start) play(Sample::Theme);
}
