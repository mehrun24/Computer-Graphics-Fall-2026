// Phase 2+: the insides of the buildings, and what makes everything solid.
//
// Every interior is a list of boxes (Part) in its building's own frame, so
// the same data is drawn (glTranslatef to the building, then the parts) and
// registered as colliders (the same boxes, moved by the building position).
// Things that are not boxes (plants, wheels, screens, glass) are drawn by
// their own functions below.
#pragma once

#include <vector>

#include "Geometry.h"
#include "Layout.h"

namespace team23 {

// ---------------------------------------------------------------- shared sizes

constexpr float kWarehouseWallT = 0.25f;  // insulated sandwich panels
constexpr float kOfficeWallT = 0.25f;
constexpr float kSlabT = 0.3f;            // office floor slabs
constexpr float kDockDoorWidth = 3.0f;
constexpr float kDockDoorHeight = 3.2f;
constexpr float kPersonnelDoorWidth = 1.0f;
constexpr float kPersonnelDoorHeight = 2.2f;
constexpr float kOfficeDoorLeaf = 1.0f;   // two glass leaves
constexpr float kOfficeDoorHeight = 2.3f;

// Office stairs: a U-shaped (dog-leg) stair in the back-left corner.
// 20 risers of 0.18 m per storey (3.6 m), 9 treads of 0.28 m per flight and
// a landing half-way. Flight 1 climbs towards -x in the back half (A), the
// landing turns it round, flight 2 climbs back towards +x in the front half (B).
constexpr float kRiser = 0.18f;
constexpr float kTread = 0.28f;
constexpr int kTreadsPerFlight = 9;
constexpr float kStairWidth = 1.2f;
constexpr float kSpineT = 0.1f;  // the wall between the two flights

struct StairCore {
    float x0, x1;  // x0 = inside of the west wall, x1 = foot of flight 1 / head of flight 2
    float landingX;  // the landing runs from x0 to landingX
    float zA0, zA1;  // half A (flight 1), against the back wall
    float zB0, zB1;  // half B (flight 2)
};
StairCore officeStairCore(const Office& o);

// Gatehouse booth, in the gatehouse frame (the booth floor is the island top).
constexpr float kBoothX0 = -1.0f, kBoothX1 = 2.0f;
constexpr float kBoothBase = 0.15f, kBoothTop = 2.95f;
constexpr float kBandBottom = 1.45f, kBandTop = 2.55f;
constexpr float kBoothDoorZ0 = 0.55f, kBoothDoorZ1 = 1.45f;

// Personnel door in the warehouse street wall, beside the forklift ramp.
float warehousePersonnelDoorX(const Warehouse& w);

// ------------------------------------------------------------------- parts

struct Part {
    glm::vec3 lo, hi;
    Rgb colour;
    bool draw;   // false: an invisible collider that stands for a group of parts
    bool solid;  // registered as a collider
};
using Parts = std::vector<Part>;

// In each building's frame (origin at the centre of its footprint on the ground).
Parts warehouseInterior(const Warehouse& w);
Parts officeInterior(const Office& o);
Parts gatehouseInterior();
void drawParts(const Parts& parts);

// The non-box details of each interior (drawn in the building frame).
void drawWarehouseInteriorDetails(const Warehouse& w);
void drawOfficeInteriorDetails(const Office& o);

// Translucent things, drawn last with blending on (in the plot frame).
void drawGlass(const Layout& l);

// Every collider of the plot, in plot coordinates.
struct SolidBox {
    glm::vec3 lo, hi;
};
std::vector<SolidBox> plotColliders(const Layout& l, float gateWidth);

}  // namespace team23
