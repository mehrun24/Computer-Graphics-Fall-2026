// Low-level geometry of the logistics hub: the scaled unit box and the
// shapes we model vertex by vertex (they are not in citylab::shapes).
#pragma once

#include <vector>

#include <citylab/CityLab.h>

#include "Palette.h"

namespace team23 {

// A unit cube centred on the origin, stretched to sx x sy x sz with glScalef
// (a non-uniform scale when the three factors differ).
void scaledBox(float sx, float sy, float sz);

// Batching: between beginBatch() and endBatch() one glBegin(GL_QUADS) stays
// open, and boxBetween / flatRect / pane* / paint only add vertices to it, so
// a whole room of furniture is one primitive batch instead of hundreds. No
// matrix calls are allowed inside a batch (OpenGL forbids them in glBegin).
void beginBatch();
void endBatch();

// The same unit cube placed between two opposite corners (in the current frame):
// T(centre) * S(size). Handy for walls, slabs and furniture given by extents.
void boxBetween(const glm::vec3& lo, const glm::vec3& hi);

// The same box given by its centre and size (no matrix calls, so it can be batched).
void boxAt(const glm::vec3& centre, const glm::vec3& size);

// One horizontal rectangle at height y: 2 triangles instead of a 12-triangle box.
// Used for floor markings and ceiling lights (down = true faces -y).
void flatRect(float x0, float z0, float x1, float z1, float y, bool down = false);

// One vertical rectangle in the plane z = const from (x0, y0) to (x1, y1):
// a pane of glass, a screen, a sign. Its normal is +z.
void paneXY(float x0, float y0, float x1, float y1, float z);
// The same in the plane x = const, from (z0, y0) to (z1, y1); normal +x.
void paneZY(float z0, float y0, float z1, float y1, float x);

// A wall with rectangular holes (windows, doors). The wall runs along x from
// x0 to x1 and from y = 0 to height; openings are (x0, y0, x1, y1) rectangles.
// wallPieces() returns the solid rectangles left over, merged column by column,
// so the same list can be drawn as boxes and registered as colliders.
struct Span2 {
    float x0, y0, x1, y1;
};
std::vector<Span2> wallPieces(float x0, float x1, float height, const std::vector<Span2>& openings);
// Draws those pieces as boxes from z0 to z1 (the wall's thickness).
void drawWall(const std::vector<Span2>& pieces, float z0, float z1);

// Hand-made shape 1: a unit wedge (triangular prism, 5 faces).
// x from -0.5 to 0.5; the bottom is y = 0 for z in 0..1; the top slopes from
// y = 1 at z = 0 down to y = 0 at z = 1. Used for the forklift ramp and the
// dock-leveller lips.
void wedge();

// Hand-made shape 2: a sawtooth (north-light) factory roof, 5 faces per tooth.
// Unit size: x and z from -0.5 to 0.5, y from 0 to 1; the teeth repeat along z
// and their vertical glazed faces look towards +z.
void sawtoothRoof(int teeth, const Rgb& sheet, const Rgb& glazing);

// Hand-made shape 3: a closed surface of revolution. The 2D profile (r, y)
// goes from a point on the axis at the bottom to a point on the axis at the
// top; every profile point is turned about the y axis with the matrix Ry.
class RevolvedSurface {
public:
    void build(const std::vector<glm::vec2>& profile, int slices);
    void draw() const;
    int faceCount() const { return (rows_ - 1) * slices_; }

private:
    std::vector<glm::vec3> points_;   // rows_ x (slices_ + 1)
    std::vector<glm::vec3> normals_;  // the same layout
    int rows_ = 0;
    int slices_ = 0;
};

}  // namespace team23
