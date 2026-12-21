#pragma once
#include "view.hpp"

namespace tide {
enum class IntroMode { Automatic, Replay, Skip };
enum class IntroResult { Shown, Unavailable, Quit };
IntroResult playOpening(SDL_Window *window, Painter &ui, bool audio, bool captions, bool large);
}
