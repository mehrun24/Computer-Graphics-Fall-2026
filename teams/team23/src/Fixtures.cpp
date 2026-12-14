#include "Fixtures.h"

#include "Geometry.h"

namespace team23 {

using namespace citylab;

namespace {

// A wheel with its axle along x, centred at (x, radius, z), turned by spinDegrees about the axle.
void wheel(float x, float z, float radius, float width, float spinDegrees = 0.0f) {
    glPushMatrix();
    glTranslatef(x, radius, z);
    glRotatef(spinDegrees, 1.0f, 0.0f, 0.0f);  // rolling about the axle
    paint(palette::steel);                    // a hub mark, so the turning shows
    boxAt({0.0f, 0.45f * radius, 0.0f}, {width + 0.04f, 0.18f * radius, 0.18f * radius});
    paint(palette::rubber);
    glRotatef(90.0f, 0.0f, 0.0f, 1.0f);  // the cylinder's y axis becomes the axle (-x)
    glTranslatef(0.0f, -width * 0.5f, 0.0f);
    shapes::cylinder(radius, width, 8, false);
    // Only the outer face gets a cap; the inner one faces the chassis.
    if (x < 0.0f) {
        glTranslatef(0.0f, width, 0.0f);  // local +y is the -x (outer) side
        shapes::disk(radius, 8);
    } else {
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        shapes::disk(radius, 8);
    }
    glPopMatrix();
}

}  // namespace

void drawContainer(float length, const Rgb& colour) {
    const float w = kContainerWidth, h = kContainerHeight;
    const float postSize = 0.16f;

    // The same boxes as in phase 1, given by their corners and sent as one
    // batch of quads (one glBegin) instead of nine.
    const float hw = 0.5f * w, hl = 0.5f * length;
    beginBatch();
    paint(colour);  // corrugated steel body
    boxBetween({-hw + 0.04f, 0.04f, -hl + 0.04f}, {hw - 0.04f, h - 0.04f, hl - 0.04f});

    paint(palette::darkSteel);  // the four corner posts
    for (int sx = -1; sx <= 1; sx += 2) {
        for (int sz = -1; sz <= 1; sz += 2) {
            const float x = sx * (hw - 0.5f * postSize), z = sz * (hl - 0.5f * postSize);
            boxBetween({x - 0.5f * postSize, 0.0f, z - 0.5f * postSize}, {x + 0.5f * postSize, h, z + 0.5f * postSize});
        }
    }
    for (int sx = -1; sx <= 1; sx += 2) {  // the two top rails
        const float x = sx * (hw - 0.5f * postSize);
        boxBetween({x - 0.5f * postSize, h - 0.14f, -hl}, {x + 0.5f * postSize, h, hl});
    }
    paint(palette::steel);  // door locking bars
    for (int sx = -1; sx <= 1; sx += 2)
        boxBetween({sx * 0.45f - 0.03f, 0.15f, hl - 0.02f}, {sx * 0.45f + 0.03f, h - 0.15f, hl + 0.04f});
    endBatch();
}

void drawTruck(const Rgb& cab, float wheelDegrees) {
    constexpr float trailerLength = 13.6f, trailerHeight = 2.7f;

    beginBatch();  // the six body boxes go out as one batch
    paint(palette::white);  // trailer box
    boxAt({0.0f, kTrailerFloor + trailerHeight * 0.5f, trailerLength * 0.5f}, {kTruckWidth, trailerHeight, trailerLength});

    paint(palette::brandBlue);  // company stripe along both sides
    boxAt({0.0f, kTrailerFloor + 1.0f, trailerLength * 0.5f}, {kTruckWidth + 0.02f, 0.45f, trailerLength - 0.6f});

    paint(palette::darkSteel);  // chassis under trailer and tractor
    boxAt({0.0f, 0.95f, 8.2f}, {1.1f, 0.3f, 15.6f});

    paint(cab);  // tractor cab
    boxAt({0.0f, 2.35f, 15.2f}, {kTruckWidth - 0.05f, 2.6f, 2.6f});

    paint(palette::darkGlass);  // windscreen
    boxAt({0.0f, 2.95f, 16.51f}, {2.2f, 1.0f, 0.04f});

    paint(palette::darkSteel);  // front bumper
    boxAt({0.0f, 0.85f, 16.5f}, {2.45f, 0.4f, 0.2f});
    endBatch();

    paint(palette::rubber);  // wheels: three trailer axles, drive axle, steer axle
    const float axles[] = {1.6f, 2.9f, 4.2f, 12.6f, 15.4f};
    for (float z : axles) {
        wheel(-1.0f, z, 0.5f, 0.35f, wheelDegrees);
        wheel(1.0f, z, 0.5f, 0.35f, wheelDegrees);
    }
}

void drawCar(const Rgb& body) {
    beginBatch();
    paint(body);
    boxAt({0.0f, 0.6f, 0.0f}, {1.8f, 0.6f, 4.4f});

    paint(palette::darkGlass);  // glasshouse
    boxAt({0.0f, 1.15f, -0.25f}, {1.62f, 0.5f, 2.2f});

    paint(body);  // roof
    boxAt({0.0f, 1.42f, -0.25f}, {1.6f, 0.06f, 2.0f});
    endBatch();

    paint(palette::rubber);
    for (int sz = -1; sz <= 1; sz += 2) {
        wheel(-0.82f, sz * 1.35f, 0.33f, 0.22f);
        wheel(0.82f, sz * 1.35f, 0.33f, 0.22f);
    }
}

void drawFloodlight() {
    constexpr float mastHeight = 10.0f;

    paint(palette::plinth);  // concrete footing
    boxAt({0.0f, 0.25f, 0.0f}, {0.7f, 0.5f, 0.7f});

    paint(palette::steel);  // mast
    shapes::cylinder(0.14f, mastHeight, 8);

    glPushMatrix();  // cross arm
    glTranslatef(0.0f, mastHeight, 0.0f);
    scaledBox(2.6f, 0.15f, 0.15f);
    glPopMatrix();

    paint(palette::darkSteel);  // two lamp heads tilted down towards +z
    for (int sx = -1; sx <= 1; sx += 2) {
        glPushMatrix();
        glTranslatef(sx * 1.05f, mastHeight - 0.15f, 0.15f);
        glRotatef(30.0f, 1.0f, 0.0f, 0.0f);  // tilt about x
        scaledBox(0.7f, 0.16f, 0.45f);
        glPopMatrix();
    }
}

void drawTree() {
    paint(palette::trunk);
    shapes::cylinder(0.18f, 2.4f, 6);

    paint(palette::leaves);
    glPushMatrix();
    glTranslatef(0.0f, 3.4f, 0.0f);
    glScalef(1.0f, 1.15f, 1.0f);
    shapes::sphere(1.6f, 8, 6);
    glPopMatrix();

    paint(palette::leavesLight);
    glPushMatrix();
    glTranslatef(0.5f, 4.5f, 0.3f);
    shapes::sphere(1.0f, 6, 5);
    glPopMatrix();
}

void drawPallet() {
    beginBatch();
    paint(palette::palletWood);
    for (int i = -1; i <= 1; ++i) {  // three runners
        boxAt({i * 0.5f, 0.05f, 0.0f}, {0.12f, 0.1f, 1.0f});
    }
    boxAt({0.0f, 0.13f, 0.0f}, {1.2f, 0.05f, 1.0f});  // deck

    paint(palette::cardboard);  // boxes
    boxAt({0.0f, 0.65f, 0.0f}, {1.1f, 1.0f, 0.92f});

    paint(palette::wrapFilm);  // stretch-wrap band
    boxAt({0.0f, 0.75f, 0.0f}, {1.12f, 0.5f, 0.94f});
    endBatch();
}

void drawFenceSegment(float length) {
    constexpr float height = 2.2f;

    beginBatch();  // one batch of quads per panel
    paint(palette::darkSteel);  // post
    boxBetween({0.0f, 0.0f, -0.06f}, {0.12f, height, 0.06f});
    for (float y : {0.15f, height - 0.05f})  // bottom and top rails
        boxBetween({0.0f, y - 0.03f, -0.03f}, {length, y + 0.03f, 0.03f});
    paint(palette::steel);  // mesh panel: one flat pane (culling is off, so both sides show)
    paneXY(0.12f, 0.2f, length - 0.02f, height - 0.1f, 0.0f);
    endBatch();
}

}  // namespace team23
