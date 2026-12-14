// Every solid thing on the plot, as axis-aligned boxes for the walking visitor.
//
// The city's walker is a 0.3 m-radius capsule with gravity: it is pushed out of
// any box between its feet + 0.45 m and its head (1.8 m), climbs boxes up to
// 0.45 m high (steps, curbs), stands on the top of a box (floors, landings) and
// stops under a box above its head (ceilings) when it jumps. So walls get
// one box from the ground up, floors and stairs are boxes you stand on, and
// furniture gets one box per group. Only water (the sprinklers) has none.
//
// Colliders are fixed: the city takes them once, in init(), and cannot move or
// remove them. So a moving part gets a box only where it always is (the
// barrier post, the stretch of lane the docking truck never leaves); the rest
// of its path stays walkable, and MyZone's safety sensors make the part wait
// or open for the visitor instead (the boom lifts, the truck stops, the roller
// door rolls up), so it never moves through anyone.

#include "Interiors.h"

#include <algorithm>
#include <utility>

#include "Fixtures.h"
#include "Motions.h"

namespace team23 {

namespace {

struct Collector {
    std::vector<SolidBox> boxes;
    void add(glm::vec3 a, glm::vec3 b) { boxes.push_back({glm::min(a, b), glm::max(a, b)}); }
    // A footprint centred at (x, z), turned by 0 or 90 degrees.
    void footprint(float x, float z, float sx, float sz, float y0, float y1, float yaw = 0.0f) {
        if (static_cast<int>(yaw + 45.0f) / 90 % 2 == 1) std::swap(sx, sz);
        add({x - 0.5f * sx, y0, z - 0.5f * sz}, {x + 0.5f * sx, y1, z + 0.5f * sz});
    }
    void parts(const Parts& ps, glm::vec3 origin) {
        for (const Part& p : ps)
            if (p.solid) add(origin + p.lo, origin + p.hi);
    }
};

void warehouse(Collector& c, const Layout& l) {
    const Warehouse& w = l.warehouse;
    const glm::vec3 o = w.position;
    const float W = w.width, D = w.depth, H = w.wallHeight, F = w.platformHeight, T = kWarehouseWallT;

    // The hall floor and the loading dock: one box you stand on, 1.2 m up.
    c.add(o + glm::vec3(-0.5f * W, 0.0f, -0.5f * D), o + glm::vec3(0.5f * W, F, 0.5f * D + w.platformDepth));
    // Walls. In the street wall the open dock doors, the bay 5 roller door
    // (its sensor rolls it up for anyone who comes) and the personnel door
    // are passable; the closed door of bay 2 is solid.
    c.add(o + glm::vec3(-0.5f * W, 0.0f, -0.5f * D), o + glm::vec3(0.5f * W, H, -0.5f * D + T));
    c.add(o + glm::vec3(-0.5f * W, 0.0f, -0.5f * D), o + glm::vec3(-0.5f * W + T, H, 0.5f * D));
    c.add(o + glm::vec3(0.5f * W - T, 0.0f, -0.5f * D), o + glm::vec3(0.5f * W, H, 0.5f * D));
    std::vector<Span2> open;
    for (int i = 0; i < static_cast<int>(w.bays.size()); ++i) {
        if (!w.bays[i].truckDocked && i != l.animatedBay) continue;
        const float x = bayCenterX(w, i);
        open.push_back({x - 0.5f * kDockDoorWidth, F, x + 0.5f * kDockDoorWidth, F + kDockDoorHeight});
    }
    const float px = warehousePersonnelDoorX(w);
    open.push_back({px - 0.5f * kPersonnelDoorWidth, F, px + 0.5f * kPersonnelDoorWidth, F + kPersonnelDoorHeight});
    for (const Span2& p : wallPieces(-0.5f * W, 0.5f * W, H, open))
        c.add(o + glm::vec3(p.x0, p.y0, 0.5f * D - T), o + glm::vec3(p.x1, p.y1, 0.5f * D));

    for (int i = 0; i < static_cast<int>(w.bays.size()); ++i) {
        const float x = o.x + bayCenterX(w, i), z = o.z + 0.5f * D;
        for (int sx = -1; sx <= 1; sx += 2) {
            c.add({x + sx * 1.75f - 0.175f, F, z}, {x + sx * 1.75f + 0.175f, F + 3.5f, z + 0.9f});  // shelter curtains
            c.add({x + sx * 1.2f - 0.125f, F - 0.45f, z + w.platformDepth},                        // rubber bumpers
                  {x + sx * 1.2f + 0.125f, F - 0.05f, z + w.platformDepth + 0.2f});
        }
    }
    // Forklift ramp: eight 0.15 m steps under the slope, with its handrails.
    const float rampX = o.x + 0.5f * W, zr0 = o.z + 0.5f * D, zr1 = zr0 + w.platformDepth;
    for (int k = 1; k <= 8; ++k) {
        const float x1 = rampX + 5.0f - 0.625f * (k - 1);
        c.add({x1 - 0.625f, 0.0f, zr0}, {x1, F * (k - 0.5f) / 8.0f, zr1});
    }
    for (const float z : {zr0 + 0.5f * w.platformDepth - 1.15f, zr0 + 0.5f * w.platformDepth + 1.15f})
        c.add({rampX, 0.0f, z - 0.05f}, {rampX + 5.0f, F + 1.0f, z + 0.05f});
    // Stair at the west end of the dock: five steps and two handrails.
    const float sx0 = o.x - 0.5f * W + 0.15f, sx1 = sx0 + 1.3f;
    const int steps = static_cast<int>(F / 0.2f + 0.5f) - 1;
    for (int k = 0; k < steps; ++k)
        c.add({sx0, 0.0f, zr1 + 0.28f * k}, {sx1, 0.2f * (steps - k), zr1 + 0.28f * (k + 1)});
    for (const float x : {sx0 - 0.05f, sx1}) c.add({x, 0.0f, zr1}, {x + 0.05f, F + 0.95f, zr1 + 0.28f * steps});

    c.parts(warehouseInterior(w), o);

    // The docking truck at bay 5 is 16.6 m long and moves 12.5 m, so the 4.1 m
    // of lane between those is under some part of it all the time: solid.
    // The rest of the lane is free; the truck stops for anyone in its path.
    const float bx = o.x + bayCenterX(w, l.animatedBay), dock = zr1 + kDockGap;
    c.add({bx - 0.5f * kTruckWidth, 0.0f, dock + DockingMotion::kApproachDistance},
          {bx + 0.5f * kTruckWidth, 4.0f, dock + kTruckLength});
}

void office(Collector& c, const Layout& l) {
    const Office& of = l.office;
    const glm::vec3 o = of.position;
    const float W = of.width, D = of.depth, T = kOfficeWallT, H = of.floorHeight * of.floors;

    c.add(o + glm::vec3(-0.5f * W, 0.0f, -0.5f * D), o + glm::vec3(0.5f * W, H, -0.5f * D + T));  // back
    c.add(o + glm::vec3(-0.5f * W, 0.0f, -0.5f * D), o + glm::vec3(-0.5f * W + T, H, 0.5f * D));  // gables
    c.add(o + glm::vec3(0.5f * W - T, 0.0f, -0.5f * D), o + glm::vec3(0.5f * W, H, 0.5f * D));
    const std::vector<Span2> door = {{of.doorX - kOfficeDoorLeaf, 0.0f, of.doorX + kOfficeDoorLeaf, kOfficeDoorHeight}};
    for (const Span2& p : wallPieces(-0.5f * W, 0.5f * W, H, door))  // street façade: windows are glass, solid
        c.add(o + glm::vec3(p.x0, p.y0, 0.5f * D - T), o + glm::vec3(p.x1, p.y1, 0.5f * D));

    // Floor slabs with the stairwell open, and the roof.
    const StairCore s = officeStairCore(of);
    const float xi1 = 0.5f * W - T, zi0 = -0.5f * D + T, zi1 = 0.5f * D - T;
    for (int k = 1; k <= of.floors; ++k) {
        const float y1 = of.floorHeight * k, y0 = y1 - kSlabT;
        if (k < of.floors) {
            c.add(o + glm::vec3(s.x1, y0, zi0), o + glm::vec3(xi1, y1, zi1));
            c.add(o + glm::vec3(s.x0, y0, s.zB1), o + glm::vec3(s.x1, y1, zi1));
        } else {
            c.add(o + glm::vec3(s.x0, y0, zi0), o + glm::vec3(xi1, y1, zi1));
        }
    }
    c.parts(officeInterior(of), o);
}

void gatehouse(Collector& c, const Layout& l) {
    const glm::vec3 g = l.gatehouse.position;
    const Rect& island = l.gateIsland;
    c.add({island.x0, 0.0f, island.z0}, {island.x1, kBoothBase, island.z1});  // the island is a 15 cm step
    const float b = kBoothBase, top = kBoothTop, T = 0.12f;
    c.add(g + glm::vec3(kBoothX0, b, -2.0f), g + glm::vec3(kBoothX0 + T, top, 2.0f));      // lane side (glazed)
    c.add(g + glm::vec3(kBoothX1 - T, b, -2.0f), g + glm::vec3(kBoothX1, top, kBoothDoorZ0));  // island side
    c.add(g + glm::vec3(kBoothX1 - T, b, kBoothDoorZ1), g + glm::vec3(kBoothX1, top, 2.0f));
    c.add(g + glm::vec3(kBoothX1 - T, b + 2.1f, kBoothDoorZ0), g + glm::vec3(kBoothX1, top, kBoothDoorZ1));
    c.add(g + glm::vec3(kBoothX0, b, -2.0f), g + glm::vec3(kBoothX1, top, -2.0f + T));    // back and street sides
    c.add(g + glm::vec3(kBoothX0, b, 2.0f - T), g + glm::vec3(kBoothX1, top, 2.0f));
    c.add(g + glm::vec3(kBoothX1, b, kBoothDoorZ1 - 0.02f), g + glm::vec3(kBoothX1 + 0.92f, b + 2.1f, kBoothDoorZ1 + 0.07f));  // open door
    c.parts(gatehouseInterior(), g);

    // Barrier post with the counterweight on top. The boom itself moves, so it
    // has no box: its sensor lifts it for walkers.
    const glm::vec3 pivot = g + glm::vec3(-2.6f, 1.15f, 0.5f);
    c.add({pivot.x - 0.225f, 0.0f, pivot.z - 0.225f}, {pivot.x + 0.55f, pivot.y + 0.2f, pivot.z + 0.225f});
    // Stop sign and the bollards on the island nose.
    c.add(g + glm::vec3(-2.7f, 0.0f, 3.5f), g + glm::vec3(-2.5f, 2.4f, 3.7f));
    for (int i = 0; i < 3; ++i) c.add(g + glm::vec3(-2.12f + 2.0f * i, 0.0f, 4.08f), g + glm::vec3(-1.88f + 2.0f * i, 1.05f, 4.32f));
}

void yard(Collector& c, const Layout& l, float gateWidth) {
    for (const ContainerSlot& s : l.containers) {
        if (s.tier != 0) continue;  // one collider per stack, from the ground up
        c.footprint(s.x, s.z, kContainerWidth, s.length, 0.0f, 3.0f * kContainerHeight, s.yawDegrees);
    }
    for (const VehicleSlot& t : l.trucks) {  // the origin is at the rear, the cab towards +z
        const bool across = static_cast<int>(t.yawDegrees + 45.0f) / 90 % 2 == 1;
        const float cx = across ? t.x + 0.5f * kTruckLength : t.x;
        const float cz = across ? t.z : t.z + 0.5f * kTruckLength;
        c.footprint(cx, cz, kTruckWidth, kTruckLength, 0.0f, 4.0f, t.yawDegrees);
    }
    for (const VehicleSlot& car : l.cars) c.footprint(car.x, car.z, 1.8f, 4.4f, 0.0f, 1.5f, car.yawDegrees);

    // Gantry crane: legs, sill beams and wheel bogies at each end of the span.
    const GantryCrane& cr = l.crane;
    for (int sx = -1; sx <= 1; sx += 2) {
        const float x = cr.position.x + sx * 0.5f * cr.span;
        c.add({x - 0.5f, 0.0f, cr.position.z - 0.5f * cr.legSpacing - 1.2f}, {x + 0.5f, 1.35f, cr.position.z + 0.5f * cr.legSpacing + 1.2f});
        for (int sz = -1; sz <= 1; sz += 2)
            c.footprint(x, cr.position.z + sz * 0.5f * cr.legSpacing, 0.8f, 0.8f, 0.0f, cr.height);
    }
    const glm::vec3 t = l.waterTower.position;
    for (int sx = -1; sx <= 1; sx += 2)
        for (int sz = -1; sz <= 1; sz += 2) c.footprint(t.x + sx * 2.2f, t.z + sz * 2.2f, 0.8f, 0.8f, 0.0f, l.waterTower.legHeight);

    for (const Placement& p : l.floodlights) c.footprint(p.x, p.z, 0.7f, 0.7f, 0.0f, 10.0f);
    for (const Placement& p : l.trees) c.footprint(p.x, p.z, 0.4f, 0.4f, 0.0f, 2.4f);
    for (const Placement& p : l.pallets) c.footprint(p.x, p.z, 1.2f, 1.0f, p.y, p.y + 1.2f, p.yawDegrees);
    for (const Placement& p : l.benches) c.footprint(p.x, p.z, 2.0f, 0.6f, p.y, p.y + 0.95f, p.yawDegrees);
    for (const Placement& p : l.flowerBeds) c.footprint(p.x, p.z, 3.0f, 1.2f, p.y, p.y + 0.52f, p.yawDegrees);
    for (const Flagpole& f : l.flagpoles) c.footprint(f.x, f.z, 0.15f, 0.15f, 0.0f, 7.0f);
    for (const glm::vec3& n : l.sprinklerNozzles) c.footprint(n.x, n.z, 0.15f, 0.15f, 0.0f, 0.5f);

    // Raised paving you step up onto (12 cm curbs) and the hedge.
    const Rect& plaza = l.officePlaza;
    c.add({plaza.x0, 0.0f, plaza.z0}, {plaza.x1, 0.12f, plaza.z1});
    c.add({l.sidewalk.x0, 0.0f, l.sidewalk.z0}, {l.sidewalk.x1, 0.12f, 37.5f});
    c.add({l.sidewalk.x0, 0.0f, 43.5f}, {l.sidewalk.x1, 0.12f, l.sidewalk.z1});
    const Rect& vp = l.visitorParking;
    const float hedgeZ = 0.5f * (vp.z1 + l.halfDepth - 0.3f);
    c.add({vp.x0, 0.0f, hedgeZ - 0.4f}, {vp.x1, 0.9f, hedgeZ + 0.4f});

    // The fence, except the gate.
    const float fx = l.halfWidth - 0.3f, fz = l.halfDepth - 0.3f, gate = 0.5f * gateWidth + 0.2f;
    c.add({-fx - 0.1f, 0.0f, -fz - 0.1f}, {fx + 0.1f, 2.2f, -fz + 0.1f});
    c.add({-fx - 0.1f, 0.0f, -fz}, {-fx + 0.1f, 2.2f, fz});
    c.add({fx - 0.1f, 0.0f, -fz}, {fx + 0.1f, 2.2f, fz});
    c.add({-fx, 0.0f, fz - 0.1f}, {-gate, 2.2f, fz + 0.1f});
    c.add({gate, 0.0f, fz - 0.1f}, {fx, 2.2f, fz + 0.1f});
}

}  // namespace

std::vector<SolidBox> plotColliders(const Layout& l, float gateWidth) {
    Collector c;
    warehouse(c, l);
    office(c, l);
    gatehouse(c, l);
    yard(c, l, gateWidth);
    return c.boxes;
}

}  // namespace team23
