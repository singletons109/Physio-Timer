#include "countdown_face.hpp"
#include <cstdio>
#include "gui_manager.hpp"

namespace {
constexpr uint32_t kPreStartDelayMs = 3000;       // 3s delay after face detection
constexpr uint32_t kZeroFlashDurationMs = 10000;  // 10s flashing "0" when finished
constexpr uint32_t kZeroFlashHalfPeriodMs = 350;  // On/off blink cadence (350ms on, 350ms off)
}  // namespace

CountdownFace::CountdownFace(uint32_t duration_ms, lv_color_t accent_color)
    : duration_ms_(duration_ms), accent_color_(accent_color)
{
}

void CountdownFace::onEnter()
{
    state_ = State::kPreStart;
    prestart_remaining_ms_ = kPreStartDelayMs;
    remaining_ms_ = duration_ms_;
    flash_elapsed_ms_ = 0;
    running_ = true;  // Auto-starts the 3s pre-start countdown on face detection
}

void CountdownFace::onExit()
{
}

void CountdownFace::onTick(uint32_t dt_ms)
{
    if (state_ == State::kFlashingZero) {
        // Advance flash timer on wall-clock time so "0" flashes for 10s even though running_ is false
        if (flash_elapsed_ms_ < kZeroFlashDurationMs) {
            flash_elapsed_ms_ += dt_ms;
        }
        return;
    }

    if (!running_) {
        return;
    }

    if (state_ == State::kPreStart) {
        if (dt_ms < prestart_remaining_ms_) {
            prestart_remaining_ms_ -= dt_ms;
            return;
        }
        // 3-second pre-start delay finished; carry any leftover dt_ms into the main countdown
        dt_ms -= prestart_remaining_ms_;
        prestart_remaining_ms_ = 0;
        state_ = State::kRunning;
    }

    if (state_ == State::kRunning) {
        if (dt_ms >= remaining_ms_) {
            remaining_ms_ = 0;
            running_ = false;  // Stops active run so AppController can idle-sleep after flashing finishes
            state_ = State::kFlashingZero;
            flash_elapsed_ms_ = 0;
        } else {
            remaining_ms_ -= dt_ms;
        }
    }
}

void CountdownFace::onTap()
{
    if (state_ == State::kFlashingZero) {
        // Tapping after completion resets and restarts the 3s delay + countdown for another set
        onEnter();
        return;
    }
    // During pre-start or active countdown, tap pauses/resumes normally
    running_ = !running_;
}

void CountdownFace::render(GuiManager& gui)
{
    gui.SetAccentColor(accent_color_);

    if (state_ == State::kPreStart) {
        // Show "Ready" above the starting number during the 3s delay
        gui.SetSecondaryText("Ready");
    } else {
        // Clear secondary text so nothing lingers from BreathFace or kPreStart
        gui.SetSecondaryText("");
    }

    if (state_ == State::kFlashingZero) {
        if (flash_elapsed_ms_ < kZeroFlashDurationMs) {
            const bool visible = (flash_elapsed_ms_ / kZeroFlashHalfPeriodMs) % 2 == 0;
            gui.SetPrimaryTextOpacity(visible ? 255 : 0);
        } else {
            // After 10 seconds of flashing, hold "0" steady until idle sleep turns the screen off
            gui.SetPrimaryTextOpacity(255);
        }
        gui.SetPrimaryText("0");
        return;
    }

    gui.SetPrimaryTextOpacity(255);

    // Round up so 30.0s displays "30" through the 3s pre-start and first second,
    // then ticks cleanly 29 -> 28 -> ... -> 1 -> 0
    const uint32_t display_seconds = (remaining_ms_ + 999) / 1000;
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%u", static_cast<unsigned int>(display_seconds));
    gui.SetPrimaryText(buf);
}

TimerFace::Status CountdownFace::GetStatus() const
{
    // Treat active run AND the 10s flashing window as full-brightness phases
    // so the screen never dims mid-exercise or while flashing "0".
    const bool keep_bright = running_ || (state_ == State::kFlashingZero && flash_elapsed_ms_ < kZeroFlashDurationMs);

    return Status{
        /* is_running= */ running_,
        /* has_target= */ true,
        /* remaining_ms= */ remaining_ms_,
        /* is_break_phase= */ keep_bright,
        /* target_ms= */ duration_ms_,
        /* is_count_up= */ false
    };
}
