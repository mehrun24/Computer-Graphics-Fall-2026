#include "Animation.h"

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

}  // namespace team23
