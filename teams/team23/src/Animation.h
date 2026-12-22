// Small animation toolkit of our own: easing, interpolation and keyframe tracks.
#pragma once

#include <string>
#include <vector>

namespace team23 {

// Cubic ease-in-out: e(u) = 3u^2 - 2u^3 (smoothstep).
// e(0) = 0, e(1) = 1, e'(0) = e'(1) = 0, so motion starts and stops gently.
inline float easeInOut(float u) {
    if (u <= 0.0f) return 0.0f;
    if (u >= 1.0f) return 1.0f;
    return u * u * (3.0f - 2.0f * u);
}

inline float lerp(float a, float b, float u) { return a + (b - a) * u; }

// One animated value: (time, value) keys, eased between neighbours.
// Times are seconds inside a cycle that repeats every period().
class KeyframeTrack {
public:
    void clear() { keys_.clear(); }
    void add(float time, float value);   // keys must come in increasing time
    float valueAt(float time) const;     // eased between the two keys around time
    // The same keys and times, but each move speeds up, runs at a constant speed
    // and slows down. accel and brake (units per s^2) are averages over each ramp:
    // the acceleration itself rises from zero and returns to it without a corner.
    // With an infinite brake a move keeps its speed right up to the key.
    float cruiseAt(float time, float accel, float brake) const;
    // True while the value goes down between the two keys around time.
    bool fallingAt(float time) const;
    // The average rate of the ramp nearest to time, as cruiseAt used it; 0 at a stop.
    float cruiseRate(float time, float accel, float brake) const;
    bool empty() const { return keys_.empty(); }
    float lastTime() const { return keys_.empty() ? 0.0f : keys_.back().time; }
    int size() const { return static_cast<int>(keys_.size()); }

private:
    struct Key {
        float time, value;
    };
    struct Cruise {
        float accel, brake, speed;
    };
    static Cruise cruise(float span, float distance, float accel, float brake);
    std::vector<Key> keys_;
};

// A one-shot eased transition between two values, restartable from wherever
// it is now (so pressing the key again mid-way never makes the part jump).
class EasedTransition {
public:
    explicit EasedTransition(float value = 0.0f, float duration = 1.0f)
        : from_(value), to_(value), duration_(duration), elapsed_(duration) {}

    void startTowards(float target) {
        from_ = value();
        to_ = target;
        elapsed_ = 0.0f;
    }
    // The same with a new duration (a safety sensor opens faster than a key).
    // The current value is read before the duration changes, so the part
    // goes on from exactly where it is.
    void startTowards(float target, float duration) {
        from_ = value();
        duration_ = duration;
        to_ = target;
        elapsed_ = 0.0f;
    }
    void jumpTo(float value) {
        from_ = to_ = value;
        elapsed_ = duration_;
    }
    void update(float dt) { elapsed_ += dt; }
    float value() const { return lerp(from_, to_, easeInOut(elapsed_ / duration_)); }
    float target() const { return to_; }
    bool moving() const { return elapsed_ < duration_; }

private:
    float from_, to_, duration_, elapsed_;
};

}  // namespace team23
