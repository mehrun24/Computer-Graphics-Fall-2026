#include "Motions.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include "Fixtures.h"

namespace team23 {

namespace {
constexpr float kPi = 3.14159265358979f;
constexpr float kRadToDeg = 57.2957795f;
}  // namespace

// ================================================================ crane

namespace {
constexpr float kRopeTopY = 16.0f;       // where the ropes leave the trolley (crane height + 1 m)
constexpr float kGravity = 9.81f;
constexpr float kSwayDamping = 0.9f;     // 1/s
constexpr float kSeatedMargin = 0.4f;    // metres above the lowest hoist key: the load rests on a stack
}  // namespace

void CraneMotion::useDefaultKeyframes() {
    // The same cycle as assets/crane_keyframes.txt: carry a box from lane 0 to lane 2 and back.
    trolley_.clear();
    hoist_.clear();
    period_ = 32.0f;
    for (auto [t, v] : {std::pair{0.0f, -5.5f}, {1.5f, -5.5f}, {10.5f, 5.5f}, {17.5f, 5.5f}, {26.5f, -5.5f}, {32.0f, -5.5f}})
        trolley_.add(t, v);
    for (auto [t, v] : {std::pair{0.0f, 7.92f}, {3.0f, 11.0f}, {9.0f, 11.0f}, {12.0f, 7.92f}, {16.0f, 7.92f},
                        {19.0f, 11.0f}, {25.0f, 11.0f}, {28.0f, 7.92f}, {32.0f, 7.92f}})
        hoist_.add(t, v);
}

bool CraneMotion::loadKeyframes(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        useDefaultKeyframes();
        return false;
    }
    KeyframeTrack trolley, hoist;
    float period = 0.0f;
    std::string line;
    while (std::getline(in, line)) {
        const auto hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        std::istringstream words(line);
        std::string channel;
        if (!(words >> channel)) continue;
        if (channel == "period") {
            words >> period;
            continue;
        }
        float time = 0.0f, value = 0.0f;
        if (!(words >> time >> value)) continue;
        if (channel == "trolley") trolley.add(time, value);
        if (channel == "hoist") hoist.add(time, value);
    }
    if (trolley.size() < 2 || hoist.size() < 2) {
        useDefaultKeyframes();
        return false;
    }
    trolley_ = trolley;
    hoist_ = hoist;
    period_ = period > 0.0f ? period : std::max(trolley_.lastTime(), hoist_.lastTime());
    return true;
}

void CraneMotion::reset() {
    time_ = 0.0f;
    trolleyX_ = trolley_.valueAt(0.0f);
    spreaderY_ = hoist_.valueAt(0.0f);
    trolleyVelocity_ = 0.0f;
    sway_ = swayVelocity_ = 0.0f;
    seatedY_ = spreaderY_;
    for (float t = 0.0f; t <= period_; t += 0.25f) seatedY_ = std::min(seatedY_, hoist_.valueAt(t));
}

void CraneMotion::update(float dt) {
    if (dt <= 0.0f) return;
    time_ = std::fmod(time_ + dt, period_);
    const float x = trolley_.valueAt(time_);
    const float velocity = (x - trolleyX_) / dt;
    const float acceleration = (velocity - trolleyVelocity_) / dt;
    trolleyX_ = x;
    trolleyVelocity_ = velocity;
    spreaderY_ = hoist_.valueAt(time_);

    // Pendulum of length L hanging from the trolley, pushed by its acceleration:
    //   theta'' = -(g/L) sin(theta) - c theta' - (a/L) cos(theta)
    const float length = std::max(1.0f, kRopeTopY - spreaderY_);
    const float accel = -(kGravity / length) * std::sin(sway_) - kSwayDamping * swayVelocity_ -
                        (std::clamp(acceleration, -3.0f, 3.0f) / length) * std::cos(sway_);
    swayVelocity_ += accel * dt;
    sway_ += swayVelocity_ * dt;

    // A load sitting on a stack cannot swing.
    if (spreaderY_ < seatedY_ + kSeatedMargin) {
        const float hold = std::exp(-8.0f * dt);
        sway_ *= hold;
        swayVelocity_ *= hold;
    }
}

// ================================================================ docking

namespace {
// The docking cycle, in seconds from its start.
constexpr float kReverseEnd = 8.0f;     // reversing onto the dock
constexpr float kDoorUpEnd = 10.0f;     // roller door opens
constexpr float kLipDownEnd = 11.5f;    // lip swings onto the trailer
constexpr float kLoadingEnd = 23.5f;    // forklifts load the trailer
constexpr float kLipUpEnd = 25.0f;      // lip back to hanging
constexpr float kDoorDownEnd = 27.0f;   // door closes
constexpr float kDriveOffEnd = 34.0f;   // truck pulls away
constexpr float kDockingCycle = 40.0f;  // then waits for the next one
constexpr float kLipHanging = 70.0f, kLipOnTrailer = kLipOnTrailerDegrees;
constexpr float kWheelRadius = 0.5f;

// 0 before a, 1 after b, eased in between.
float phase(float t, float a, float b) { return easeInOut((t - a) / (b - a)); }
}  // namespace

void DockingMotion::reset() {
    time_ = 0.0f;
    sensorHold_ = 0.0f;
    sensorDoor_.jumpTo(0.0f);
}

bool DockingMotion::truckMoving() const {
    return time_ < kReverseEnd || (time_ >= kDoorDownEnd && time_ < kDriveOffEnd) ||
           time_ > kDockingCycle - 0.5f;  // about to reverse again
}

bool DockingMotion::reversing() const { return time_ < kReverseEnd || time_ > kDockingCycle - 0.5f; }

void DockingMotion::update(float dt, bool pathBlocked, bool atDoor) {
    // The truck waits while someone is in its way; loading goes on as usual.
    if (!(pathBlocked && truckMoving())) time_ = std::fmod(time_ + dt, kDockingCycle);

    // Door sensor: roll up fast, stay up a moment after the visitor has gone.
    sensorHold_ = atDoor ? kSensorHoldSeconds : std::max(0.0f, sensorHold_ - dt);
    const float want = sensorHold_ > 0.0f ? 1.0f : 0.0f;
    if (want != sensorDoor_.target()) {
        // Go on from where the door is now (it may be half up in the cycle).
        sensorDoor_.jumpTo(doorOpen());
        const float full = want > 0.0f ? kSensorOpenSeconds : 2.0f;  // seconds for the whole way
        sensorDoor_.startTowards(want, std::max(0.2f, full * std::fabs(want - sensorDoor_.value())));
    }
    sensorDoor_.update(dt);
}

float DockingMotion::truckOffset() const {
    if (time_ < kReverseEnd) return lerp(kApproachDistance, 0.0f, phase(time_, 0.0f, kReverseEnd));
    if (time_ < kDoorDownEnd) return 0.0f;
    return lerp(0.0f, kApproachDistance, phase(time_, kDoorDownEnd, kDriveOffEnd));
}

float DockingMotion::wheelDegrees() const { return truckOffset() / kWheelRadius * kRadToDeg; }

float DockingMotion::doorOpen() const { return std::max(cycleDoorOpen(), sensorDoor_.value()); }

float DockingMotion::cycleDoorOpen() const {
    if (time_ < kLipUpEnd) return phase(time_, kReverseEnd, kDoorUpEnd);
    return 1.0f - phase(time_, kLipUpEnd, kDoorDownEnd);
}

float DockingMotion::lipDegrees() const {
    if (time_ < kLoadingEnd) return lerp(kLipHanging, kLipOnTrailer, phase(time_, kDoorUpEnd, kLipDownEnd));
    return lerp(kLipOnTrailer, kLipHanging, phase(time_, kLoadingEnd, kLipUpEnd));
}

// ================================================================ barrier

void BarrierMotion::update(float dt, bool someoneThere) {
    hold_ = someoneThere ? kHoldSeconds : std::max(0.0f, hold_ - dt);
    const bool sensor = hold_ > 0.0f;
    const float want = (manualOpen_ || sensor) ? kOpenDegrees : 0.0f;
    if (want != boom_.target()) {
        // From the boom's current angle, in the time the remaining turn needs.
        const float full = sensor && want > 0.0f ? kSensorSeconds : kSeconds;
        const float part = std::fabs(want - boom_.value()) / kOpenDegrees;
        boom_.startTowards(want, std::max(0.2f, full * part));
    }
    boom_.update(dt);
}

// ================================================================ drone

void DroneFlight::build(const std::vector<glm::vec3>& waypoints) {
    path_.buildClosedCatmullRom(waypoints);
    reset();
}

void DroneFlight::reset() {
    distance_ = 0.0f;
    parameter_ = 0.0f;
    rotor_ = 0.0f;
    bank_ = 0.0f;
    place();
}

void DroneFlight::update(float dt) {
    if (dt <= 0.0f) return;
    const float previousYaw = yaw_;
    if (constantSpeed_) {
        distance_ = std::fmod(distance_ + kCruiseSpeed * dt, path_.length());
        parameter_ = path_.parameterAtDistance(distance_);
    } else {
        // Equal steps in t: one segment takes as long as the average segment at cruise speed.
        const float segmentsPerSecond = kCruiseSpeed * path_.segmentCount() / path_.length();
        parameter_ = std::fmod(parameter_ + segmentsPerSecond * dt, static_cast<float>(path_.segmentCount()));
        distance_ = 0.0f;
    }
    rotor_ = std::fmod(rotor_ + kRotorDegreesPerSecond * dt, 360.0f);
    place();

    // Bank into the turn in proportion to the turn rate, smoothed.
    float turn = yaw_ - previousYaw;
    if (turn > 180.0f) turn -= 360.0f;
    if (turn < -180.0f) turn += 360.0f;
    const float targetBank = std::clamp(-0.6f * turn / dt, -25.0f, 25.0f);
    bank_ += (targetBank - bank_) * std::min(1.0f, 3.0f * dt);
}

void DroneFlight::place() {
    position_ = path_.pointAt(parameter_);
    const glm::vec3 d = path_.derivativeAt(parameter_);  // the direction of motion
    yaw_ = std::atan2(d.x, d.z) * kRadToDeg;              // local +z turned onto d
    pitch_ = -std::atan2(d.y, std::sqrt(d.x * d.x + d.z * d.z)) * kRadToDeg;
}

// ================================================================ sprinklers

const glm::vec3 SprinklerSystem::kWind{0.5f, 0.0f, 0.2f};

namespace {
constexpr float kMinSpeed = 7.0f, kMaxSpeed = 8.5f;          // m/s
constexpr float kMinElevation = 30.0f, kMaxElevation = 42.0f; // degrees
constexpr float kYawJitter = 7.0f;                           // degrees around the sweep direction
constexpr float kMinLife = 0.8f, kMaxLife = 1.3f;            // seconds
constexpr unsigned kSeed = 23u;
}  // namespace

void SprinklerSystem::reset() {
    particles_.assign(heads_.size() * kParticlesPerHead, Particle{{0, 0, 0}, {0, 0, 0}, 0.0f, 0.0f, false});
    emitDebt_.assign(heads_.size(), 0.0f);
    random_.seed(kSeed);
    time_ = 0.0f;
}

float SprinklerSystem::headYawDegrees(int head) const {
    const SprinklerHead& h = heads_[head];
    return h.centreYawDegrees + h.sweepDegrees * std::sin(2.0f * kPi * time_ / kSweepPeriod + head * 1.7f);
}

void SprinklerSystem::emit(int head) {
    // Find a free slot in this head's share of the pool; none free = no new drop.
    Particle* slot = nullptr;
    for (int i = 0; i < kParticlesPerHead; ++i) {
        Particle& p = particles_[head * kParticlesPerHead + i];
        if (!p.alive) {
            slot = &p;
            break;
        }
    }
    if (!slot) return;

    std::uniform_real_distribution<float> unit(0.0f, 1.0f);
    const float yaw = (headYawDegrees(head) + lerp(-kYawJitter, kYawJitter, unit(random_))) / kRadToDeg;
    const float elevation = lerp(kMinElevation, kMaxElevation, unit(random_)) / kRadToDeg;
    const float speed = lerp(kMinSpeed, kMaxSpeed, unit(random_));
    const float horizontal = speed * std::cos(elevation);
    slot->position = heads_[head].nozzle;
    slot->velocity = {horizontal * std::sin(yaw), speed * std::sin(elevation), horizontal * std::cos(yaw)};
    slot->age = 0.0f;
    slot->life = lerp(kMinLife, kMaxLife, unit(random_));
    slot->alive = true;
}

void SprinklerSystem::update(float dt) {
    if (dt <= 0.0f) return;
    time_ += dt;
    const glm::vec3 gravity(0.0f, -kGravity, 0.0f);
    for (Particle& p : particles_) {
        if (!p.alive) continue;
        // Explicit Euler: a = g + wind - drag * v;  v += a dt;  x += v dt
        const glm::vec3 a = gravity + kWind - kDrag * p.velocity;
        p.velocity += a * dt;
        p.position += p.velocity * dt;
        p.age += dt;
        if (p.age >= p.life || p.position.y < 0.0f) p.alive = false;  // the slot is reused
    }
    for (int h = 0; h < static_cast<int>(heads_.size()); ++h) {
        emitDebt_[h] += kEmitPerSecond * dt;
        while (emitDebt_[h] >= 1.0f) {
            emit(h);
            emitDebt_[h] -= 1.0f;
        }
    }
}

int SprinklerSystem::aliveCount() const {
    return static_cast<int>(std::count_if(particles_.begin(), particles_.end(), [](const Particle& p) { return p.alive; }));
}

// ================================================================ flags

float FlagWave::angleDegrees(int flag) const {
    return kMeanDegrees + kAmplitudeDegrees * std::sin(2.0f * kPi * time_ / kPeriod + kPhaseStep * flag);
}

}  // namespace team23
