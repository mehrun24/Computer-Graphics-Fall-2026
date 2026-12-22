#include "Animation.h"

#include <algorithm>
#include <cmath>

namespace team23 {

void KeyframeTrack::add(float time, float value) { keys_.push_back({time, value}); }

float KeyframeTrack::valueAt(float time) const {
    if (keys_.empty()) return 0.0f;
    if (time <= keys_.front().time) return keys_.front().value;
    for (size_t i = 1; i < keys_.size(); ++i) {
        const Key& a = keys_[i - 1];
        const Key& b = keys_[i];
        if (time <= b.time) {
            const float span = b.time - a.time;
            const float u = span > 0.0f ? (time - a.time) / span : 1.0f;
            return lerp(a.value, b.value, easeInOut(u));
        }
    }
    return keys_.back().value;
}

namespace {
constexpr float kMinCruise = 0.3f;  // share of every move's time that runs at a constant speed, at least
}  // namespace

KeyframeTrack::Cruise KeyframeTrack::cruise(float span, float distance, float accel, float brake) {
    // distance = v * span - v^2 / 2 * (1/accel + 1/brake), solved for the speed v.
    float ramps = 1.0f / accel + 1.0f / brake;
    // Too short a time for these rates: raise both just enough to keep the constant part.
    const float raise =
        std::max(1.0f, 2.0f * distance * ramps / ((1.0f - kMinCruise * kMinCruise) * span * span));
    ramps /= raise;
    const float speed = (span - std::sqrt(std::max(0.0f, span * span - 2.0f * distance * ramps))) / ramps;
    return {accel * raise, brake * raise, speed};
}

float KeyframeTrack::cruiseAt(float time, float accel, float brake) const {
    if (keys_.empty()) return 0.0f;
    if (time <= keys_.front().time) return keys_.front().value;
    for (size_t i = 1; i < keys_.size(); ++i) {
        const Key& a = keys_[i - 1];
        const Key& b = keys_[i];
        if (time > b.time) continue;
        const float span = b.time - a.time, distance = std::fabs(b.value - a.value);
        if (span <= 0.0f || distance <= 0.0f) return b.value;
        const Cruise c = cruise(span, distance, accel, brake);
        // The speed ramps as 6u^5 - 15u^4 + 10u^3; this is the distance covered up to u,
        // as a share of speed * ramp time (one half for a whole ramp).
        const auto ramp = [](float u) { return u * u * u * u * (2.5f + u * (u - 3.0f)); };
        const float up = c.speed / c.accel, down = c.speed / c.brake;  // seconds
        const float t = time - a.time, left = b.time - time;
        float moved = c.speed * (t - 0.5f * up);
        if (t < up) moved = c.speed * up * ramp(t / up);
        else if (left < down) moved = distance - c.speed * down * ramp(left / down);
        return a.value + (b.value < a.value ? -moved : moved);
    }
    return keys_.back().value;
}

bool KeyframeTrack::fallingAt(float time) const {
    for (size_t i = 1; i < keys_.size(); ++i)
        if (time <= keys_[i].time) return time > keys_[i - 1].time && keys_[i].value < keys_[i - 1].value;
    return false;
}

float KeyframeTrack::cruiseRate(float time, float accel, float brake) const {
    for (size_t i = 1; i < keys_.size(); ++i) {
        const Key& a = keys_[i - 1];
        const Key& b = keys_[i];
        if (time < a.time || time > b.time) continue;
        const float span = b.time - a.time, distance = std::fabs(b.value - a.value);
        if (span <= 0.0f || distance <= 0.0f) continue;
        const Cruise c = cruise(span, distance, accel, brake);
        // Between the ramps the acceleration is zero, so the change of rate does not show.
        const float middle = 0.5f * (span + c.speed / c.accel - c.speed / c.brake);
        return time - a.time < middle ? c.accel : c.brake;
    }
    return 0.0f;
}

}  // namespace team23
