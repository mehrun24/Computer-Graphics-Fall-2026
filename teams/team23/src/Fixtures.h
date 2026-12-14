// Objects of our own that the hub repeats many times: one function draws one
// object in its own frame, and Layout.h holds where each copy goes.
// Every object stands on y = 0 at the origin.
#pragma once

#include "Palette.h"

namespace team23 {

// Standard ISO container sizes, in metres.
constexpr float kContainerWidth = 2.44f;
constexpr float kContainerHeight = 2.59f;
constexpr float kContainer40ft = 12.19f;
constexpr float kContainer20ft = 6.06f;

// Semi-trailer truck sizes.
constexpr float kTruckLength = 16.6f;  // from the trailer's rear doors to the front bumper
constexpr float kTruckWidth = 2.55f;
constexpr float kTrailerFloor = 1.25f;

// A truck at a dock rests its trailer on the rubber bumpers, which stand 0.2 m
// out from the dock edge. The 0.45 m leveller lip bridges that gap: lifted by
// kLipOnTrailerDegrees its tip lies on the trailer floor, 5 cm above the dock.
constexpr float kDockGap = 0.21f;
constexpr float kLipLength = 0.45f;
constexpr float kLipOnTrailerDegrees = -19.0f;

// A shipping container; its length runs along z, the doors face +z.
void drawContainer(float length, const Rgb& colour);

// A semi-trailer truck. The origin is under the trailer's rear doors and the
// cab points to +z, so a truck backed into a dock needs only a translation.
// wheelDegrees turns every wheel about its axle (it rolls when the truck moves).
// rearOpen: the rear doors are swung round against the sides and the dark
// load space shows, as at a dock while it is loaded.
void drawTruck(const Rgb& cab, float wheelDegrees = 0.0f, bool rearOpen = false);

// A car, 4.4 m long, nose towards +z.
void drawCar(const Rgb& body);

// A 10 m yard floodlight mast with two lamp heads that face +z.
void drawFloodlight();

// A street tree, about 5 m tall.
void drawTree();

// A wrapped pallet of boxes, 1.2 x 1.0 m.
void drawPallet();

// A raised flower bed, 3 x 1.2 m, with a grid of flowers.
void drawFlowerBed();

// One fence panel from x = 0 to x = length, with its post at x = 0.
void drawFenceSegment(float length);

}  // namespace team23
