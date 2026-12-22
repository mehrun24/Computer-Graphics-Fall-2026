#include "Motions.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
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
constexpr float kSwayDamping = 0.2f;      // 1/s
constexpr float kTrolleyAccel = 0.3f;    // m/s^2, average: the trolley speeds up smoothly,
constexpr float kTrolleyBrake = 0.3f;    // m/s^2, average: runs at a constant speed and brakes
constexpr float kLowerAccel = 0.6f;      // m/s^2, average: the hoist gathers speed on the way down, then keeps it
constexpr float kAccelLimit = 10.0f;     // m/s^2: a stronger ramp (on average) pushes the load only this much
constexpr float kAccelGain = 1.0f;       // how strongly that push swings the load
constexpr float kSettleWeight = 1.0f;    // share of its weight a box falls flat with (1: it follows the hoist down)
constexpr bool kStartWhereItEnds = true;  // the box starts the first cycle where every later one leaves it

constexpr float kNoBrake = std::numeric_limits<float>::infinity();

// The load in the spreader's own frame.
constexpr float kHalfBox = 0.5f * kContainerWidth;
constexpr float kBoxDrop = 0.15f + kContainerHeight;  // spreader centre -> underside of the box
constexpr float kTouch = 1e-4f;                       // metres: closer than this is contact
constexpr float kMinLanding = 0.02f;                  // metres of hoist travel over which the ropes go slack
constexpr float kTaut = 0.002f;                       // metres of lift below which the ropes do not hold the box
constexpr float kPullRate = 30.0f;                    // 1/s: the ropes turn the box at once ...
constexpr float kAirRate = 12.0f;                     // ... and what is left of a difference goes in the air

// A box turning about one bottom edge (per unit of mass).
constexpr float kHalfTall = 0.5f * kContainerHeight;
constexpr float kEdgeInertia = 4.0f * (kHalfBox * kHalfBox + kHalfTall * kHalfTall) / 3.0f;

// How far the middle of the underside is raised by a tilt with one edge down.
float edgeLift(float angle) { return kHalfBox * std::sin(std::fabs(angle)); }

// How far leaning ropes of the same length raise the box; reach = ropes + box,
// from the pivot to the underside.
float leanLift(float angle, float reach) { return reach * (1.0f - std::cos(angle)); }
}  // namespace

void CraneMotion::useDefaultKeyframes() {
    // The same cycle as assets/crane_keyframes.txt: carry a box from lane 0 to lane 2 and back.
    trolley_.clear();
    hoist_.clear();
    period_ = 58.5f;
    for (auto [t, v] : {std::pair{2.0f, -5.5f}, {17.7f, 5.5f}, {20.3f, 5.5f}, {35.0f, 5.5f},
                        {49.0f, -5.5f}, {58.0f, -5.5f}})
        trolley_.add(t, v);
    for (auto [t, v] : {std::pair{0.0f, 7.92f}, {5.0f, 11.0f}, {22.7f, 11.0f}, {27.9f, 7.92f},
                        {29.9f, 7.92f}, {33.4f, 11.0f}, {51.75f, 11.0f}, {57.0f, 7.92f},
                        {58.5f, 7.92f}})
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

// Up: eased between the keys. Down: gathers speed and keeps it to the last key.
// Nothing brakes the box in the air: the stack under it stops it.
float CraneMotion::hoistAt(float time) const {
    return hoist_.fallingAt(time) ? hoist_.cruiseAt(time, kLowerAccel, kNoBrake) : hoist_.valueAt(time);
}

void CraneMotion::reset() {
    time_ = 0.0f;
    trolleyX_ = trolley_.cruiseAt(0.0f, kTrolleyAccel, kTrolleyBrake);
    spreaderY_ = hoistAt(0.0f);
    trolleyVelocity_ = 0.0f;
    sway_ = swayVelocity_ = 0.0f;
    seatedY_ = spreaderY_;
    for (float t = 0.0f; t <= period_; t += 0.25f) seatedY_ = std::min(seatedY_, hoistAt(t));
    boxTilt_ = tiltOffset_ = tiltVelocity_ = 0.0f;
    slack_ = landingSlack_ = 0.0f;
    landingHeight_ = kMinLanding;
    restX_ = trolleyX_;
    onStack_ = spreaderY_ - seatedY_ <= kTouch;
    placeLoad(trolleyX_);
    if (kStartWhereItEnds) settleIntoCycle();
}

// Runs whole cycles unseen until one ends where it began. The box then stands at
// the start exactly where the last landing leaves it, so the cycle has no seam.
void CraneMotion::settleIntoCycle() {
    constexpr int kMaxCycles = 30;
    constexpr float kSameSpot = 0.0005f;  // metres
    const int steps = std::max(1, static_cast<int>(std::ceil(period_ * 60.0f)));
    for (int cycle = 0; cycle < kMaxCycles; ++cycle) {
        const float before = loadX_;
        time_ = 0.0f;
        for (int i = 0; i < steps; ++i) update(period_ / steps);
        if (std::fabs(loadX_ - before) < kSameSpot) break;
    }
    time_ = 0.0f;
}

void CraneMotion::update(float dt) {
    if (dt <= 0.0f) return;
    time_ = std::fmod(time_ + dt, period_);
    const float x = trolley_.cruiseAt(time_, kTrolleyAccel, kTrolleyBrake);
    const float velocity = (x - trolleyX_) / dt;
    const float acceleration = (velocity - trolleyVelocity_) / dt;
    trolleyX_ = x;
    trolleyVelocity_ = velocity;
    const float previousY = spreaderY_;
    spreaderY_ = hoistAt(time_);

    const float height = spreaderY_ - seatedY_;  // of the hoist above its resting height
    const float reach = std::max(1.0f, kRopeTopY - spreaderY_) + kBoxDrop;
    if (!onStack_) {
        // The whole ramp is scaled down, not cut off at the limit, so the push stays smooth.
        // The acceleration is a difference over two steps: its middle is one step back.
        const float rate = trolley_.cruiseRate(time_ - dt, kTrolleyAccel, kTrolleyBrake);
        swing(dt, rate > kAccelLimit ? acceleration * kAccelLimit / rate : acceleration);
        boxTilt_ = sway_ + tiltOffset_;
        const float middle = height + leanLift(sway_, reach) - slack_;  // of the underside, above the stack
        if (middle <= edgeLift(sway_) + kTouch) {
            // The lower bottom edge touches first and stays where it landed;
            // the box is not pulled to the middle of the stack.
            const float side = boxTilt_ < 0.0f ? -1.0f : 1.0f;
            // The edge met the stack within this step: only as much tilt as the middle leaves room for.
            boxTilt_ = side * std::min(std::fabs(boxTilt_), std::asin(std::clamp(middle / kHalfBox, 0.0f, 1.0f)));
            restX_ = trolleyX_ + reach * std::sin(sway_) + side * kHalfBox * (1.0f - std::cos(boxTilt_));
            // On the way down to flat the ropes go slack by what their lean had raised.
            landingSlack_ = leanLift(sway_, reach);
            landingHeight_ = std::max(kMinLanding, height);
            // The turn starts at the speed the ropes were coming down with, so with all of
            // its weight the box goes flat as a continuation of the hoist's motion.
            const float lowering = std::min(0.0f, spreaderY_ - previousY) / dt;
            tiltVelocity_ = side * std::sqrt(kSettleWeight) * lowering *
                            (1.0f + landingSlack_ / landingHeight_) / (kHalfBox * std::cos(boxTilt_));
            onStack_ = true;
        }
    } else {
        standOnStack(dt, height, reach);
    }

    const float side = boxTilt_ < 0.0f ? -1.0f : 1.0f;
    placeLoad(onStack_ ? restX_ - side * kHalfBox * (1.0f - std::cos(boxTilt_))
                       : trolleyX_ + reach * std::sin(sway_));
}

// Pendulum of length L hanging from the trolley, pushed by its acceleration:
//   theta'' = -(g/L) sin(theta) - c theta' - (a/L) cos(theta)
void CraneMotion::swing(float dt, float acceleration) {
    const float length = std::max(1.0f, kRopeTopY - spreaderY_);
    const float push = acceleration * kAccelGain;
    const float accel = -(kGravity / length) * std::sin(sway_) - kSwayDamping * swayVelocity_ -
                        (push / length) * std::cos(sway_);
    swayVelocity_ += accel * dt;
    sway_ += swayVelocity_ * dt;
    tiltOffset_ *= std::exp(-kAirRate * dt);
    slack_ *= std::exp(-kAirRate * dt);
}

// The box touches the stack: it turns about one bottom edge, down to flat as
// the hoist lowers, or up from flat as the ropes pull. The ropes lean from the
// trolley to wherever the box stands, so either the hoist or a trolley driving
// away raises one side before the other; the box swings once it is free.
// Where the ropes do not hold it, it falls flat by its own weight: slowly at
// first, then faster. A loaded box is too heavy to bounce: once flat it lies still.
void CraneMotion::standOnStack(float dt, float height, float reach) {
    const float side = boxTilt_ < 0.0f ? -1.0f : 1.0f;
    const float x = restX_ - side * kHalfBox * (1.0f - std::cos(boxTilt_));
    sway_ = std::asin(std::clamp((x - trolleyX_) / reach, -1.0f, 1.0f));
    slack_ = landingSlack_ * std::max(0.0f, 1.0f - height / landingHeight_);
    const float lift = std::max(0.0f, height + leanLift(sway_, reach) - slack_);
    if (lift > edgeLift(sway_) + kTouch) {  // the last edge leaves the stack
        onStack_ = false;
        swayVelocity_ = -trolleyVelocity_ / (reach * std::cos(sway_));
        tiltOffset_ = boxTilt_ - sway_;
        return;
    }
    swayVelocity_ = 0.0f;
    const float target = std::copysign(std::asin(std::min(1.0f, lift / kHalfBox)), sway_);
    const float before = boxTilt_;
    const float pull = sway_ < 0.0f ? -1.0f : 1.0f;  // the way the ropes tilt the box
    if (boxTilt_ != 0.0f || tiltVelocity_ != 0.0f) {
        const float weight = kSettleWeight * kGravity *
                             (kHalfBox * std::cos(boxTilt_) - kHalfTall * std::sin(std::fabs(boxTilt_)));
        tiltVelocity_ -= side * weight / kEdgeInertia * dt;
        boxTilt_ += tiltVelocity_ * dt;
        if (boxTilt_ * before <= 0.0f) boxTilt_ = tiltVelocity_ = 0.0f;  // the other edge is down too
    }
    if (lift > kTaut && pull * boxTilt_ < pull * target) {  // the ropes are taut and hold it up
        boxTilt_ = before + (target - before) * (pull * target < pull * before ? 1.0f : 1.0f - std::exp(-kPullRate * dt));
        tiltVelocity_ = (boxTilt_ - before) / dt;
    }
}

// From the middle of the box's underside to the spreader the draw code needs.
void CraneMotion::placeLoad(float x) {
    const float reach = std::max(1.0f, kRopeTopY - spreaderY_) + kBoxDrop;
    const float stackTop = seatedY_ - kBoxDrop;
    const float hanging = kRopeTopY - reach * std::cos(sway_) - slack_;
    const float standing = stackTop + edgeLift(boxTilt_);
    const float y = std::max(hanging, standing);  // never into the stack
    loadX_ = x - kBoxDrop * std::sin(boxTilt_);
    loadY_ = y + kBoxDrop * std::cos(boxTilt_);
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
        distance_ = path_.distanceAtParameter(parameter_);  // so K goes on from here, not from the start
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
