#include "Structures.h"

#include <cmath>

#include "Animation.h"
#include "Fixtures.h"
#include "Interiors.h"

namespace team23 {

using namespace citylab;

namespace {

constexpr float kRadToDeg = 57.2957795f;
constexpr float kBoomPivotX = -2.6f, kBoomPivotY = 1.15f, kBoomPivotZ = 0.5f;  // top of the barrier post

// ---------------------------------------------------------------- warehouse

constexpr float kSealDepth = 0.9f;

// The shell in the warehouse frame: origin at the centre of the footprint.
void drawWarehouseShell(const Warehouse& w) {
    const float W = w.width, D = w.depth, H = w.wallHeight;

    paint(palette::plinth);  // concrete plinth
    glPushMatrix();
    glTranslatef(0.0f, 0.6f, 0.0f);
    scaledBox(W + 0.1f, 1.2f, D + 0.1f);
    glPopMatrix();

    // Insulated metal walls, hollow so the hall can be entered. The street
    // wall has a hole for every dock door and for the personnel door.
    const float T = kWarehouseWallT;
    beginBatch();
    paint(palette::cladding);
    boxBetween({-0.5f * W, 0.0f, -0.5f * D}, {0.5f * W, H, -0.5f * D + T});          // back
    boxBetween({-0.5f * W, 0.0f, -0.5f * D + T}, {-0.5f * W + T, H, 0.5f * D - T});  // west
    boxBetween({0.5f * W - T, 0.0f, -0.5f * D + T}, {0.5f * W, H, 0.5f * D - T});    // east
    std::vector<Span2> openings;
    for (int i = 0; i < static_cast<int>(w.bays.size()); ++i) {
        const float x = bayCenterX(w, i);
        openings.push_back({x - 0.5f * kDockDoorWidth, 0.0f, x + 0.5f * kDockDoorWidth,  // down to the ground: the plinth fills below
                            w.platformHeight + kDockDoorHeight});
    }
    const float px = warehousePersonnelDoorX(w);
    openings.push_back({px - 0.5f * kPersonnelDoorWidth, 0.0f, px + 0.5f * kPersonnelDoorWidth,
                        w.platformHeight + kPersonnelDoorHeight});
    drawWall(wallPieces(-0.5f * W, 0.5f * W, H, openings), 0.5f * D - T, 0.5f * D);  // street wall

    paint(palette::brandBlue);  // brand band under the eaves, round the outside
    boxBetween({-0.5f * W - 0.03f, H - 1.4f, 0.5f * D}, {0.5f * W + 0.03f, H - 0.4f, 0.5f * D + 0.03f});
    boxBetween({-0.5f * W - 0.03f, H - 1.4f, -0.5f * D - 0.03f}, {0.5f * W + 0.03f, H - 0.4f, -0.5f * D});
    boxBetween({-0.5f * W - 0.03f, H - 1.4f, -0.5f * D}, {-0.5f * W, H - 0.4f, 0.5f * D});
    boxBetween({0.5f * W, H - 1.4f, -0.5f * D}, {0.5f * W + 0.03f, H - 0.4f, 0.5f * D});
    endBatch();

    // Personnel door: frame round the hole and a steel leaf standing open
    // against the inside of the wall, turned about its hinge.
    const float fy = w.platformHeight, z = 0.5f * D;
    paint(palette::frame);
    boxBetween({px - 0.6f, fy, z}, {px - 0.5f, fy + kPersonnelDoorHeight + 0.1f, z + 0.05f});
    boxBetween({px + 0.5f, fy, z}, {px + 0.6f, fy + kPersonnelDoorHeight + 0.1f, z + 0.05f});
    boxBetween({px - 0.6f, fy + kPersonnelDoorHeight, z}, {px + 0.6f, fy + kPersonnelDoorHeight + 0.1f, z + 0.05f});
    const glm::vec3 hinge(px + 0.5f, fy, z - T);
    paint(palette::brandBlue);
    glPushMatrix();
    glTranslatef(hinge.x, hinge.y, hinge.z);     // T(p)
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);         // R = Ry(-90): swung into the hall
    glTranslatef(-hinge.x, -hinge.y, -hinge.z);  // T(-p)
    boxBetween({px - 0.48f, fy, z - T - 0.05f}, {px + 0.48f, fy + kPersonnelDoorHeight - 0.02f, z - T});
    glPopMatrix();
    paint(palette::safetyGreen);  // exit sign over the door
    boxBetween({px - 0.3f, fy + 2.45f, z}, {px + 0.3f, fy + 2.7f, z + 0.06f});

    paint(palette::brandOrange);  // logo panel on the street façade
    glPushMatrix();
    glTranslatef(0.5f * W - 7.0f, H - 0.9f, 0.5f * D + 0.06f);
    scaledBox(8.0f, 0.7f, 0.06f);
    glPopMatrix();

    paint(palette::darkSteel);  // corner columns
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            glPushMatrix();
            glTranslatef(sx * 0.5f * W, H * 0.5f, sz * 0.5f * D);
            scaledBox(0.56f, H + 0.04f, 0.56f);  // a little bigger than the wall ends, so no face is shared
            glPopMatrix();
        }
    }

    glPushMatrix();  // sawtooth roof (hand-made shape), stretched over the hall
    glTranslatef(0.0f, H, 0.0f);
    glScalef(W - 0.2f, 2.4f, D - 0.2f);
    sawtoothRoof(6, palette::roofMetal, palette::glass);
    glPopMatrix();

    paint(palette::yardConcrete);  // loading dock along the +z wall
    glPushMatrix();
    // It starts where the plinth ends (5 cm in front of the wall), so the two tops do not overlap.
    glTranslatef(0.0f, 0.5f * w.platformHeight, 0.5f * D + 0.05f + 0.5f * (w.platformDepth - 0.05f));
    scaledBox(W, w.platformHeight, w.platformDepth - 0.05f);
    glPopMatrix();

    paint(palette::darkSteel);  // canopy over the dock doors
    glPushMatrix();
    glTranslatef(0.0f, w.platformHeight + 4.6f, 0.5f * D + 1.6f);
    scaledBox(W, 0.25f, 3.2f);
    glPopMatrix();
}

// One dock bay in its own frame: x = 0 at the door centre, z = 0 on the wall,
// y = 0 on the ground. Twelve parts, all relative to this frame.
void drawDockBay(float doorOpen, float lipDegrees, float platformHeight, float platformDepth) {
    const float floorY = platformHeight;

    paint(palette::frame);  // door frame round the hole in the wall: two jambs and a head
    const float jamb = 0.5f * kDockDoorWidth;
    boxBetween({-jamb - 0.25f, floorY, 0.0f}, {-jamb, floorY + kDockDoorHeight + 0.25f, 0.08f});
    boxBetween({jamb, floorY, 0.0f}, {jamb + 0.25f, floorY + kDockDoorHeight + 0.25f, 0.08f});
    boxBetween({-jamb, floorY + kDockDoorHeight, 0.0f}, {jamb, floorY + kDockDoorHeight + 0.25f, 0.08f});

    paint(palette::steel);  // roller door: doorOpen 0 = closed, 1 = rolled up to a 0.6 m drum
    const float doorShown = lerp(kDockDoorHeight, 0.6f, doorOpen);
    glPushMatrix();
    glTranslatef(0.0f, floorY + kDockDoorHeight - 0.5f * doorShown, 0.11f);
    scaledBox(kDockDoorWidth, doorShown, 0.06f);
    glPopMatrix();

    paint(palette::rubber);  // dock shelter: two side curtains and a head curtain
    for (int sx = -1; sx <= 1; sx += 2) {
        glPushMatrix();
        glTranslatef(sx * 1.75f, floorY + 1.75f, 0.01f + 0.5f * kSealDepth);  // 1 cm off the wall
        scaledBox(0.35f, 3.5f, kSealDepth);
        glPopMatrix();
    }
    glPushMatrix();
    glTranslatef(0.0f, floorY + 3.6f, 0.01f + 0.5f * kSealDepth);
    scaledBox(3.85f, 0.45f, kSealDepth);
    glPopMatrix();

    for (int sx = -1; sx <= 1; sx += 2) {  // rubber bumpers on the dock face
        glPushMatrix();
        glTranslatef(sx * 1.2f, floorY - 0.25f, platformDepth + 0.1f);
        scaledBox(0.25f, 0.4f, 0.2f);
        glPopMatrix();
    }

    paint(palette::steel);  // dock-leveller deck, flush with the dock
    glPushMatrix();
    glTranslatef(0.0f, floorY + 0.015f, 0.5f * platformDepth);
    scaledBox(2.0f, 0.02f, platformDepth - 0.1f);
    glPopMatrix();

    // Leveller lip (hand-made wedge), turned about its hinge on the dock edge.
    const glm::vec3 hinge(0.0f, floorY, platformDepth);
    paint(palette::markingYellow);
    glPushMatrix();
    glTranslatef(hinge.x, hinge.y, hinge.z);     // T(p)
    glRotatef(lipDegrees, 1.0f, 0.0f, 0.0f);      // R = Rx(lip)
    glTranslatef(-hinge.x, -hinge.y, -hinge.z);  // T(-p)
    glTranslatef(0.0f, floorY - 0.1f, platformDepth);  // resting place: hinge edge on the dock edge
    glScalef(2.0f, 0.1f, kLipLength);
    wedge();
    glPopMatrix();

    paint(palette::darkSteel);  // dock light: arm and lamp
    glPushMatrix();
    glTranslatef(2.25f, floorY + 3.0f, 0.4f);
    scaledBox(0.08f, 0.08f, 0.8f);
    glPopMatrix();
    paint(palette::markingYellow);
    glPushMatrix();
    glTranslatef(2.25f, floorY + 2.92f, 0.82f);
    scaledBox(0.26f, 0.18f, 0.22f);
    glPopMatrix();

    paint(palette::brandBlue);  // bay number plate
    glPushMatrix();
    glTranslatef(0.0f, floorY + 4.1f, 0.06f);
    scaledBox(0.9f, 0.4f, 0.05f);
    glPopMatrix();
}

// Forklift ramp (hand-made wedge) from the east end of the dock to the yard.
void drawForkliftRamp(const Warehouse& w) {
    paint(palette::yardConcrete);
    glPushMatrix();
    glTranslatef(0.5f * w.width, 0.0f, 0.5f * w.depth + 0.5f * w.platformDepth);
    glRotatef(90.0f, 0.0f, 1.0f, 0.0f);  // the slope runs towards +x
    glScalef(w.platformDepth, w.platformHeight, 5.0f);
    wedge();
    glPopMatrix();

    paint(palette::markingYellow);  // handrails on both sides of the ramp
    for (int sz = -1; sz <= 1; sz += 2) {
        glPushMatrix();
        glTranslatef(0.5f * w.width + 2.5f, 1.4f, 0.5f * w.depth + 0.5f * w.platformDepth + sz * 1.15f);
        glRotatef(-std::atan2(w.platformHeight, 5.0f) * kRadToDeg, 0.0f, 0.0f, 1.0f);  // follow the slope
        scaledBox(5.1f, 0.06f, 0.06f);
        glPopMatrix();
        for (int k = 0; k < 3; ++k) {  // posts under the rail
            const float x = 0.5f * w.width + 0.2f + 2.3f * static_cast<float>(k);
            const float ground = w.platformHeight * (1.0f - (x - 0.5f * w.width) / 5.0f);
            const float rail = 1.4f + (0.5f * w.width + 2.5f - x) * w.platformHeight / 5.0f;
            const float zr = 0.5f * w.depth + 0.5f * w.platformDepth + sz * 1.15f;
            boxBetween({x - 0.025f, ground, zr - 0.025f}, {x + 0.025f, rail, zr + 0.025f});
        }
    }
}

// Steel stair from the yard up to the west end of the loading dock, so people
// can reach the dock (and the hall) on foot. Five steps of 0.2 m.
void drawDockStairs(const Warehouse& w) {
    const float x0 = -0.5f * w.width + 0.15f, x1 = x0 + 1.3f;
    const float zEdge = 0.5f * w.depth + w.platformDepth;
    const int steps = static_cast<int>(w.platformHeight / 0.2f + 0.5f) - 1;
    paint(palette::steel);
    for (int k = 0; k < steps; ++k) {  // step k+1 from the top is (steps - k) * 0.2 m high
        const float top = 0.2f * static_cast<float>(steps - k);
        const float zNear = zEdge + 0.28f * static_cast<float>(k);
        boxBetween({x0, top - 0.06f, zNear}, {x1, top, zNear + 0.28f});
    }
    paint(palette::markingYellow);  // stringers with handrails on both sides
    for (const float x : {x0 - 0.05f, x1}) {
        boxBetween({x, 0.0f, zEdge + 0.28f * steps - 0.05f}, {x + 0.05f, 0.95f, zEdge + 0.28f * steps});
        boxBetween({x, w.platformHeight, zEdge}, {x + 0.05f, w.platformHeight + 0.95f, zEdge + 0.05f});
        glPushMatrix();
        glTranslatef(x + 0.025f, 0.92f + 0.5f * w.platformHeight, zEdge + 0.14f * steps);
        glRotatef(std::atan2(w.platformHeight, 0.28f * steps) * kRadToDeg, 1.0f, 0.0f, 0.0f);  // follow the slope
        scaledBox(0.05f, 0.05f, std::sqrt(0.0784f * steps * steps + w.platformHeight * w.platformHeight) + 0.2f);
        glPopMatrix();
    }
}

// ------------------------------------------------------------------- office

// In the window frame: origin at the sill centre, glass faces +z. The frame
// goes round a real hole in the wall (the glass itself is drawn in the glass
// pass, see drawGlass), so the offices can be seen from outside and the yard
// from inside.
void drawWindow() {
    beginBatch();
    paint(palette::frame);
    boxBetween({-1.3f, 0.0f, -0.05f}, {-1.2f, 1.9f, 0.05f});  // jambs
    boxBetween({1.2f, 0.0f, -0.05f}, {1.3f, 1.9f, 0.05f});
    boxBetween({-1.2f, 0.0f, -0.05f}, {1.2f, 0.1f, 0.05f});   // sill rail and head
    boxBetween({-1.2f, 1.8f, -0.05f}, {1.2f, 1.9f, 0.05f});
    paint(palette::officeWhite);  // sill
    boxBetween({-1.4f, -0.1f, -0.025f}, {1.4f, 0.0f, 0.225f});
    endBatch();
}

constexpr int kWindowsPerFacade = 6;

void drawOfficeFloor(const Office& o, int floor) {  // floor frame: y = 0 on the slab
    const float W = o.width, D = o.depth, fh = o.floorHeight;

    const float T = kOfficeWallT;
    const float pitch = W / kWindowsPerFacade;

    // Walls of this storey, hollow: a hole behind every window and the entrance.
    paint(palette::officeWhite);
    for (int side = 0; side < 2; ++side) {  // street façade (+z) and back façade (-z)
        std::vector<Span2> openings;
        for (int j = 0; j < kWindowsPerFacade; ++j) {
            const float x = -0.5f * W + pitch * (static_cast<float>(j) + 0.5f);
            if (floor == 0 && side == 0 && std::fabs(x - o.doorX) < pitch * 0.6f) continue;
            openings.push_back({x - 1.25f, 0.95f, x + 1.25f, 2.75f});  // the hole edges hide inside the frame
        }
        if (floor == 0 && side == 0)
            openings.push_back({o.doorX - kOfficeDoorLeaf, 0.0f, o.doorX + kOfficeDoorLeaf, kOfficeDoorHeight});
        glPushMatrix();
        glRotatef(180.0f * side, 0.0f, 1.0f, 0.0f);
        drawWall(wallPieces(-0.5f * W, 0.5f * W, fh, openings), 0.5f * D - T, 0.5f * D);
        glPopMatrix();
    }
    boxBetween({-0.5f * W, 0.0f, -0.5f * D + T}, {-0.5f * W + T, fh, 0.5f * D - T});  // gable walls
    boxBetween({0.5f * W - T, 0.0f, -0.5f * D + T}, {0.5f * W, fh, 0.5f * D - T});

    // The slab over this storey (the floor of the next one, or the roof), with
    // the stairwell left open between storeys.
    const StairCore sc = officeStairCore(o);
    const float y0 = fh - kSlabT;
    beginBatch();
    paint(palette::ceiling);
    if (floor + 1 < o.floors) {
        boxBetween({sc.x1, y0, -0.5f * D + T}, {0.5f * W - T, fh, 0.5f * D - T});
        boxBetween({sc.x0, y0, sc.zB1}, {sc.x1, fh, 0.5f * D - T});
    } else {
        boxBetween({-0.5f * W + T, y0, -0.5f * D + T}, {0.5f * W - T, fh, 0.5f * D - T});
    }
    paint(palette::brandBlue);  // slab edge band round the outside
    boxBetween({-0.5f * W - 0.1f, y0, 0.5f * D}, {0.5f * W + 0.1f, fh, 0.5f * D + 0.1f});
    boxBetween({-0.5f * W - 0.1f, y0, -0.5f * D - 0.1f}, {0.5f * W + 0.1f, fh, -0.5f * D});
    boxBetween({-0.5f * W - 0.1f, y0, -0.5f * D}, {-0.5f * W, fh, 0.5f * D});
    boxBetween({0.5f * W, y0, -0.5f * D}, {0.5f * W + 0.1f, fh, 0.5f * D});
    endBatch();

    for (int side = 0; side < 2; ++side) {
        for (int j = 0; j < kWindowsPerFacade; ++j) {
            const float x = -0.5f * W + pitch * (static_cast<float>(j) + 0.5f);
            if (floor == 0 && side == 0 && std::fabs(x - o.doorX) < pitch * 0.6f) continue;  // the entrance
            glPushMatrix();
            glRotatef(180.0f * side, 0.0f, 1.0f, 0.0f);
            glTranslatef(x, 0.9f, 0.5f * D);
            drawWindow();
            glPopMatrix();
        }
    }
}

}  // namespace

// The matrix of one entrance leaf (side -1 left, +1 right) in the office frame:
// rotation about the hinge at the outer edge of the opening.
void officeLeafMatrix(const Office& o, int side) {
    const glm::vec3 hinge(o.doorX + side * kOfficeDoorLeaf, 0.0f, 0.5f * o.depth + 0.08f);
    glTranslatef(hinge.x, hinge.y, hinge.z);                 // T(p)
    glRotatef(side * o.doorOpenDegrees, 0.0f, 1.0f, 0.0f);   // R: each leaf swings out to +z
    glTranslatef(-hinge.x, -hinge.y, -hinge.z);              // T(-p)
}

namespace {

void drawOfficeEntrance(const Office& o) {
    const float D = o.depth;
    const float leafWidth = 1.0f, leafHeight = 2.3f;

    paint(palette::frame);  // door frame round the hole: two jambs and a head
    const float x0 = o.doorX - leafWidth, x1 = o.doorX + leafWidth, z = 0.5f * D;
    boxBetween({x0 - 0.15f, 0.0f, z}, {x0, leafHeight + 0.2f, z + 0.06f});
    boxBetween({x1, 0.0f, z}, {x1 + 0.15f, leafHeight + 0.2f, z + 0.06f});
    boxBetween({x0, leafHeight, z}, {x1, leafHeight + 0.2f, z + 0.06f});

    // Both glass leaves stand open, each turned about its own hinge at the
    // edge of the opening: T(p) * Ry(-+open) * T(-p). Only the frames are
    // opaque; the glass is drawn in the glass pass with the same matrices.
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        officeLeafMatrix(o, side);
        const float a = side < 0 ? x0 : x1 - leafWidth;
        boxBetween({a + 0.02f, 0.14f, z + 0.06f}, {a + 0.08f, leafHeight, z + 0.11f});  // clear of the plaza
        boxBetween({a + leafWidth - 0.08f, 0.14f, z + 0.06f}, {a + leafWidth - 0.02f, leafHeight, z + 0.11f});
        boxBetween({a + 0.08f, 0.14f, z + 0.06f}, {a + leafWidth - 0.08f, 0.26f, z + 0.11f});
        boxBetween({a + 0.08f, leafHeight - 0.08f, z + 0.06f}, {a + leafWidth - 0.08f, leafHeight, z + 0.11f});
        glPopMatrix();
    }

    paint(palette::darkSteel);  // entrance canopy on two posts
    glPushMatrix();
    glTranslatef(o.doorX, 3.0f, 0.5f * D + 1.4f);
    scaledBox(5.0f, 0.2f, 2.8f);
    glPopMatrix();
    for (int sx = -1; sx <= 1; sx += 2) {
        glPushMatrix();
        glTranslatef(o.doorX + sx * 2.3f, 1.45f, 0.5f * D + 2.6f);
        scaledBox(0.15f, 2.9f, 0.15f);
        glPopMatrix();
    }
}

void drawOfficeRoof(const Office& o) {  // roof frame: y = 0 on the roof
    const float W = o.width, D = o.depth;

    paint(palette::officeWhite);  // parapet
    for (int sz = -1; sz <= 1; sz += 2) {
        glPushMatrix();
        glTranslatef(0.0f, 0.5f, sz * (0.5f * D - 0.1f));
        scaledBox(W, 1.0f, 0.2f);
        glPopMatrix();
    }
    paint(palette::steel);  // two air-handling units
    for (int sx = -1; sx <= 1; sx += 2) {
        glPushMatrix();
        glTranslatef(sx * 5.0f, 0.75f, -2.0f);
        scaledBox(3.0f, 1.5f, 2.0f);
        glPopMatrix();
    }
    paint(palette::officeWhite);  // stair head-house over the stairwell
    const StairCore sc = officeStairCore(o);
    boxBetween({sc.x0 - 0.25f, 0.0f, sc.zA0 - 0.25f}, {sc.x1 + 0.2f, 3.0f, sc.zB1 + 0.2f});

    paint(palette::brandBlue);  // company sign on the roof edge
    glPushMatrix();
    glTranslatef(0.0f, 1.8f, 0.5f * D - 0.3f);
    scaledBox(10.0f, 1.6f, 0.2f);
    glPopMatrix();
    paint(palette::brandOrange);
    glPushMatrix();
    glTranslatef(-3.6f, 1.8f, 0.5f * D - 0.15f);
    scaledBox(1.8f, 1.0f, 0.12f);
    glPopMatrix();
}

}  // namespace

// ------------------------------------------------------------------ public

void drawWarehouse(const Warehouse& w, int animatedBay) {
    glPushMatrix();  // level 1: the warehouse in the plot
    glTranslatef(w.position.x, w.position.y, w.position.z);
    drawWarehouseShell(w);
    for (int i = 0; i < static_cast<int>(w.bays.size()); ++i) {
        if (i == animatedBay) continue;  // drawn every frame by drawAnimatedDockBay
        const DockBay& bay = w.bays[i];
        glPushMatrix();  // level 2: one dock bay on the street wall
        glTranslatef(bayCenterX(w, i), 0.0f, 0.5f * w.depth);
        drawDockBay(bay.truckDocked ? 1.0f : 0.0f, bay.lipDegrees, w.platformHeight, w.platformDepth);  // level 3
        glPopMatrix();
    }
    drawForkliftRamp(w);
    drawDockStairs(w);
    glPopMatrix();
}

void drawAnimatedDockBay(const Warehouse& w, int bay, float doorOpen, float lipDegrees) {
    glPushMatrix();  // the same frames as drawWarehouse: warehouse -> bay -> parts
    glTranslatef(w.position.x, w.position.y, w.position.z);
    glTranslatef(bayCenterX(w, bay), 0.0f, 0.5f * w.depth);
    drawDockBay(doorOpen, lipDegrees, w.platformHeight, w.platformDepth);
    glPopMatrix();
}

void drawOffice(const Office& o) {
    glPushMatrix();  // level 1: the building
    glTranslatef(o.position.x, o.position.y, o.position.z);
    for (int floor = 0; floor < o.floors; ++floor) {
        glPushMatrix();  // level 2: one storey
        glTranslatef(0.0f, o.floorHeight * static_cast<float>(floor), 0.0f);
        drawOfficeFloor(o, floor);  // level 3: its windows
        glPopMatrix();
    }
    drawOfficeEntrance(o);
    glPushMatrix();
    glTranslatef(0.0f, o.floorHeight * static_cast<float>(o.floors), 0.0f);
    drawOfficeRoof(o);
    glPopMatrix();
    glPopMatrix();
}

void drawGatehouse(const Gatehouse& g) {
    glPushMatrix();
    glTranslatef(g.position.x, g.position.y, g.position.z);

    paint(palette::curb);  // traffic island
    glPushMatrix();
    glTranslatef(0.0f, 0.075f, 0.0f);
    scaledBox(6.0f, 0.15f, 9.0f);
    glPopMatrix();

    // Booth, hollow: 12 cm walls with a window band on three sides (the
    // glass is drawn in the glass pass) and a door on the island side.
    beginBatch();
    paint(palette::officeWhite);
    const float b = kBoothBase, T = 0.12f;
    const std::vector<Span2> band = {{-1.8f, kBandBottom - b, 1.8f, kBandTop - b}};
    for (const Span2& p : wallPieces(-2.0f, 2.0f, kBoothTop - b, band))  // lane side (-x), runs along z
        boxBetween({kBoothX0, b + p.y0, p.x0}, {kBoothX0 + T, b + p.y1, p.x1});
    const std::vector<Span2> door = {{kBoothDoorZ0, 0.0f, kBoothDoorZ1, 2.1f}};
    for (const Span2& p : wallPieces(-2.0f, 2.0f, kBoothTop - b, door))  // island side (+x)
        boxBetween({kBoothX1 - T, b + p.y0, p.x0}, {kBoothX1, b + p.y1, p.x1});
    const std::vector<Span2> sideBand = {{kBoothX0 + 0.3f, kBandBottom - b, kBoothX1 - 0.3f, kBandTop - b}};
    for (int sz = -1; sz <= 1; sz += 2) {  // back (-z) and street (+z) sides, run along x
        const float z0 = sz < 0 ? -2.0f : 2.0f - T;
        for (const Span2& p : wallPieces(kBoothX0 + T, kBoothX1 - T, kBoothTop - b, sideBand))
            boxBetween({p.x0, b + p.y0, z0}, {p.x1, b + p.y1, z0 + T});
    }
    endBatch();

    paint(palette::darkSteel);  // roof with an overhang
    glPushMatrix();
    glTranslatef(0.5f, 3.1f, 0.0f);
    scaledBox(4.0f, 0.25f, 5.0f);
    glPopMatrix();
    paint(palette::brandOrange);
    glPushMatrix();
    glTranslatef(0.5f, 3.1f, 0.0f);
    scaledBox(4.04f, 0.1f, 5.04f);
    glPopMatrix();

    // Door on the island side, standing open: turned -90 degrees about its
    // hinge at the street end of the opening, T(p) * Ry(-90) * T(-p).
    const glm::vec3 hinge(kBoothX1, b, kBoothDoorZ1);
    paint(palette::frame);
    glPushMatrix();
    glTranslatef(hinge.x, hinge.y, hinge.z);
    glRotatef(-90.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-hinge.x, -hinge.y, -hinge.z);
    boxBetween({kBoothX1, b, kBoothDoorZ0 + 0.02f}, {kBoothX1 + 0.05f, b + 2.08f, kBoothDoorZ1 - 0.02f});
    glPopMatrix();

    // Barrier post and boom: the boom turns about its pivot on top of the post.
    const glm::vec3 pivot(kBoomPivotX, kBoomPivotY, kBoomPivotZ);
    paint(palette::markingYellow);
    glPushMatrix();
    glTranslatef(pivot.x, 0.15f + 0.5f, pivot.z);
    scaledBox(0.45f, 1.0f, 0.45f);
    glPopMatrix();

    paint(palette::steel);  // stop sign
    glPushMatrix();
    glTranslatef(-2.6f, 0.15f, 3.6f);
    shapes::cylinder(0.05f, 2.2f, 6);
    glTranslatef(0.0f, 2.0f, 0.08f);
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);  // the disk faces +z
    paint(palette::warningRed);
    shapes::disk(0.35f, 8);
    glPopMatrix();

    paint(palette::markingYellow);  // bollards along the island nose
    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        glTranslatef(-2.0f + 2.0f * i, 0.15f, 4.2f);
        shapes::cylinder(0.12f, 0.9f, 8);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawBarrierBoom(const Gatehouse& g, float openDegrees) {
    const glm::vec3 pivot(kBoomPivotX, kBoomPivotY, kBoomPivotZ);
    glPushMatrix();
    glTranslatef(g.position.x, g.position.y, g.position.z);  // the gatehouse frame
    glPushMatrix();
    glTranslatef(pivot.x, pivot.y, pivot.z);                  // T(p)
    glRotatef(-openDegrees, 0.0f, 0.0f, 1.0f);       // R = Rz(-open): the boom lifts
    glTranslatef(-pivot.x, -pivot.y, -pivot.z);               // T(-p)
    constexpr int kStripes = 7;
    constexpr float kStripe = 0.8f;
    for (int k = 0; k < kStripes; ++k) {  // red and white stripes towards -x
        paint(k % 2 == 0 ? palette::warningRed : palette::white);
        glPushMatrix();
        glTranslatef(pivot.x - 0.3f - kStripe * (static_cast<float>(k) + 0.5f), pivot.y, pivot.z);
        scaledBox(kStripe, 0.12f, 0.1f);
        glPopMatrix();
    }
    paint(palette::darkSteel);  // counterweight behind the pivot
    glPushMatrix();
    glTranslatef(pivot.x + 0.1f, pivot.y, pivot.z);
    scaledBox(0.8f, 0.3f, 0.25f);
    glPopMatrix();
    glPopMatrix();

    glPopMatrix();
}

void drawGantryCrane(const GantryCrane& c) {
    const float halfSpan = 0.5f * c.span, halfLegs = 0.5f * c.legSpacing, H = c.height;

    glPushMatrix();
    glTranslatef(c.position.x, c.position.y, c.position.z);

    for (int sx = -1; sx <= 1; sx += 2) {  // two leg frames
        glPushMatrix();
        glTranslatef(sx * halfSpan, 0.0f, 0.0f);

        paint(palette::craneYellow);
        for (int sz = -1; sz <= 1; sz += 2) {  // legs
            glPushMatrix();
            glTranslatef(0.0f, 0.5f * H, sz * halfLegs);
            scaledBox(0.8f, H, 0.8f);
            glPopMatrix();
        }
        glPushMatrix();  // sill beam
        glTranslatef(0.0f, 1.1f, 0.0f);
        scaledBox(0.9f, 0.5f, c.legSpacing + 1.6f);
        glPopMatrix();
        glPushMatrix();  // top cross beam
        glTranslatef(0.0f, H + 0.5f, 0.0f);
        scaledBox(1.0f, 1.0f, c.legSpacing);
        glPopMatrix();

        // Diagonal brace, turned about x to run from a leg foot up the frame.
        const float rise = 0.55f * H, run = c.legSpacing;
        glPushMatrix();
        glTranslatef(0.0f, 1.3f + 0.5f * rise, 0.0f);
        glRotatef(-std::atan2(rise, run) * kRadToDeg, 1.0f, 0.0f, 0.0f);
        scaledBox(0.3f, 0.3f, std::sqrt(rise * rise + run * run));
        glPopMatrix();

        paint(palette::darkSteel);  // wheel bogies on the rails
        for (int sz = -1; sz <= 1; sz += 2) {
            glPushMatrix();
            glTranslatef(0.0f, 0.4f, sz * (halfLegs + 0.3f));
            scaledBox(1.0f, 0.8f, 1.8f);
            glPopMatrix();
        }
        glPopMatrix();
    }

    paint(palette::craneYellow);  // two main girders across the span
    for (int sz = -1; sz <= 1; sz += 2) {
        glPushMatrix();
        glTranslatef(0.0f, H + 0.5f, sz * halfLegs);
        scaledBox(c.span + 1.6f, 1.0f, 0.9f);
        glPopMatrix();
    }

    paint(palette::brandBlue);  // name board towards the street
    glPushMatrix();
    glTranslatef(0.0f, H + 0.5f, halfLegs + 0.47f);
    scaledBox(8.0f, 0.8f, 0.05f);
    glPopMatrix();

    paint(palette::brandOrange);  // warning beacon
    glPushMatrix();
    glTranslatef(-halfSpan, H + 1.25f, halfLegs);
    shapes::sphere(0.3f, 8, 6);
    glPopMatrix();

    glPopMatrix();
}

void drawCraneTrolley(const GantryCrane& c, float trolleyX, float loadX, float loadY, float tiltDegrees) {
    const float H = c.height;
    const float ropeTop = H + 1.0f;  // the ropes leave the trolley here (trolley frame)

    glPushMatrix();  // level 1: the crane in the plot
    glTranslatef(c.position.x, c.position.y, c.position.z);

    glPushMatrix();  // level 2, joint 1: the trolley slides along the girders (x)
    glTranslatef(trolleyX, 0.0f, 0.0f);

    paint(palette::darkSteel);  // trolley frame riding on the girders
    glPushMatrix();
    glTranslatef(0.0f, H + 1.35f, 0.0f);
    scaledBox(3.2f, 0.7f, c.legSpacing + 0.6f);
    glPopMatrix();

    paint(palette::darkGlass);  // driver's cab under the trolley
    glPushMatrix();
    glTranslatef(1.0f, H - 0.9f, -1.4f);
    scaledBox(1.6f, 1.8f, 1.8f);
    glPopMatrix();

    glPushMatrix();  // level 3, joint 2: the load, where the hoist and the swing have carried it
    glTranslatef(loadX - trolleyX, loadY, 0.0f);
    glRotatef(tiltDegrees, 0.0f, 0.0f, 1.0f);  // flat on a stack, tilted while it hangs or lands
    paint(palette::brandOrange);               // spreader frame
    scaledBox(2.5f, 0.3f, kContainer40ft + 0.1f);
    glPushMatrix();  // the container it is carrying
    glTranslatef(0.0f, -0.15f - kContainerHeight, 0.0f);
    drawContainer(kContainer40ft, palette::containers[c.containerColour]);
    glPopMatrix();
    glPopMatrix();  // load

    // Four hoist ropes, each from the trolley to its own corner of the spreader.
    paint(palette::rubber);
    const float tilt = tiltDegrees / kRadToDeg;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float topX = sx * 0.8f;
        const float endX = loadX - trolleyX + topX * std::cos(tilt) - 0.15f * std::sin(tilt);
        const float endY = loadY + topX * std::sin(tilt) + 0.15f * std::cos(tilt);
        const float dx = endX - topX, dy = ropeTop - endY;
        for (int sz = -1; sz <= 1; sz += 2) {
            glPushMatrix();
            glTranslatef(0.5f * (topX + endX), 0.5f * (ropeTop + endY), sz * 4.5f);
            glRotatef(std::atan2(dx, dy) * kRadToDeg, 0.0f, 0.0f, 1.0f);
            scaledBox(0.06f, std::sqrt(dx * dx + dy * dy), 0.06f);
            glPopMatrix();
        }
    }

    glPopMatrix();  // trolley
    glPopMatrix();  // crane
}

void drawWaterTower(const WaterTower& t, const RevolvedSurface& tank) {
    constexpr float kLegOffset = 2.2f;
    const float legH = t.legHeight;

    glPushMatrix();
    glTranslatef(t.position.x, t.position.y, t.position.z);

    for (int side = 0; side < 4; ++side) {  // the same leg and bracing on each side, turned by 90 degrees
        glPushMatrix();
        glRotatef(90.0f * static_cast<float>(side), 0.0f, 1.0f, 0.0f);

        paint(palette::plinth);  // footing
        glPushMatrix();
        glTranslatef(kLegOffset, 0.2f, kLegOffset);
        scaledBox(0.8f, 0.4f, 0.8f);
        glPopMatrix();

        paint(palette::steel);  // leg
        glPushMatrix();
        glTranslatef(kLegOffset, 0.0f, kLegOffset);
        shapes::cylinder(0.2f, legH, 8);
        glPopMatrix();

        // X-bracing on this face, turned about z.
        const float rise = legH - 2.0f, run = 2.0f * kLegOffset;
        const float angle = std::atan2(rise, run) * kRadToDeg;
        for (int dir = -1; dir <= 1; dir += 2) {
            glPushMatrix();
            glTranslatef(0.0f, 1.0f + 0.5f * rise, kLegOffset);
            glRotatef(dir * angle, 0.0f, 0.0f, 1.0f);
            scaledBox(std::sqrt(rise * rise + run * run), 0.08f, 0.08f);
            glPopMatrix();
        }
        glPopMatrix();
    }

    paint(palette::darkSteel);  // gallery deck and its railing
    glPushMatrix();
    glTranslatef(0.0f, legH, 0.0f);
    shapes::cylinder(3.4f, 0.2f, 24);
    glTranslatef(0.0f, 1.0f, 0.0f);
    shapes::torus(3.35f, 0.04f, 24, 4);
    glPopMatrix();

    paint(palette::officeWhite);  // tank: surface of revolution
    glPushMatrix();
    glTranslatef(0.0f, legH + 0.2f, 0.0f);
    tank.draw();
    paint(palette::brandBlue);  // brand band round the tank
    glTranslatef(0.0f, 2.6f, 0.0f);
    shapes::cylinder(3.03f, 1.2f, 24, false);
    glPopMatrix();

    paint(palette::warningRed);  // aircraft-warning light on the top
    glPushMatrix();
    glTranslatef(0.0f, legH + 0.2f + 6.25f, 0.0f);
    shapes::cylinder(0.06f, 0.9f, 6);
    glTranslatef(0.0f, 1.0f, 0.0f);
    shapes::sphere(0.2f, 8, 6);
    glPopMatrix();

    glPopMatrix();
}

}  // namespace team23
