#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace tiko {
constexpr int64_t flipDurationMs = 420;
struct FlipSample {
    int hour = 0, minute = 0, second = 0, millisecond = 0;
    int64_t wallSecond = 0;
    bool seconds = false, hour12 = false;
};
struct FlipFrame {
    std::array<int, 3> previous{}, current{};
    unsigned changed = 0;
    float progress = 1;
    bool active = false;
};
// One transition for all clock fields. OS time and monotonic elapsed time are
// supplied by the caller, so clock jumps/resume never replay missed flips.
class FlipClock {
  public:
    void reset() {
        initialized_ = false;
        changed_ = 0;
    }
    void observe(const FlipSample &sample, int64_t now, bool motion = true) {
        const int hour = sample.hour12 ? (sample.hour % 12 == 0 ? 12 : sample.hour % 12) : sample.hour;
        const std::array<int, 3> values{hour, sample.minute, sample.second};
        const int64_t stamp = sample.wallSecond * 1000 + sample.millisecond;
        if (!initialized_ || seconds_ != sample.seconds || hour12_ != sample.hour12) {
            previous_ = current_ = values;
            changed_ = 0;
            initialized_ = true;
        } else {
            unsigned changed = 0;
            for (int i = 0; i < (sample.seconds ? 3 : 2); ++i)
                if (values[i] != current_[i])
                    changed |= 1u << i;
            if (changed) {
                const auto elapsed = now - lastTick_, wallElapsed = stamp - lastStamp_;
                const auto mismatch = wallElapsed > elapsed ? wallElapsed - elapsed : elapsed - wallElapsed;
                const int64_t interval = sample.seconds ? 1000 : 60000;
                const bool consecutive =
                    elapsed >= 0 && wallElapsed > 0 && wallElapsed <= interval + 1000 && mismatch < 1000;
                previous_ = current_;
                current_ = values;
                changed_ = motion && consecutive && sample.millisecond < flipDurationMs ? changed : 0;
                started_ = now - sample.millisecond;
            } else
                current_ = values;
        }
        if (!motion || now - started_ >= flipDurationMs)
            changed_ = 0;
        seconds_ = sample.seconds;
        hour12_ = sample.hour12;
        lastTick_ = now;
        lastStamp_ = stamp;
    }
    FlipFrame frame(int64_t now) const {
        const float p = std::clamp(static_cast<float>(now - started_) / flipDurationMs, 0.f, 1.f);
        const bool active = changed_ != 0 && p < 1;
        return {previous_, current_, active ? changed_ : 0, active ? p : 1.f, active};
    }

  private:
    bool initialized_ = false, seconds_ = false, hour12_ = false;
    std::array<int, 3> previous_{}, current_{};
    unsigned changed_ = 0;
    int64_t started_ = 0, lastTick_ = 0, lastStamp_ = 0;
};
} // namespace tiko
