#include "MovingParts.h"

#include <cmath>

#include "Geometry.h"
#include "Palette.h"

namespace team23 {

using namespace citylab;

namespace {
constexpr float kDroneArm = 0.85f;            // from the body centre to a rotor axis
constexpr float kDroneForwardTilt = 8.0f;     // degrees, a multicopter leans into its flight
constexpr float kFlagpoleHeight = 7.0f;
constexpr float kFlagLength = 1.6f, kFlagHeight = 1.0f;

const Rgb kFlagColours[] = {palette::brandBlue, palette::brandOrange, palette::white, palette::brandBlue};
}  // namespace

void drawDrone(const DroneFlight& drone) {
    const glm::vec3 p = drone.position();
    glPushMatrix();  // level 1: the drone on its path, nose along the tangent
    glTranslatef(p.x, p.y, p.z);
    glRotatef(drone.yawDegrees(), 0.0f, 1.0f, 0.0f);
    glRotatef(drone.pitchDegrees() + kDroneForwardTilt, 1.0f, 0.0f, 0.0f);
    glRotatef(drone.bankDegrees(), 0.0f, 0.0f, 1.0f);

    paint(palette::white);  // body
    scaledBox(0.7f, 0.25f, 0.9f);
    paint(palette::brandOrange);  // nose light, so the heading shows
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.47f);
    scaledBox(0.3f, 0.12f, 0.06f);
    glPopMatrix();

    paint(palette::cardboard);  // the parcel it delivers
    glPushMatrix();
    glTranslatef(0.0f, -0.4f, 0.0f);
    scaledBox(0.45f, 0.35f, 0.45f);
    glPopMatrix();

    for (int arm = 0; arm < 4; ++arm) {
        glPushMatrix();  // level 2: one arm, turned to 45, 135, 225, 315 degrees
        glRotatef(45.0f + 90.0f * static_cast<float>(arm), 0.0f, 1.0f, 0.0f);
        paint(palette::darkSteel);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.5f * kDroneArm);
        scaledBox(0.08f, 0.08f, kDroneArm);
        glPopMatrix();

        glPushMatrix();  // level 3: the rotor at the tip, spinning about its own axis
        glTranslatef(0.0f, 0.12f, kDroneArm);
        glRotatef((arm % 2 == 0 ? 1.0f : -1.0f) * drone.rotorDegrees(), 0.0f, 1.0f, 0.0f);
        paint(palette::rubber);
        scaledBox(0.75f, 0.02f, 0.07f);
        scaledBox(0.07f, 0.02f, 0.75f);
        glPopMatrix();
        glPopMatrix();
    }
    glPopMatrix();
}

void drawDronePath(const BezierPath& path, const glm::vec3& checkPoint) {
    glDisable(GL_LIGHTING);  // the city restores the state after draw()
    glLineWidth(3.0f);
    glColor3f(0.95f, 0.25f, 0.65f);  // the curve
    path.drawCurve(32);
    glLineWidth(1.5f);
    glColor3f(0.2f, 0.85f, 0.95f);  // the control polygon
    path.drawControlPolygon();
    glEnable(GL_LIGHTING);

    for (int i = 0; i < path.segmentCount(); ++i) {  // control points: joints large, handles small
        const CubicBezier& b = path.segment(i);
        for (int k = 0; k < 3; ++k) {
            glColor3f(k == 0 ? 0.95f : 0.2f, k == 0 ? 0.25f : 0.85f, k == 0 ? 0.65f : 0.95f);
            glPushMatrix();
            glTranslatef(b.p[k].x, b.p[k].y, b.p[k].z);
            shapes::sphere(k == 0 ? 0.35f : 0.22f, 8, 6);
            glPopMatrix();
        }
    }
    glColor3f(1.0f, 0.9f, 0.1f);  // B(0.5) of segment 0, computed by hand in the report
    glPushMatrix();
    glTranslatef(checkPoint.x, checkPoint.y, checkPoint.z);
    shapes::sphere(0.3f, 10, 8);
    glPopMatrix();
}

void drawSprinklers(const SprinklerSystem& sprinklers) {
    const auto& heads = sprinklers.heads();
    for (int h = 0; h < static_cast<int>(heads.size()); ++h) {
        const glm::vec3& n = heads[h].nozzle;
        glPushMatrix();
        glTranslatef(n.x, 0.0f, n.z);
        paint(palette::darkSteel);  // riser
        shapes::cylinder(0.05f, n.y, 6);
        glTranslatef(0.0f, n.y, 0.0f);
        glRotatef(sprinklers.headYawDegrees(h), 0.0f, 1.0f, 0.0f);  // the head turns with the sweep
        paint(palette::markingYellow);
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.12f);
        scaledBox(0.08f, 0.08f, 0.3f);  // nozzle arm pointing along the sweep
        glPopMatrix();
        glPopMatrix();
    }

    // Drops: grow from 10 to 22 cm and fade from blue to white and clearer with age.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    for (const Particle& p : sprinklers.particles()) {
        if (!p.alive) continue;
        const float age = p.age / p.life;
        const float size = 0.10f + 0.12f * age;
        glColor4f(0.35f + 0.6f * age, 0.65f + 0.33f * age, 1.0f, 0.95f - 0.65f * age);
        glPushMatrix();
        glTranslatef(p.position.x, p.position.y, p.position.z);
        scaledBox(size, size, size);
        glPopMatrix();
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void drawFlagpoles(const Layout& l) {
    paint(palette::steel);
    for (const Flagpole& f : l.flagpoles) {
        glPushMatrix();
        glTranslatef(f.x, 0.12f, f.z);
        shapes::cylinder(0.05f, kFlagpoleHeight, 8);
        glPopMatrix();
    }
}

void drawFlags(const Layout& l, const FlagWave& wave) {
    for (int i = 0; i < static_cast<int>(l.flagpoles.size()); ++i) {
        const Flagpole& f = l.flagpoles[i];
        // The flag turns about the pole: p is on the pole axis, so T(p) R T(-p)
        // reduces to T(p) R with the flag modelled from the pole outwards.
        glPushMatrix();
        glTranslatef(f.x, 0.12f + kFlagpoleHeight - 0.6f * kFlagHeight, f.z);  // T(p)
        glRotatef(wave.angleDegrees(i), 0.0f, 1.0f, 0.0f);                     // R = Ry(angle(t))
        glTranslatef(0.5f * kFlagLength + 0.05f, 0.0f, 0.0f);
        paint(kFlagColours[i % 4]);
        scaledBox(kFlagLength, kFlagHeight, 0.03f);
        glPopMatrix();
    }
}

}  // namespace team23
