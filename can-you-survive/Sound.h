#pragma once
#include <memory>

enum class Sample { Theme, Snow, Splash, Bite, Wind, Crack, Hit, Blocked, Store, Warning, Cub, Count };

// Each sample has its own voice, so a footstep can never cut off another cue.
class Sound {
public:
    Sound();
    ~Sound();
    void play(Sample id, float pitch = 1.f);
    // Discard the current run's voices, including any suspended by pause or mute.
    void stopAll();
    void enable(bool audible);
    void score(float gain);
private:
    struct Output;
    std::unique_ptr<Output> output;
    bool enabled = true;
    float volume = 0;
};
