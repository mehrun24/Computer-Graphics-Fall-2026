// Phase 2: every motion of the logistics hub is one class here. update()
// advances its state with dt (seconds); the draw code only reads the getters.
// reset() puts it back to the start (F8).
#pragma once

#include <random>
#include <string>
#include <vector>

#include <citylab/CityLab.h>

#include "Animation.h"
#include "Bezier.h"

namespace team23 {

// ------------------------------------------------------------ gantry crane
// Two joints moving at the same time: the trolley runs along the girders and
// the hoist lifts the spreader with its container. Both follow keyframes read
// from assets/crane_keyframes.txt. The hanging load swings like a pendulum
// when the trolley speeds up or slows down (follow-through).
class CraneMotion {
public:
    // Returns false (and keeps the built-in keys) if the file cannot be read.
    bool loadKeyframes(const std::string& path);
    void useDefaultKeyframes();
    void reset();
    void update(float dt);

    float trolleyX() const { return trolleyX_; }
    float spreaderY() const { return spreaderY_; }
    float swayDegrees() const { return sway_ * 57.2957795f; }
    float cycleSeconds() const { return period_; }
    int keyCount() const { return trolley_.size() + hoist_.size(); }

private:
    KeyframeTrack trolley_, hoist_;
    float period_ = 32.0f;
    float time_ = 0.0f;
    float trolleyX_ = 0.0f, spreaderY_ = 0.0f;
    float trolleyVelocity_ = 0.0f;
    float sway_ = 0.0f, swayVelocity_ = 0.0f;  // radians, radians per second
    float seatedY_ = 0.0f;  // the lowest hoist key: the load sits on a stack there
};

// --------------------------------------------------------- docking truck
// A truck reverses into dock bay 5; then the roller door opens and the
// leveller lip swings down onto the trailer; after loading everything runs
// backwards and the truck drives off. One cycle, driven by time.
class DockingMotion {
public:
    static constexpr float kApproachDistance = 12.5f;  // metres from the dock when away
    void reset() { time_ = 0.0f; }
    void update(float dt);

    float truckOffset() const;     // 0 = docked, kApproachDistance = away
    float wheelDegrees() const;    // rolling without slipping
    float doorOpen() const;        // 0 closed .. 1 rolled up
    float lipDegrees() const;      // about the hinge: 70 hanging, -5 on the trailer

private:
    float time_ = 0.0f;
};

// ------------------------------------------------------- barrier at the gate
// B opens / closes the boom with an eased 80-degree turn about its pivot.
// It starts closed, like a real security gate: the boom is solid (its collider
// covers the plane it turns in), and visitors walk in through the exit lane,
// which has no barrier.
class BarrierMotion {
public:
    static constexpr float kOpenDegrees = 80.0f;
    static constexpr float kSeconds = 2.0f;
    void reset() { boom_ = EasedTransition(0.0f, kSeconds); }
    void toggle() { boom_.startTowards(boom_.target() > 0.0f ? 0.0f : kOpenDegrees); }
    void update(float dt) { boom_.update(dt); }
    float angleDegrees() const { return boom_.value(); }

private:
    EasedTransition boom_{0.0f, kSeconds};
};

// ------------------------------------------------------- delivery drone
// The drone follows a closed Bézier path (from a Catmull-Rom spline through
// waypoints), nose along the tangent, banking into the turns.
class DroneFlight {
public:
    static constexpr float kCruiseSpeed = 9.0f;        // metres per second
    static constexpr float kRotorDegreesPerSecond = 1440.0f;

    void build(const std::vector<glm::vec3>& waypoints);
    void reset();
    void update(float dt);
    void toggleConstantSpeed() { constantSpeed_ = !constantSpeed_; }
    bool constantSpeed() const { return constantSpeed_; }

    const BezierPath& path() const { return path_; }
    glm::vec3 position() const { return position_; }
    float yawDegrees() const { return yaw_; }
    float pitchDegrees() const { return pitch_; }
    float bankDegrees() const { return bank_; }
    float rotorDegrees() const { return rotor_; }

private:
    void place();

    BezierPath path_;
    bool constantSpeed_ = true;
    float distance_ = 0.0f;   // metres along the path (constant-speed mode)
    float parameter_ = 0.0f;  // u (equal-t mode, and the result of both modes)
    float rotor_ = 0.0f;
    glm::vec3 position_{0.0f};
    float yaw_ = 0.0f, pitch_ = 0.0f, bank_ = 0.0f;
};

// ------------------------------------------------------- lawn sprinklers
struct Particle {
    glm::vec3 position, velocity;
    float age, life;  // seconds
    bool alive;
};

struct SprinklerHead {
    glm::vec3 nozzle;
    float centreYawDegrees;  // the middle of the sweep; yaw 0 points to +z
    float sweepDegrees;      // half of the sweep
};

class SprinklerSystem {
public:
    static constexpr int kParticlesPerHead = 220;
    static constexpr float kEmitPerSecond = 160.0f;   // per head
    static constexpr float kSweepPeriod = 6.0f;       // seconds for one sweep back and forth
    static constexpr float kGravity = 9.81f;          // m/s^2, down
    static constexpr float kDrag = 0.6f;              // 1/s, a = -kDrag * v
    static const glm::vec3 kWind;                     // m/s^2

    void setHeads(const std::vector<SprinklerHead>& heads) { heads_ = heads; }
    void reset();
    void update(float dt);

    const std::vector<Particle>& particles() const { return particles_; }
    const std::vector<SprinklerHead>& heads() const { return heads_; }
    float headYawDegrees(int head) const;
    int aliveCount() const;

private:
    void emit(int head);

    std::vector<SprinklerHead> heads_;
    std::vector<Particle> particles_;
    std::vector<float> emitDebt_;
    std::mt19937 random_;
    float time_ = 0.0f;
};

// ------------------------------------------------------- flags (periodic)
// angle_i(t) = A sin(2 pi t / T + phi_i): flags swinging in the wind.
class FlagWave {
public:
    static constexpr float kAmplitudeDegrees = 22.0f;
    static constexpr float kPeriod = 3.4f;    // seconds
    static constexpr float kPhaseStep = 0.9f; // radians between neighbouring flags
    static constexpr float kMeanDegrees = 35.0f;  // the wind blows them away from the street

    void reset() { time_ = 0.0f; }
    void update(float dt) { time_ += dt; }
    float angleDegrees(int flag) const;

private:
    float time_ = 0.0f;
};

}  // namespace team23
