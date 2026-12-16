#pragma once

#include <cstdint>
#include "lvgl.h"
#include "timer_face.hpp"

class CountdownFace : public TimerFace {
public:
    CountdownFace(uint32_t duration_ms, lv_color_t accent_color);

    void onEnter() override;
    void onExit() override;
    void onTick(uint32_t dt_ms) override;
    void onTap() override;
    void render(GuiManager& gui) override;
    Status GetStatus() const override;

private:
    enum class State {
        kPreStart,     // Shows initial duration (e.g., "30") for 3s before counting down
        kRunning,      // Actively counting down to 0 (or paused mid-run)
        kFlashingZero  // Flashes "0" for 10s when done, then settles at "0"
    };

    uint32_t duration_ms_;
    lv_color_t accent_color_;

    State state_ = State::kPreStart;
    uint32_t prestart_remaining_ms_ = 0;
    uint32_t remaining_ms_ = 0;
    uint32_t flash_elapsed_ms_ = 0;
    bool running_ = false;
};
