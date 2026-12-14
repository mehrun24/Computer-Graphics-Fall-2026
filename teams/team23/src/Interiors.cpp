#include "Interiors.h"

#include <algorithm>
#include <cmath>

#include "Fixtures.h"
#include "Motions.h"
#include "Structures.h"

namespace team23 {

using namespace citylab;

namespace {

constexpr float kGlassAlpha = 0.32f;
constexpr Rgb kGlassTint{0.55f, 0.72f, 0.80f};

void add(Parts& p, glm::vec3 lo, glm::vec3 hi, const Rgb& c, bool solid = false) {
    p.push_back({lo, hi, c, true, solid});
}
void addSolid(Parts& p, glm::vec3 lo, glm::vec3 hi) {  // invisible: one collider for a group of parts
    p.push_back({lo, hi, palette::white, false, true});
}

// Lamps and screens glow a little: emission is reset after drawing them.
void glowOn(const Rgb& c, float k) {
    const GLfloat e[4] = {c.r * k, c.g * k, c.b * k, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, e);
}
void glowOff() {
    const GLfloat black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, black);
}

// A simple chair: seat and back. facing = +1 means the sitter looks towards +z.
void addChair(Parts& p, float x, float z, float floorY, int facing) {
    add(p, {x - 0.04f, floorY, z - 0.04f}, {x + 0.04f, floorY + 0.45f, z + 0.04f}, palette::darkSteel);
    add(p, {x - 0.25f, floorY + 0.45f, z - 0.25f}, {x + 0.25f, floorY + 0.52f, z + 0.25f}, palette::chairFabric);
    const float zb = z - facing * 0.25f;
    add(p, {x - 0.24f, floorY + 0.52f, std::min(zb, zb + facing * 0.06f)},
        {x + 0.24f, floorY + 1.05f, std::max(zb, zb + facing * 0.06f)}, palette::chairFabric);
}

// A wrapped pallet load standing at (x, z): wooden base and goods.
void addPalletLoad(Parts& p, float x, float z, float floorY, const Rgb& goods, float height) {
    add(p, {x - 0.6f, floorY, z - 0.5f}, {x + 0.6f, floorY + 0.15f, z + 0.5f}, palette::palletWood);
    add(p, {x - 0.55f, floorY + 0.15f, z - 0.46f}, {x + 0.55f, floorY + 0.15f + height, z + 0.46f}, goods);
}

// A counterbalance forklift with its forks towards +z (dir = +1) or -z (dir = -1).
void addForklift(Parts& p, float x, float z, float floorY, int dir, bool loaded) {
    auto Z = [&](float local) { return z + dir * local; };
    auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1, const Rgb& c) {
        add(p, {x + x0, floorY + y0, std::min(Z(z0), Z(z1))}, {x + x1, floorY + y1, std::max(Z(z0), Z(z1))}, c);
    };
    box(-0.55f, 0.2f, -1.2f, 0.55f, 1.0f, 0.6f, palette::brandOrange);    // body
    box(-0.58f, 0.22f, -1.5f, 0.58f, 1.25f, -1.1f, palette::darkSteel);    // counterweight
    box(-0.25f, 1.0f, -0.9f, 0.25f, 1.15f, -0.4f, palette::chairFabric);  // seat
    box(-0.25f, 1.15f, -1.0f, 0.25f, 1.65f, -0.9f, palette::chairFabric); // backrest
    for (int sx = -1; sx <= 1; sx += 2) {                                 // overhead guard posts
        box(sx * 0.5f - 0.04f, 1.0f, 0.35f, sx * 0.5f + 0.04f, 2.15f, 0.43f, palette::darkSteel);
        box(sx * 0.5f - 0.04f, 1.0f, -1.05f, sx * 0.5f + 0.04f, 2.15f, -0.97f, palette::darkSteel);
        box(sx * 0.35f - 0.06f, 0.1f, 0.65f, sx * 0.35f + 0.06f, 2.4f, 0.77f, palette::darkSteel);  // mast
        box(sx * 0.3f - 0.06f, 0.05f, 0.8f, sx * 0.3f + 0.06f, 0.1f, 2.0f, palette::steel);         // forks
        for (const float zw : {0.3f, -1.05f})                                                       // wheels
            box(sx * 0.6f - 0.12f, 0.0f, zw - 0.25f, sx * 0.6f + 0.12f, 0.5f, zw + 0.25f, palette::rubber);
    }
    box(-0.55f, 2.15f, -1.05f, 0.55f, 2.22f, 0.43f, palette::darkSteel);  // guard roof
    box(-0.45f, 0.05f, 0.78f, 0.45f, 1.0f, 0.82f, palette::steel);       // carriage
    if (loaded) {
        box(-0.6f, 0.1f, 0.85f, 0.6f, 0.25f, 1.95f, palette::palletWood);
        box(-0.55f, 0.25f, 0.88f, 0.55f, 1.3f, 1.92f, palette::wrapFilm);
    }
    addSolid(p, {x - 0.7f, floorY, std::min(Z(-1.55f), Z(2.0f))}, {x + 0.7f, floorY + 2.4f, std::max(Z(-1.55f), Z(2.0f))});
}

// ----------------------------------------------------------- warehouse plan

struct RackRow {
    float zCentre, depth;
    bool doubleSided;
};
constexpr float kRackX0 = -18.0f, kRackX1 = 22.0f;
constexpr int kRackBays = 12;
constexpr float kRackHeight = 6.2f;
const RackRow kRackRows[] = {{-13.15f, 1.1f, false}, {-8.15f, 2.3f, true}, {-2.65f, 2.3f, true}};
const float kBeamLevels[] = {2.0f, 4.0f};  // above the hall floor

// Shipping office in the west corner of the staging area.
constexpr float kShipX0 = -25.75f, kShipX1 = -20.5f, kShipZ0 = 0.3f, kShipZ1 = 6.0f;
constexpr float kShipDoorZ0 = 0.9f, kShipDoorZ1 = 1.8f;
constexpr float kShipSill = 1.0f, kShipHead = 2.6f, kShipTop = 3.0f;

// Hash for "random" but fixed choices (which rack slot is full, which colour).
int pick(int a, int b, int c) { return ((a * 73856093) ^ (b * 19349663) ^ (c * 83492791)) & 0x7fffffff; }

}  // namespace

float warehousePersonnelDoorX(const Warehouse& w) { return 0.5f * w.width - 1.5f; }

StairCore officeStairCore(const Office& o) {
    StairCore s;
    s.x0 = -0.5f * o.width + kOfficeWallT;
    s.landingX = s.x0 + 1.48f;
    s.x1 = s.landingX + kTreadsPerFlight * kTread;
    s.zA0 = -0.5f * o.depth + kOfficeWallT;
    s.zA1 = s.zA0 + kStairWidth;
    s.zB0 = s.zA1 + kSpineT;
    s.zB1 = s.zB0 + kStairWidth;
    return s;
}

void drawParts(const Parts& parts) {
    beginBatch();  // the whole interior is one glBegin(GL_QUADS)
    for (const Part& p : parts) {
        if (!p.draw) continue;
        paint(p.colour);
        boxBetween(p.lo, p.hi);
    }
    endBatch();
}

// ================================================================ warehouse

Parts warehouseInterior(const Warehouse& w) {
    Parts p;
    const float F = w.platformHeight;  // the hall floor is at dock height
    const float D = w.depth, H = w.wallHeight;
    const Rgb goods[] = {palette::cardboard, palette::wrapFilm, palette::brandBlue, palette::cardboard,
                         palette::containers[2], palette::wrapFilm};

    // Selective pallet racking: blue uprights, orange beams, two beam levels
    // over a floor level, 12 bays per row.
    const float bay = (kRackX1 - kRackX0) / kRackBays;
    for (int r = 0; r < 3; ++r) {
        const RackRow& row = kRackRows[r];
        const float z0 = row.zCentre - 0.5f * row.depth, z1 = row.zCentre + 0.5f * row.depth;
        for (int f = 0; f <= kRackBays; ++f) {
            const float x = kRackX0 + bay * f;
            for (const float z : {z0, z1})
                add(p, {x - 0.05f, F, z - (z == z0 ? 0.0f : 0.1f)}, {x + 0.05f, F + kRackHeight, z + (z == z0 ? 0.1f : 0.0f)},
                    palette::rackBlue);
        }
        for (const float y : kBeamLevels) {
            // Beams stand 2 cm proud of the uprights so their faces never share a plane.
            add(p, {kRackX0 - 0.02f, F + y - 0.14f, z1 - 0.08f}, {kRackX1 + 0.02f, F + y, z1 + 0.02f}, palette::rackOrange);
            add(p, {kRackX0 - 0.02f, F + y - 0.14f, z0 - 0.02f}, {kRackX1 + 0.02f, F + y, z0 + 0.08f}, palette::rackOrange);
        }
        // Pallet loads: one or two sides, three levels, about 3 in 4 slots full.
        const int sides = row.doubleSided ? 2 : 1;
        for (int s = 0; s < sides; ++s) {
            const float sz0 = row.doubleSided ? (s == 0 ? z0 : row.zCentre + 0.05f) : z0;
            const float sz1 = row.doubleSided ? (s == 0 ? row.zCentre - 0.05f : z1) : z1;
            for (int b = 0; b < kRackBays; ++b) {
                for (int level = 0; level < 3; ++level) {
                    const int h = pick(r * 2 + s, b, level);
                    if (h % 4 == 0) continue;  // an empty slot
                    const float y0 = F + (level == 0 ? 0.0f : kBeamLevels[level - 1]);
                    const float height = 1.1f + 0.1f * static_cast<float>(h % 5);
                    const float x0 = kRackX0 + bay * b + 0.15f, x1 = x0 + bay - 0.3f;
                    if (level == 0)  // on the beams the pallet hides behind the beam itself
                        add(p, {x0, y0, sz0 + 0.06f}, {x1, y0 + 0.14f, sz1 - 0.06f}, palette::palletWood);
                    add(p, {x0 + 0.05f, y0 + 0.14f, sz0 + 0.1f}, {x1 - 0.05f, y0 + 0.14f + height, sz1 - 0.1f},
                        goods[(h >> 3) % 6]);
                }
            }
        }
        addSolid(p, {kRackX0 - 0.1f, F, z0}, {kRackX1 + 0.1f, F + kRackHeight, z1});
        for (const float x : {kRackX0 - 0.45f, kRackX1 + 0.45f})  // yellow guard posts at the row ends
            add(p, {x - 0.12f, F, z1 - 0.3f}, {x + 0.12f, F + 1.0f, z1 - 0.06f}, palette::markingYellow, true);
    }
    // Steel roof columns, standing inside the double rows.
    for (const float x : {-8.5f, 8.5f})
        for (int r = 1; r < 3; ++r)
            add(p, {x - 0.2f, F, kRackRows[r].zCentre - 0.2f}, {x + 0.2f, H, kRackRows[r].zCentre + 0.2f}, palette::darkSteel,
                true);

    // Staging lanes in front of the busy docks: pallets waiting for the trucks.
    for (const int i : {0, 1, 3, 4}) {
        const float cx = bayCenterX(w, i);
        int n = 0;
        for (int row = 0; row < 3; ++row) {
            for (int col = -1; col <= 1; col += 2) {
                if (i == 4 && row == 2 && col > 0) continue;  // a gap: the forklift took it
                const int h = pick(i, row, col);
                addPalletLoad(p, cx + col * 0.68f, 0.5f * D - 4.2f - 1.35f * row, F, goods[h % 6], 0.9f + 0.1f * (h % 4));
                ++n;
            }
        }
        addSolid(p, {cx - 1.3f, F, 0.5f * D - 7.4f}, {cx + 1.3f, F + 1.5f, 0.5f * D - 3.65f});
    }
    addForklift(p, bayCenterX(w, 2), 0.5f * D - 5.5f, F, 1, true);  // heading for dock 2
    addForklift(p, 12.0f, 1.2f, F, -1, false);                      // in the aisle, facing the racks

    // A stack of empty pallets and a stretch-wrapping machine.
    add(p, {-17.0f, F, 2.0f}, {-15.8f, F + 1.44f, 3.0f}, palette::palletWood, true);
    for (int k = 1; k < 9; ++k)  // the gaps between the stacked pallets
        add(p, {-17.02f, F + 0.16f * k - 0.03f, 2.1f}, {-15.78f, F + 0.16f * k - 0.01f, 2.9f}, palette::trunk);
    add(p, {-14.0f, F, 1.6f}, {-12.0f, F + 0.12f, 3.6f}, palette::darkSteel);          // turntable
    add(p, {-11.9f, F, 2.4f}, {-11.6f, F + 2.6f, 2.8f}, palette::brandBlue);           // mast
    add(p, {-11.95f, F + 0.9f, 2.3f}, {-11.5f, F + 1.3f, 2.9f}, palette::darkSteel);   // film carriage
    addPalletLoad(p, -13.0f, 2.6f, F + 0.12f, palette::cardboard, 1.2f);
    addSolid(p, {-14.0f, F, 1.6f}, {-11.5f, F + 2.6f, 3.6f});

    // Shipping office: a glazed room on the floor of the hall.
    const Rgb wall = palette::officeWhite;
    const float T = 0.12f;
    add(p, {kShipX1 - T, F, kShipZ0}, {kShipX1, F + kShipTop, kShipDoorZ0}, wall, true);           // pier by the door
    add(p, {kShipX1 - T, F + kOfficeDoorHeight - 0.1f, kShipDoorZ0}, {kShipX1, F + kShipTop, kShipDoorZ1}, wall, true);
    add(p, {kShipX1 - T, F, kShipDoorZ1}, {kShipX1, F + kShipSill, kShipZ1}, wall);                  // east sill wall
    add(p, {kShipX1 - T, F + kShipHead, kShipDoorZ1}, {kShipX1, F + kShipTop, kShipZ1}, wall);
    for (const float z : {kShipZ0, kShipZ1 - T}) {                                                    // north and south
        add(p, {kShipX0, F, z}, {kShipX1 - T, F + kShipSill, z + T}, wall);
        add(p, {kShipX0, F + kShipHead, z}, {kShipX1 - T, F + kShipTop, z + T}, wall);
    }
    for (const float z : {kShipZ0, kShipZ1 - 0.1f, kShipDoorZ1})  // posts at the corners and by the door
        add(p, {kShipX1 - 0.15f, F, z - 0.03f}, {kShipX1 + 0.02f, F + kShipTop - 0.01f, z + 0.13f}, palette::frame);
    add(p, {kShipX0, F + kShipTop, kShipZ0}, {kShipX1, F + kShipTop + 0.15f, kShipZ1}, palette::ceiling);  // roof
    addSolid(p, {kShipX1 - T, F, kShipDoorZ1}, {kShipX1, F + kShipTop, kShipZ1});                     // the glazing is solid too
    addSolid(p, {kShipX0, F, kShipZ0}, {kShipX1, F + kShipTop, kShipZ0 + T});
    addSolid(p, {kShipX0, F, kShipZ1 - T}, {kShipX1, F + kShipTop, kShipZ1});
    // Inside: desk with two screens, chair, filing cabinet, printer.
    add(p, {kShipX0 + 0.05f, F, kShipZ0 + 1.4f}, {kShipX0 + 0.85f, F + 0.72f, kShipZ0 + 4.4f}, palette::darkSteel, true);
    add(p, {kShipX0 + 0.0f, F + 0.72f, kShipZ0 + 1.3f}, {kShipX0 + 0.9f, F + 0.76f, kShipZ0 + 4.5f}, palette::woodTop);
    for (const float z : {kShipZ0 + 2.3f, kShipZ0 + 3.5f})
        add(p, {kShipX0 + 0.15f, F + 0.85f, z - 0.3f}, {kShipX0 + 0.2f, F + 1.2f, z + 0.3f}, palette::screen);
    addChair(p, kShipX0 + 1.4f, kShipZ0 + 2.9f, F, 1);
    add(p, {kShipX1 - 0.75f, F, kShipZ1 - 0.7f}, {kShipX1 - 0.15f, F + 1.3f, kShipZ1 - 0.15f}, palette::steel, true);
    add(p, {kShipX0 + 0.05f, F, kShipZ1 - 0.75f}, {kShipX0 + 0.65f, F + 0.95f, kShipZ1 - 0.15f}, palette::frame, true);

    // Fire extinguishers on red boards on the street wall, between the docks.
    const float zw = 0.5f * D - kWarehouseWallT;
    for (const float x : {-17.0f, 0.0f, 17.0f}) {
        add(p, {x - 0.3f, F + 0.9f, zw - 0.03f}, {x + 0.3f, F + 2.0f, zw}, palette::warningRed);
        add(p, {x - 0.1f, F + 1.0f, zw - 0.2f}, {x + 0.1f, F + 1.5f, zw - 0.03f}, palette::warningRed);
    }
    const float px = warehousePersonnelDoorX(w);  // exit sign over the personnel door, inside
    add(p, {px - 0.3f, F + 2.45f, 0.5f * D - kWarehouseWallT - 0.06f}, {px + 0.3f, F + 2.7f, 0.5f * D - kWarehouseWallT},
        palette::safetyGreen);
    // The open personnel-door leaf (drawn with the shell), as a collider.
    addSolid(p, {px + 0.45f, F, 0.5f * D - kWarehouseWallT - 1.0f}, {px + 0.55f, F + kPersonnelDoorHeight, 0.5f * D - kWarehouseWallT});
    return p;
}

void drawWarehouseInteriorDetails(const Warehouse& w) {
    const float F = w.platformHeight, W = w.width, D = w.depth, T = kWarehouseWallT;
    const float y = F + 0.01f;  // layers 5 to 20 mm apart, so the depth buffer can tell them apart
    beginBatch();
    paint(palette::floorConcrete);  // polished concrete floor
    flatRect(-0.5f * W + T, -0.5f * D + T, 0.5f * W - T, 0.5f * D - T, y);

    // Painted floor: yellow lanes in front of each dock, aisle edges, and a
    // green pedestrian walkway from the personnel door.
    paint(palette::markingYellow);
    for (int i = 0; i < static_cast<int>(w.bays.size()); ++i) {
        const float cx = bayCenterX(w, i);
        for (const float x : {cx - 1.8f, cx + 1.8f}) flatRect(x - 0.06f, 0.5f * D - 8.0f, x + 0.06f, 0.5f * D - T, y + 0.015f);
    }
    for (int r = 0; r < 3; ++r) {
        const float z = kRackRows[r].zCentre + 0.5f * kRackRows[r].depth + 0.25f;
        flatRect(kRackX0, z, kRackX1, z + 0.1f, y + 0.015f);
    }
    paint(palette::safetyGreen);
    const float px = warehousePersonnelDoorX(w);
    flatRect(px - 0.8f, -0.5f * D + T, px + 0.8f, 0.5f * D - T, y + 0.01f);
    paint(palette::white);
    for (int k = 0; k < 10; ++k) {  // walking-figure dashes along the walkway
        const float z = -0.5f * D + 1.5f + 2.6f * k;
        flatRect(px - 0.08f, z, px + 0.08f, z + 1.2f, y + 0.02f);
    }
    endBatch();

    // High-bay lamps under the roof: housing and a glowing lens.
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            const float x = -19.5f + 13.0f * i, z = -9.0f + 8.5f * j;
            paint(palette::darkSteel);
            boxBetween({x - 0.02f, w.wallHeight - 1.6f, z - 0.02f}, {x + 0.02f, w.wallHeight, z + 0.02f});
            boxBetween({x - 0.5f, w.wallHeight - 1.75f, z - 0.5f}, {x + 0.5f, w.wallHeight - 1.6f, z + 0.5f});
            glowOn(palette::lightPanel, 0.8f);
            paint(palette::lightPanel);
            flatRect(x - 0.45f, z - 0.45f, x + 0.45f, z + 0.45f, w.wallHeight - 1.77f, true);
            glowOff();
        }
    }
    // Glowing screens in the shipping office.
    glowOn(palette::screenGlow, 0.7f);
    paint(palette::screenGlow);
    for (const float z : {kShipZ0 + 2.3f, kShipZ0 + 3.5f}) paneZY(z - 0.27f, F + 0.88f, z + 0.27f, F + 1.17f, kShipX0 + 0.215f);
    glowOff();
}

// =================================================================== office

// Potted plants in the office (x, floor y, z).
static std::vector<glm::vec3> officePlants(const Office& o) {
    const float fh = o.floorHeight, xi0 = -0.5f * o.width + kOfficeWallT;
    return {{4.0f, 0.0f, 7.2f}, {11.8f, 0.0f, 7.2f}, {-7.5f, 0.0f, 7.2f},
            {11.8f, fh, 7.2f},  {xi0 + 0.5f, fh, 6.8f}, {11.8f, 2.0f * fh, 7.2f}};
}

Parts officeInterior(const Office& o) {
    Parts p;
    for (const glm::vec3& pl : officePlants(o)) addSolid(p, {pl.x - 0.3f, pl.y, pl.z - 0.3f}, {pl.x + 0.3f, pl.y + 1.4f, pl.z + 0.3f});
    const float W = o.width, D = o.depth, fh = o.floorHeight, T = kOfficeWallT;
    const float xi0 = -0.5f * W + T, xi1 = 0.5f * W - T, zi0 = -0.5f * D + T, zi1 = 0.5f * D - T;
    const StairCore s = officeStairCore(o);

    // ---- the U-shaped stair, one per storey (the top storey has none).
    for (int storey = 0; storey + 1 < o.floors; ++storey) {
        const float base = fh * storey;
        auto bottom = [&](float top) { return storey == 0 ? 0.0f : top - 0.4f; };  // ground flights are solid
        for (int k = 1; k <= kTreadsPerFlight; ++k) {
            const float topA = base + k * kRiser;  // flight 1 climbs towards -x
            add(p, {s.x1 - k * kTread, bottom(topA), s.zA0}, {s.x1 - (k - 1) * kTread, topA, s.zA1}, palette::stairStone, true);
            const float topB = base + (kTreadsPerFlight + 1 + k) * kRiser;  // flight 2 climbs back towards +x
            add(p, {s.landingX + (k - 1) * kTread, bottom(topB), s.zB0}, {s.landingX + k * kTread, topB, s.zB1},
                palette::stairStone, true);
        }
        const float landing = base + (kTreadsPerFlight + 1) * kRiser;
        add(p, {s.x0, bottom(landing), s.zA0}, {s.landingX, landing, s.zB1}, palette::stairStone, true);
        // Balustrade along the open side of the stairwell on the storey above.
        const float up = base + fh;
        add(p, {s.x0, up, s.zB1}, {s.x1, up + 1.05f, s.zB1 + 0.08f}, palette::officeWhite, true);
        add(p, {s.x0, up + 1.05f, s.zB1 - 0.02f}, {s.x1, up + 1.1f, s.zB1 + 0.1f}, palette::railSteel);
    }
    // Spine wall between the flights, up to rail height on the top storey.
    const float top = fh * (o.floors - 1) + 1.1f;
    add(p, {s.landingX, 0.0f, s.zA1}, {s.x1, top, s.zB0}, palette::officeWhite, true);
    // On the top storey the up-flight below is a drop: close it with a rail.
    add(p, {s.x1, top - 1.1f, s.zA0}, {s.x1 + 0.08f, top - 0.05f, s.zA1}, palette::officeWhite, true);
    add(p, {s.x1 - 0.02f, top - 0.05f, s.zA0}, {s.x1 + 0.1f, top, s.zA1}, palette::railSteel);

    // ---- ground floor: reception, waiting area, canteen.
    {
        const float y = 0.0f, dx = o.doorX;
        add(p, {dx - 1.9f, y, 2.0f}, {dx + 1.9f, y + 1.05f, 2.7f}, palette::officeWhite, true);       // reception counter
        add(p, {dx - 2.0f, y + 1.05f, 1.95f}, {dx + 2.0f, y + 1.1f, 2.8f}, palette::woodTop);
        add(p, {dx - 1.9f, y, 0.6f}, {dx - 1.2f, y + 0.75f, 2.0f}, palette::officeWhite, true);      // its return
        add(p, {dx - 2.7f, y, -0.4f}, {dx + 2.7f, y + 3.3f, -0.1f}, palette::brandBlue, true);       // feature wall
        add(p, {dx - 0.9f, y + 1.8f, -0.1f}, {dx + 0.9f, y + 2.6f, -0.06f}, palette::brandOrange);   // logo
        add(p, {dx - 1.5f, y + 1.3f, -0.1f}, {dx + 1.5f, y + 1.5f, -0.07f}, palette::white);         // name strip
        addChair(p, dx, 1.2f, y, 1);
        add(p, {dx + 0.6f, y + 1.1f, 2.15f}, {dx + 1.1f, y + 1.45f, 2.2f}, palette::screen);         // visitor screen
        // Waiting area: a sofa against the east wall and a low table.
        add(p, {xi1 - 0.9f, y, 1.0f}, {xi1, y + 0.45f, 4.0f}, palette::sofaFabric);
        add(p, {xi1 - 0.3f, y + 0.45f, 1.0f}, {xi1, y + 0.9f, 4.0f}, palette::sofaFabric);
        for (const float z : {0.85f, 4.0f}) add(p, {xi1 - 0.9f, y, z}, {xi1, y + 0.65f, z + 0.15f}, palette::sofaFabric);
        addSolid(p, {xi1 - 0.9f, y, 0.85f}, {xi1, y + 0.9f, 4.15f});
        add(p, {9.4f, y, 1.8f}, {10.2f, y + 0.38f, 3.2f}, palette::darkSteel, true);
        add(p, {9.3f, y + 0.38f, 1.7f}, {10.3f, y + 0.42f, 3.3f}, palette::woodTop);
        // Canteen: four tables with two chairs each, a kitchenette and machines.
        for (const float tx : {-5.5f, -2.0f}) {
            for (const float tz : {2.0f, 5.2f}) {
                add(p, {tx - 0.05f, y, tz - 0.05f}, {tx + 0.05f, y + 0.72f, tz + 0.05f}, palette::darkSteel);
                add(p, {tx - 0.7f, y + 0.72f, tz - 0.4f}, {tx + 0.7f, y + 0.76f, tz + 0.4f}, palette::woodTop);
                addChair(p, tx, tz - 0.7f, y, 1);
                addChair(p, tx, tz + 0.7f, y, -1);
                addSolid(p, {tx - 0.72f, y, tz - 1.0f}, {tx + 0.72f, y + 0.9f, tz + 1.0f});
            }
        }
        add(p, {-6.5f, y, zi0}, {-1.5f, y + 0.9f, zi0 + 0.65f}, palette::officeWhite, true);         // kitchen counter
        add(p, {-6.55f, y + 0.9f, zi0}, {-1.45f, y + 0.94f, zi0 + 0.68f}, palette::darkSteel);
        add(p, {-6.5f, y + 1.5f, zi0}, {-1.5f, y + 2.2f, zi0 + 0.35f}, palette::officeWhite);       // wall cupboards
        add(p, {-1.4f, y, zi0}, {-0.6f, y + 1.9f, zi0 + 0.75f}, palette::steel, true);               // fridge
        add(p, {0.0f, y, zi0}, {0.9f, y + 1.9f, zi0 + 0.8f}, palette::warningRed, true);             // vending machine
        add(p, {0.1f, y + 0.9f, zi0 + 0.8f}, {0.8f, y + 1.7f, zi0 + 0.82f}, palette::screen);
    }

    // ---- first floor: open-plan office.
    {
        const float y = fh;
        for (const float bx : {-2.0f, 4.5f}) {
            for (const float bz : {3.0f, -2.5f}) {
                add(p, {bx - 1.45f, y, bz - 0.03f}, {bx + 1.45f, y + 0.72f, bz + 0.03f}, palette::darkSteel);  // modesty panel
                add(p, {bx - 1.5f, y + 0.72f, bz - 0.8f}, {bx + 1.5f, y + 0.76f, bz + 0.8f}, palette::deskTop);
                add(p, {bx - 1.5f, y + 0.76f, bz - 0.02f}, {bx + 1.5f, y + 1.2f, bz + 0.02f}, palette::sofaFabric);  // screen divider
                for (const float sx : {-0.75f, 0.75f}) {
                    for (const int side : {-1, 1}) {
                        const float mz = bz + side * 0.3f;
                        add(p, {bx + sx - 0.28f, y + 0.85f, mz - 0.02f}, {bx + sx + 0.28f, y + 1.2f, mz + 0.02f}, palette::screen);
                        add(p, {bx + sx - 0.03f, y + 0.76f, mz - 0.02f}, {bx + sx + 0.03f, y + 0.85f, mz + 0.02f}, palette::darkSteel);
                        addChair(p, bx + sx, bz + side * 1.15f, y, -side);
                    }
                }
                addSolid(p, {bx - 1.55f, y, bz - 1.45f}, {bx + 1.55f, y + 1.2f, bz + 1.45f});
            }
        }
        add(p, {xi1 - 0.6f, y, -6.0f}, {xi1, y + 1.3f, -2.0f}, palette::steel, true);    // filing cabinets
        add(p, {xi1 - 0.7f, y, 0.5f}, {xi1, y + 1.0f, 1.4f}, palette::frame, true);      // printer
        add(p, {-6.0f, y + 1.0f, zi0}, {-2.0f, y + 2.2f, zi0 + 0.04f}, palette::white);  // whiteboard
        // Break-out corner beside the stairs.
        add(p, {xi0, y, 1.0f}, {xi0 + 0.9f, y + 0.45f, 4.0f}, palette::brandOrange);
        add(p, {xi0, y + 0.45f, 1.0f}, {xi0 + 0.3f, y + 0.9f, 4.0f}, palette::brandOrange);
        addSolid(p, {xi0, y, 1.0f}, {xi0 + 0.9f, y + 0.9f, 4.0f});
        add(p, {xi0 + 1.4f, y, 2.0f}, {xi0 + 2.2f, y + 0.42f, 3.0f}, palette::woodTop, true);
    }

    // ---- second floor: control room, manager's desk and a glazed meeting room.
    {
        const float y = 2.0f * fh;
        const float gx = 4.0f;  // the glass partition of the meeting room
        for (float z = zi0; z < zi1 - 0.01f; z += 1.55f)
            add(p, {gx - 0.05f, y, z}, {gx + 0.05f, y + fh - kSlabT, z + 0.08f}, palette::frame);
        add(p, {gx - 0.05f, y, zi1 - 0.08f}, {gx + 0.05f, y + fh - kSlabT, zi1}, palette::frame);
        add(p, {gx - 0.05f, y + 2.3f, zi0}, {gx + 0.05f, y + 2.4f, zi1}, palette::frame);
        addSolid(p, {gx - 0.05f, y, zi0}, {gx + 0.05f, y + fh - kSlabT, -0.5f});
        addSolid(p, {gx - 0.05f, y, 0.5f}, {gx + 0.05f, y + fh - kSlabT, zi1});
        add(p, {6.0f, y + 0.74f, -1.0f}, {10.5f, y + 0.78f, 1.0f}, palette::woodTop);  // meeting table
        for (const float x : {6.8f, 9.7f}) add(p, {x - 0.1f, y, -0.5f}, {x + 0.1f, y + 0.74f, 0.5f}, palette::darkSteel);
        for (const float x : {6.6f, 7.9f, 9.2f, 10.3f}) {
            addChair(p, x, -1.4f, y, 1);
            addChair(p, x, 1.4f, y, -1);
        }
        addSolid(p, {5.9f, y, -1.7f}, {10.6f, y + 1.0f, 1.7f});
        add(p, {xi1 - 0.06f, y + 1.0f, -1.5f}, {xi1, y + 2.6f, 1.5f}, palette::screen);  // video wall
        // Control room: a wall of screens over a long operator desk.
        for (int k = 0; k < 3; ++k) {
            const float x = -5.0f + 2.5f * k;
            add(p, {x - 1.1f, y + 1.2f, zi0}, {x + 1.1f, y + 2.4f, zi0 + 0.06f}, palette::screen);
        }
        add(p, {-6.5f, y, -5.6f}, {1.5f, y + 0.72f, -4.8f}, palette::officeWhite, true);
        add(p, {-6.55f, y + 0.72f, -5.65f}, {1.55f, y + 0.76f, -4.75f}, palette::deskTop);
        for (int k = 0; k < 4; ++k) {
            const float x = -5.5f + 2.0f * k;
            add(p, {x - 0.3f, y + 0.85f, -5.4f}, {x + 0.3f, y + 1.2f, -5.36f}, palette::screen);
            addChair(p, x, -4.25f, y, -1);
        }
        addSolid(p, {-6.5f, y, -4.75f}, {1.5f, y + 1.05f, -3.95f});
        // Manager's desk by the street windows and a bookshelf beside the stairs.
        add(p, {-3.0f, y, 4.0f}, {0.0f, y + 0.74f, 4.9f}, palette::woodTop, true);
        add(p, {-3.05f, y + 0.74f, 3.95f}, {0.05f, y + 0.78f, 4.95f}, palette::woodTop);
        add(p, {-1.8f, y + 0.85f, 4.6f}, {-1.2f, y + 1.2f, 4.64f}, palette::screen);
        addChair(p, -1.5f, 5.5f, y, -1);
        add(p, {xi0, y, 0.0f}, {xi0 + 0.4f, y + 2.0f, 4.0f}, palette::woodTop, true);
        for (int k = 1; k < 5; ++k)
            add(p, {xi0 + 0.4f, y + 0.4f * k, 0.0f}, {xi0 + 0.42f, y + 0.4f * k + 0.03f, 4.0f}, palette::trunk);
    }

    // ---- the open front doors and the canopy posts, as colliders.
    const float c80 = std::cos(o.doorOpenDegrees * 0.0174533f), s80 = std::sin(o.doorOpenDegrees * 0.0174533f);
    for (int side = -1; side <= 1; side += 2) {
        const float hx = o.doorX + side * kOfficeDoorLeaf;
        const float tip = hx - side * kOfficeDoorLeaf * c80;
        addSolid(p, {std::min(hx, tip) - 0.05f, 0.0f, 0.5f * D + 0.03f},
                 {std::max(hx, tip) + 0.05f, kOfficeDoorHeight, 0.5f * D + 0.1f + kOfficeDoorLeaf * s80});
    }
    for (int sx = -1; sx <= 1; sx += 2)
        addSolid(p, {o.doorX + sx * 2.3f - 0.1f, 0.0f, 0.5f * D + 2.5f}, {o.doorX + sx * 2.3f + 0.1f, 2.9f, 0.5f * D + 2.7f});
    return p;
}

void drawOfficeInteriorDetails(const Office& o) {
    const float W = o.width, D = o.depth, fh = o.floorHeight, T = kOfficeWallT;
    const float xi0 = -0.5f * W + T, xi1 = 0.5f * W - T, zi0 = -0.5f * D + T, zi1 = 0.5f * D - T;
    const StairCore s = officeStairCore(o);

    beginBatch();
    paint(palette::terrazzo);  // floor finishes
    flatRect(xi0, zi0, xi1, zi1, 0.03f);
    for (int storey = 1; storey < o.floors; ++storey) {
        const float y = fh * storey + 0.015f;
        paint(storey == 1 ? palette::carpet : palette::parquet);
        flatRect(s.x1, zi0, xi1, zi1, y);
        flatRect(s.x0, s.zB1, s.x1, zi1, y);
    }
    endBatch();
    // Ceiling light panels on every storey.
    glowOn(palette::lightPanel, 0.6f);
    paint(palette::lightPanel);
    for (int storey = 0; storey < o.floors; ++storey) {
        const float y = fh * (storey + 1) - kSlabT - 0.02f;
        for (const float x : {-5.5f, 0.5f, 6.5f})
            for (const float z : {-3.5f, 3.0f}) flatRect(x - 0.6f, z - 0.6f, x + 0.6f, z + 0.6f, y, true);
    }
    glowOff();
    // Glowing screens: reception, the control room and the meeting room.
    glowOn(palette::screenGlow, 0.7f);
    paint(palette::screenGlow);
    const float y2 = 2.0f * fh;
    for (int k = 0; k < 3; ++k) {
        const float x = -5.0f + 2.5f * k;
        paneXY(x - 1.05f, y2 + 1.25f, x + 1.05f, y2 + 2.35f, zi0 + 0.075f);
    }
    glPushMatrix();  // the video wall faces -x: turn a +x pane round
    glTranslatef(xi1 - 0.075f, 0.0f, 0.0f);
    glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
    paneZY(-1.45f, y2 + 1.05f, 1.45f, y2 + 2.55f, 0.0f);
    glPopMatrix();
    glowOff();

    // Plants in clay pots.
    for (const glm::vec3& pl : officePlants(o)) {
        paint(palette::potClay);
        boxBetween({pl.x - 0.25f, pl.y, pl.z - 0.25f}, {pl.x + 0.25f, pl.y + 0.5f, pl.z + 0.25f});
        paint(palette::leaves);
        glPushMatrix();
        glTranslatef(pl.x, pl.y + 1.0f, pl.z);
        shapes::sphere(0.5f, 6, 4);
        glPopMatrix();
    }
}

// ================================================================ gatehouse

Parts gatehouseInterior() {
    Parts p;
    const float b = kBoothBase, x0 = kBoothX0 + 0.12f;
    add(p, {x0, b, -1.7f}, {x0 + 0.6f, b + 0.72f, 1.2f}, palette::frame, true);   // desk under the lane window
    add(p, {x0, b + 0.72f, -1.75f}, {x0 + 0.65f, b + 0.76f, 1.25f}, palette::woodTop);
    for (const float z : {-0.9f, 0.0f})                                            // two monitors facing the guard
        add(p, {x0 + 0.08f, b + 0.85f, z - 0.3f}, {x0 + 0.12f, b + 1.2f, z + 0.3f}, palette::screen);
    add(p, {x0 + 0.2f, b + 0.76f, 0.6f}, {x0 + 0.45f, b + 0.82f, 0.95f}, palette::darkSteel);  // barrier control box
    add(p, {x0 + 0.28f, b + 0.82f, 0.66f}, {x0 + 0.36f, b + 0.85f, 0.74f}, palette::safetyGreen);
    add(p, {x0 + 0.28f, b + 0.82f, 0.8f}, {x0 + 0.36f, b + 0.85f, 0.88f}, palette::warningRed);
    add(p, {0.06f, b, -0.44f}, {0.14f, b + 0.45f, -0.36f}, palette::darkSteel);  // the guard's chair, facing the lane
    add(p, {-0.15f, b + 0.45f, -0.65f}, {0.35f, b + 0.52f, -0.15f}, palette::chairFabric);
    add(p, {0.29f, b + 0.52f, -0.64f}, {0.35f, b + 1.05f, -0.16f}, palette::chairFabric);
    addSolid(p, {-0.15f, b, -0.65f}, {0.35f, b + 1.05f, -0.15f});
    // CCTV monitors on the island-side wall, a small fridge and a key cabinet.
    add(p, {kBoothX1 - 0.17f, b + 1.3f, -1.75f}, {kBoothX1 - 0.12f, b + 2.2f, 0.25f}, palette::screen);
    add(p, {kBoothX1 - 0.65f, b, -1.88f}, {kBoothX1 - 0.12f, b + 0.85f, -1.35f}, palette::white, true);
    add(p, {kBoothX0 + 0.12f, b + 1.0f, 1.6f}, {kBoothX0 + 0.2f, b + 1.4f, 1.85f}, palette::steel);
    return p;
}

// ==================================================================== glass

void drawGlass(const Layout& l) {
    paintGlass(kGlassTint, kGlassAlpha);

    // Office windows and the two open entrance leaves.
    const Office& o = l.office;
    glPushMatrix();
    glTranslatef(o.position.x, o.position.y, o.position.z);
    const float pitch = o.width / 6.0f;
    for (int floor = 0; floor < o.floors; ++floor) {
        const float y = o.floorHeight * floor;
        for (int side = 0; side < 2; ++side) {
            glPushMatrix();
            glRotatef(180.0f * side, 0.0f, 1.0f, 0.0f);
            beginBatch();
            for (int j = 0; j < 6; ++j) {
                const float x = -0.5f * o.width + pitch * (static_cast<float>(j) + 0.5f);
                if (floor == 0 && side == 0 && std::fabs(x - o.doorX) < pitch * 0.6f) continue;
                paneXY(x - 1.2f, y + 1.0f, x + 1.2f, y + 2.7f, 0.5f * o.depth - 0.03f);
            }
            endBatch();
            glPopMatrix();
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        glPushMatrix();
        officeLeafMatrix(o, side);
        const float a = side < 0 ? o.doorX - kOfficeDoorLeaf : o.doorX;
        paneXY(a + 0.08f, 0.26f, a + kOfficeDoorLeaf - 0.08f, kOfficeDoorHeight - 0.08f, 0.5f * o.depth + 0.085f);
        glPopMatrix();
    }
    // The meeting-room partition on the top floor.
    const float y2 = 2.0f * o.floorHeight, zi0 = -0.5f * o.depth + kOfficeWallT, zi1 = -zi0;
    paneZY(zi0, y2, -0.5f, y2 + o.floorHeight - kSlabT, 4.0f);
    paneZY(0.5f, y2, zi1, y2 + o.floorHeight - kSlabT, 4.0f);
    paneZY(-0.5f, y2 + 2.4f, 0.5f, y2 + o.floorHeight - kSlabT, 4.0f);
    glPopMatrix();

    // The gatehouse window band.
    const glm::vec3 g = l.gatehouse.position;
    glPushMatrix();
    glTranslatef(g.x, g.y, g.z);
    paneZY(-1.8f, kBandBottom, 1.8f, kBandTop, kBoothX0 + 0.06f);
    for (const float z : {-1.94f, 1.94f}) paneXY(kBoothX0 + 0.3f, kBandBottom, kBoothX1 - 0.3f, kBandTop, z);
    glPopMatrix();

    // The shipping office inside the warehouse.
    const Warehouse& w = l.warehouse;
    const float F = w.platformHeight;
    glPushMatrix();
    glTranslatef(w.position.x, w.position.y, w.position.z);
    paneZY(kShipDoorZ1, F + kShipSill, kShipZ1, F + kShipHead, kShipX1 - 0.06f);
    for (const float z : {kShipZ0 + 0.06f, kShipZ1 - 0.06f}) paneXY(kShipX0, F + kShipSill, kShipX1 - 0.12f, F + kShipHead, z);
    glPopMatrix();
}

}  // namespace team23
