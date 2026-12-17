#ifndef ARBORIS_SPLASH_INTRO_HPP
#define ARBORIS_SPLASH_INTRO_HPP

#include "Visualization/ThemePalette.hpp"

#include "imgui.h"

namespace arboris {

class SplashIntro {
public:
    void start() noexcept;
    void update(float dt) noexcept;
    void skip() noexcept;
    bool isActive() const noexcept;
    void render(const ImVec2& viewportPos, const ImVec2& viewportSize, const FontSet& fonts);

private:
    float elapsed_ = 0.0f;
    bool active_ = false;
    bool skipRequested_ = false;
    float skipStartElapsed_ = 0.0f;
};

}

#endif
