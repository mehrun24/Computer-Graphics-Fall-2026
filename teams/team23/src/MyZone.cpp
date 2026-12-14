// team23 - Logistics Hub (مرکز لجستیک)
//
// A cross-dock logistics hub: trucks come in through the gate past the
// security gatehouse, back up to the loading docks of the warehouse, or drop
// containers in the container yard under the gantry crane. Staff and
// visitors use the office block and its car park on the left.
//
//     python3 tools/citylab.py run team23      build and walk straight to the plot
//     python3 tools/citylab.py check team23    the same checks the graders run
//
// Phase 2 brings it to life: the gantry crane carries a box between stacks,
// a truck reverses onto dock 5 while the door and the leveller follow it, a
// delivery drone flies a Bezier loop, sprinklers water the front lawn and the
// flags swing in the wind.
//
// Phase 2+ (interiors): the warehouse, the office block and the gatehouse are
// hollow and furnished, and everything is solid (Interiors.cpp, Colliders.cpp):
// walk up the ramp or the dock stair into the hall, or in through the office
// doors and up the stairs to the second floor.
//
// Keys at the plot:  B  open / close the barrier at the gate
//                    P  show / hide the drone's Bezier path and control polygon
//                    K  drone at constant speed (arc length) / equal steps in t
//                    L  display list on/off (compare draw() times with F3)
//                    V  show/hide the hand-computed vertex marker (phase 1 report)

#include <cmath>

#include <citylab/CityLab.h>

#include "Fixtures.h"
#include "Geometry.h"
#include "Interiors.h"
#include "Layout.h"
#include "Motions.h"
#include "MovingParts.h"
#include "Site.h"
#include "Structures.h"

namespace team23 {

using namespace citylab;

namespace {

// Profile of the water-tower tank, (radius, height) from the bottom tip on the
// axis to the top of the roof on the axis.
const std::vector<glm::vec2> kTankProfile = {
    {0.0f, 0.0f}, {1.5f, 0.4f}, {2.6f, 1.2f}, {3.0f, 2.0f}, {3.0f, 4.6f},
    {2.6f, 5.3f}, {1.6f, 5.9f}, {0.5f, 6.2f}, {0.0f, 6.25f},
};
constexpr int kTankSlices = 24;

// The tip vertex (0.5, 0, 1) of the dock-leveller lip of bay 2, multiplied by
// hand through the lip's matrix chain (see README.md, "Vertex by hand").
constexpr float kMarkerX = -15.250f, kMarkerY = 0.743f, kMarkerZ = -17.440f;

// B(0.5) of the drone path's first segment, by hand with de Casteljau
// (see README.md, phase 2, "Math in Code").
const glm::vec3 kBezierCheckPoint(-13.125f, 18.9375f, -40.5f);

constexpr float kSprinklerSweepDegrees = 40.0f;  // half of each sprinkler's arc
constexpr float kMaxStep = 0.1f;  // seconds: a long stall is taken as several short frames

// An interior is drawn only while the viewer is in or near its building:
// from further away the walls hide it (visibility culling). This keeps the
// vertex budget and draw() time of the whole plot as they were in phase 2.
constexpr float kWarehouseViewMargin = 12.0f;
constexpr float kOfficeViewMargin = 18.0f;
constexpr float kGatehouseViewMargin = 15.0f;

bool viewerNear(const glm::vec3& eye, const glm::vec3& centre, float halfX, float halfZ, float margin) {
    return std::fabs(eye.x - centre.x) < halfX + margin && std::fabs(eye.z - centre.z) < halfZ + margin;
}

void place(const Placement& p) {
    glTranslatef(p.x, p.y, p.z);
    glRotatef(p.yawDegrees, 0.0f, 1.0f, 0.0f);
    glScalef(p.scale, p.scale, p.scale);
}

}  // namespace

class LogisticsHubZone : public Zone {
public:
    void init(Context& ctx) override {
        context_ = &ctx;
        layout_ = makeLayout(ctx.plot());
        gateWidth_ = ctx.plot().gateWidth;
        tank_.build(kTankProfile, kTankSlices);

        // Phase 2 motions.
        const bool fromFile = crane_.loadKeyframes(ctx.assetPath("assets/crane_keyframes.txt"));
        ctx.log(fromFile ? "crane: " + std::to_string(crane_.keyCount()) + " keyframes from assets/crane_keyframes.txt"
                         : "crane: keyframe file not found, using the built-in keys");
        drone_.build(layout_.droneWaypoints);
        std::vector<SprinklerHead> heads;
        for (size_t i = 0; i < layout_.sprinklerNozzles.size(); ++i)
            heads.push_back({layout_.sprinklerNozzles[i], layout_.sprinklerYaws[i], kSprinklerSweepDegrees});
        sprinklers_.setHeads(heads);
        reset();

        // Everything in phase 1 is static: compile it once. The interiors and
        // the glass get lists of their own (drawn only when needed / last).
        warehouseParts_ = warehouseInterior(layout_.warehouse);
        officeParts_ = officeInterior(layout_.office);
        scenery_ = glGenLists(5);
        glNewList(scenery_, GL_COMPILE);
        drawScenery();
        glEndList();
        glNewList(scenery_ + 1, GL_COMPILE);
        drawWarehouseInside();
        glEndList();
        glNewList(scenery_ + 2, GL_COMPILE);
        drawOfficeInside();
        glEndList();
        glNewList(scenery_ + 3, GL_COMPILE);
        drawGlass(layout_);
        glEndList();
        glNewList(scenery_ + 4, GL_COMPILE);
        drawGatehouseInside();
        glEndList();

        const std::vector<SolidBox> solids = plotColliders(layout_, gateWidth_);
        for (const SolidBox& b : solids) ctx.addCollider(b.lo, b.hi);
        ctx.log(std::to_string(solids.size()) + " colliders: walls, floors, stairs, furniture, vehicles");
        ctx.log("logistics hub on plot " + ctx.plot().id + ", drone path " +
                std::to_string(static_cast<int>(drone_.path().length())) + " m in " +
                std::to_string(drone_.path().segmentCount()) + " cubic segments");
    }

    void update(const Frame& frame) override {
        float remaining = frame.dt;
        while (remaining > 0.0f) {  // split a long frame so the Euler steps stay small
            const float dt = remaining > kMaxStep ? kMaxStep : remaining;
            remaining -= dt;
            crane_.update(dt);
            docking_.update(dt);
            barrier_.update(dt);
            drone_.update(dt);
            sprinklers_.update(dt);
            flags_.update(dt);
        }
        elapsed_ += frame.dt;
        if (!dropsLogged_ && elapsed_ > 5.0f && context_) {  // evidence for the report
            context_->log("sprinklers: " + std::to_string(sprinklers_.aliveCount()) + " drops in the air");
            dropsLogged_ = true;
        }
    }

    void reset() override {
        crane_.reset();
        docking_.reset();
        barrier_.reset();
        drone_.reset();
        sprinklers_.reset();
        flags_.reset();
        elapsed_ = 0.0f;
    }

    void draw(const Context& ctx) const override {
        const glm::vec3 eye = ctx.frame().cameraPosition;
        const Warehouse& w = layout_.warehouse;
        const Office& o = layout_.office;
        const bool inWarehouse = viewerNear(eye, w.position + glm::vec3(0.0f, 0.0f, 0.5f * w.platformDepth), 0.5f * w.width,
                                      0.5f * (w.depth + w.platformDepth), kWarehouseViewMargin);
        const bool inOffice = viewerNear(eye, o.position, 0.5f * o.width, 0.5f * o.depth, kOfficeViewMargin);
        const bool inGatehouse = viewerNear(eye, layout_.gatehouse.position, 2.0f, 2.0f, kGatehouseViewMargin);

        // Pass 1: everything opaque.
        if (useDisplayList_) {
            glCallList(scenery_);
            if (inWarehouse) glCallList(scenery_ + 1);
            if (inOffice) glCallList(scenery_ + 2);
            if (inGatehouse) glCallList(scenery_ + 4);
        } else {
            drawScenery();
            if (inWarehouse) drawWarehouseInside();
            if (inOffice) drawOfficeInside();
            if (inGatehouse) drawGatehouseInside();
        }
        if (showMarker_) drawVertexMarker();
        drawMovingParts();

        // Pass 2: glass, blended over what is behind it. Depth writes are off
        // so panes do not hide each other; the city restores the state.
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        if (useDisplayList_) {
            glCallList(scenery_ + 3);
        } else {
            drawGlass(layout_);
        }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void onKey(int key) override {
        if (key == 'b') barrier_.toggle();
        if (key == 'p') showPath_ = !showPath_;
        if (key == 'k') {
            drone_.toggleConstantSpeed();
            if (context_) context_->log(drone_.constantSpeed() ? "drone: constant speed" : "drone: equal steps in t");
        }
        if (key == 'l') {
            useDisplayList_ = !useDisplayList_;
            if (context_) context_->log(useDisplayList_ ? "display list ON" : "display list OFF (immediate mode)");
        }
        if (key == 'v') {
            showMarker_ = !showMarker_;
            if (context_) context_->log(showMarker_ ? "vertex marker shown" : "vertex marker hidden");
        }
    }

private:
    void drawScenery() const {
        drawGround(layout_);
        drawFence(layout_, gateWidth_);

        drawWarehouse(layout_.warehouse, layout_.animatedBay);
        drawOffice(layout_.office);
        drawGatehouse(layout_.gatehouse);
        drawGantryCrane(layout_.crane);
        drawWaterTower(layout_.waterTower, tank_);
        drawFlagpoles(layout_);

        for (const ContainerSlot& c : layout_.containers) {
            glPushMatrix();
            glTranslatef(c.x, kContainerHeight * static_cast<float>(c.tier), c.z);
            glRotatef(c.yawDegrees, 0.0f, 1.0f, 0.0f);
            drawContainer(c.length, palette::containers[c.colour]);
            glPopMatrix();
        }
        for (const VehicleSlot& t : layout_.trucks) {
            glPushMatrix();
            glTranslatef(t.x, 0.0f, t.z);
            glRotatef(t.yawDegrees, 0.0f, 1.0f, 0.0f);
            drawTruck(palette::containers[t.colour]);
            glPopMatrix();
        }
        for (const VehicleSlot& c : layout_.cars) {
            glPushMatrix();
            glTranslatef(c.x, 0.02f, c.z);
            glRotatef(c.yawDegrees, 0.0f, 1.0f, 0.0f);
            drawCar(palette::cars[c.colour]);
            glPopMatrix();
        }
        for (const Placement& p : layout_.trees) {
            glPushMatrix();
            place(p);
            drawTree();
            glPopMatrix();
        }
        for (const Placement& p : layout_.floodlights) {
            glPushMatrix();
            place(p);
            drawFloodlight();
            glPopMatrix();
        }
        for (const Placement& p : layout_.pallets) {
            glPushMatrix();
            place(p);
            drawPallet();
            glPopMatrix();
        }
        for (const Placement& p : layout_.benches) {
            glPushMatrix();
            place(p);
            props::bench();
            glPopMatrix();
        }
        for (const Placement& p : layout_.flowerBeds) {
            glPushMatrix();
            place(p);
            props::flowerBed();
            glPopMatrix();
        }
    }

    void drawWarehouseInside() const {
        glPushMatrix();  // the hall's own frame, as in drawWarehouse
        glTranslatef(layout_.warehouse.position.x, layout_.warehouse.position.y, layout_.warehouse.position.z);
        drawParts(warehouseParts_);
        drawWarehouseInteriorDetails(layout_.warehouse);
        glPopMatrix();
    }

    void drawGatehouseInside() const {
        glPushMatrix();
        glTranslatef(layout_.gatehouse.position.x, layout_.gatehouse.position.y, layout_.gatehouse.position.z);
        drawParts(gatehouseInterior());
        glPopMatrix();
    }

    void drawOfficeInside() const {
        glPushMatrix();
        glTranslatef(layout_.office.position.x, layout_.office.position.y, layout_.office.position.z);
        drawParts(officeParts_);
        drawOfficeInteriorDetails(layout_.office);
        glPopMatrix();
    }

    // Everything that moves, every frame, from the state the motions keep.
    void drawMovingParts() const {
        drawCraneTrolley(layout_.crane, crane_.trolleyX(), crane_.spreaderY(), crane_.swayDegrees());

        const Warehouse& w = layout_.warehouse;
        const int bay = layout_.animatedBay;
        drawAnimatedDockBay(w, bay, docking_.doorOpen(), docking_.lipDegrees());
        glPushMatrix();  // the truck that docks there
        glTranslatef(w.position.x + bayCenterX(w, bay), 0.0f,
                     w.position.z + 0.5f * w.depth + w.platformDepth + 0.05f + docking_.truckOffset());
        drawTruck(palette::containers[3], docking_.wheelDegrees());
        glPopMatrix();

        drawBarrierBoom(layout_.gatehouse, barrier_.angleDegrees());
        drawDrone(drone_);
        drawSprinklers(sprinklers_);
        drawFlags(layout_, flags_);
        if (showPath_) drawDronePath(drone_.path(), kBezierCheckPoint);
    }

    void drawVertexMarker() const {
        glColor3f(1.0f, 0.1f, 0.6f);
        glPushMatrix();
        glTranslatef(kMarkerX, kMarkerY, kMarkerZ);
        shapes::sphere(0.06f, 10, 8);
        glPopMatrix();
    }

    const Context* context_ = nullptr;  // for log() in onKey; owned by the city
    Layout layout_;
    RevolvedSurface tank_;
    Parts warehouseParts_, officeParts_;
    float gateWidth_ = 10.0f;
    GLuint scenery_ = 0;
    bool useDisplayList_ = true;
    bool showMarker_ = true;
    bool showPath_ = false;
    float elapsed_ = 0.0f;
    bool dropsLogged_ = false;

    CraneMotion crane_;
    DockingMotion docking_;
    BarrierMotion barrier_;
    DroneFlight drone_;
    SprinklerSystem sprinklers_;
    FlagWave flags_;
};

}  // namespace team23

CITYLAB_REGISTER_ZONE(team23::LogisticsHubZone);
