#pragma once
#include "platform.hpp"
namespace tide {
#ifdef TIDE_NATIVE
using Playback = SDL_AudioStream *;
inline void closePlayback(Playback d) {
    SDL_DestroyAudioStream(d);
}
inline void pausePlayback(Playback d, bool paused) {
    if (paused)
        SDL_PauseAudioStreamDevice(d);
    else
        SDL_ResumeAudioStreamDevice(d);
}
#else
using Playback = SDL_AudioDeviceID;
inline void closePlayback(Playback d) {
    SDL_CloseAudioDevice(d);
}
inline void pausePlayback(Playback d, bool paused) {
    SDL_PauseAudioDevice(d, paused);
}
#endif
} // namespace tide
