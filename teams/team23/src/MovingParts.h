// Phase 2: drawing of the parts that move. Each function only reads the
// state of its motion (Motions.h) and turns it into transformations.
#pragma once

#include "Layout.h"
#include "Motions.h"

namespace team23 {

// Delivery drone: body -> 4 arms -> spinning rotors, with a parcel under it.
void drawDrone(const DroneFlight& drone);

// The Bézier path, its control polygon and the de Casteljau check point.
void drawDronePath(const BezierPath& path, const glm::vec3& checkPoint);

// The two lawn sprinklers: turning heads and their water drops.
void drawSprinklers(const SprinklerSystem& sprinklers);

// Flagpoles (static) and the flags that swing about them.
void drawFlagpoles(const Layout& l);
void drawFlags(const Layout& l, const FlagWave& wave);

}  // namespace team23
