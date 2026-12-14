#include "Geometry.h"

#include <algorithm>
#include <utility>
#include <cmath>

namespace team23 {

using namespace citylab;

namespace {

// One flat face, given counter-clockwise as seen from outside. Its normal
// is the cross product of two edges, so it always agrees with the winding.
void triangle(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c) {
    const glm::vec3 n = glm::normalize(glm::cross(b - a, c - a));
    glNormal3f(n.x, n.y, n.z);
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
    glVertex3f(c.x, c.y, c.z);
}

void quad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d) {
    triangle(a, b, c);
    triangle(a, c, d);
}

// A closed triangular prism along x (from -0.5 to 0.5). The triangle is given
// in the (z, y) plane; p = (z, y). Emits 2 triangles and 3 quads (5 faces)
// inside an open glBegin(GL_TRIANGLES). The vertex order of every face is
// chosen so that it is counter-clockwise from outside.
void triangularPrism(glm::vec2 p0, glm::vec2 p1, glm::vec2 p2) {
    // Make the profile counter-clockwise when seen from -x (the (z, y) plane
    // with z to the right and y up). Seen from +x the same order is clockwise.
    const float turn = (p1.x - p0.x) * (p2.y - p0.y) - (p1.y - p0.y) * (p2.x - p0.x);
    if (turn < 0.0f) std::swap(p1, p2);

    const glm::vec2 p[3] = {p0, p1, p2};
    auto at = [&](int i, float x) { return glm::vec3(x, p[i].y, p[i].x); };

    triangle(at(0, -0.5f), at(1, -0.5f), at(2, -0.5f));  // end cap facing -x
    triangle(at(0, 0.5f), at(2, 0.5f), at(1, 0.5f));     // end cap facing +x
    for (int i = 0; i < 3; ++i) {                        // the three sides
        const int j = (i + 1) % 3;
        quad(at(i, -0.5f), at(i, 0.5f), at(j, 0.5f), at(j, -0.5f));
    }
}

}  // namespace

void scaledBox(float sx, float sy, float sz) {
    glPushMatrix();
    glScalef(sx, sy, sz);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

namespace {
bool gBatchOpen = false;

// The 6 faces of an axis-aligned box as quads, counter-clockwise from outside.
void boxFaces(const glm::vec3& a, const glm::vec3& b) {
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(a.x, a.y, b.z); glVertex3f(b.x, a.y, b.z); glVertex3f(b.x, b.y, b.z); glVertex3f(a.x, b.y, b.z);
    glNormal3f(0.0f, 0.0f, -1.0f);
    glVertex3f(b.x, a.y, a.z); glVertex3f(a.x, a.y, a.z); glVertex3f(a.x, b.y, a.z); glVertex3f(b.x, b.y, a.z);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(b.x, a.y, b.z); glVertex3f(b.x, a.y, a.z); glVertex3f(b.x, b.y, a.z); glVertex3f(b.x, b.y, b.z);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glVertex3f(a.x, a.y, a.z); glVertex3f(a.x, a.y, b.z); glVertex3f(a.x, b.y, b.z); glVertex3f(a.x, b.y, a.z);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(a.x, b.y, b.z); glVertex3f(b.x, b.y, b.z); glVertex3f(b.x, b.y, a.z); glVertex3f(a.x, b.y, a.z);
    glNormal3f(0.0f, -1.0f, 0.0f);
    glVertex3f(a.x, a.y, a.z); glVertex3f(b.x, a.y, a.z); glVertex3f(b.x, a.y, b.z); glVertex3f(a.x, a.y, b.z);
}

// Opens glBegin(GL_QUADS) unless a batch is already open.
bool openQuads() {
    if (gBatchOpen) return false;
    glBegin(GL_QUADS);
    return true;
}
}  // namespace

void beginBatch() {
    if (gBatchOpen) return;
    glBegin(GL_QUADS);
    gBatchOpen = true;
}

void endBatch() {
    if (!gBatchOpen) return;
    glEnd();
    gBatchOpen = false;
}

void boxBetween(const glm::vec3& lo, const glm::vec3& hi) {
    const bool own = openQuads();
    boxFaces(glm::min(lo, hi), glm::max(lo, hi));
    if (own) glEnd();
}

void boxAt(const glm::vec3& centre, const glm::vec3& size) { boxBetween(centre - 0.5f * size, centre + 0.5f * size); }

void flatRect(float x0, float z0, float x1, float z1, float y, bool down) {
    const bool own = openQuads();
    glNormal3f(0.0f, down ? -1.0f : 1.0f, 0.0f);
    if (down) {  // counter-clockwise seen from below
        glVertex3f(x0, y, z1); glVertex3f(x0, y, z0); glVertex3f(x1, y, z0); glVertex3f(x1, y, z1);
    } else {
        glVertex3f(x0, y, z1); glVertex3f(x1, y, z1); glVertex3f(x1, y, z0); glVertex3f(x0, y, z0);
    }
    if (own) glEnd();
}

void paneXY(float x0, float y0, float x1, float y1, float z) {
    const bool own = openQuads();
    glNormal3f(0.0f, 0.0f, 1.0f);
    glVertex3f(x0, y0, z); glVertex3f(x1, y0, z); glVertex3f(x1, y1, z); glVertex3f(x0, y1, z);
    if (own) glEnd();
}

void paneZY(float z0, float y0, float z1, float y1, float x) {
    const bool own = openQuads();
    glNormal3f(1.0f, 0.0f, 0.0f);
    glVertex3f(x, y0, z1); glVertex3f(x, y0, z0); glVertex3f(x, y1, z0); glVertex3f(x, y1, z1);
    if (own) glEnd();
}

std::vector<Span2> wallPieces(float x0, float x1, float height, const std::vector<Span2>& openings) {
    // Cut the wall into horizontal bands at every top and bottom of an
    // opening; in each band keep the x-ranges no opening covers. A row of
    // windows then gives one strip under it, one over it and the piers.
    std::vector<float> cuts = {0.0f, height};
    for (const Span2& o : openings) {
        if (o.y0 > 0.0f && o.y0 < height) cuts.push_back(o.y0);
        if (o.y1 > 0.0f && o.y1 < height) cuts.push_back(o.y1);
    }
    std::sort(cuts.begin(), cuts.end());
    cuts.erase(std::unique(cuts.begin(), cuts.end()), cuts.end());

    std::vector<Span2> pieces;
    std::vector<std::pair<float, float>> previous;  // solid x-ranges of the band below
    size_t previousStart = 0;
    for (size_t i = 0; i + 1 < cuts.size(); ++i) {
        const float a = cuts[i], b = cuts[i + 1];
        std::vector<std::pair<float, float>> holes;  // openings that cover this whole band
        for (const Span2& o : openings)
            if (o.y0 <= a + 1e-4f && o.y1 >= b - 1e-4f) holes.push_back({std::max(x0, o.x0), std::min(x1, o.x1)});
        std::sort(holes.begin(), holes.end());
        std::vector<std::pair<float, float>> solid;
        float x = x0;
        for (const auto& h : holes) {
            if (h.first > x) solid.push_back({x, h.first});
            x = std::max(x, h.second);
        }
        if (x < x1) solid.push_back({x, x1});
        if (solid == previous && !solid.empty()) {  // same as the band below: make those pieces taller
            for (size_t k = 0; k < solid.size(); ++k) pieces[previousStart + k].y1 = b;
        } else {
            previousStart = pieces.size();
            for (const auto& r : solid) pieces.push_back({r.first, a, r.second, b});
        }
        previous = solid;
    }
    return pieces;
}

void drawWall(const std::vector<Span2>& pieces, float z0, float z1) {
    const bool own = openQuads();
    for (const Span2& p : pieces) boxFaces({p.x0, p.y0, z0}, {p.x1, p.y1, z1});
    if (own) glEnd();
}

void wedge() {
    glBegin(GL_TRIANGLES);
    // (z, y): the hinge corner at the top, the floor edge and the thin tip.
    triangularPrism({0.0f, 1.0f}, {0.0f, 0.0f}, {1.0f, 0.0f});
    glEnd();
}

void sawtoothRoof(int teeth, const Rgb& sheet, const Rgb& glazing) {
    const float pitch = 1.0f / static_cast<float>(teeth);
    glBegin(GL_TRIANGLES);
    for (int i = 0; i < teeth; ++i) {
        const float z0 = -0.5f + pitch * static_cast<float>(i);  // low edge of the tooth
        const float z1 = z0 + pitch;                              // the glazed vertical edge
        const glm::vec3 a0(-0.5f, 0.0f, z0), a1(0.5f, 0.0f, z0);  // low edge
        const glm::vec3 b0(-0.5f, 0.0f, z1), b1(0.5f, 0.0f, z1);  // foot of the glazing
        const glm::vec3 c0(-0.5f, 1.0f, z1), c1(0.5f, 1.0f, z1);  // ridge

        paint(sheet);
        quad(a0, c0, c1, a1);  // sloping roof sheet, faces up and back (-z)
        triangle(a0, b0, c0);  // end gable at x = -0.5
        triangle(a1, c1, b1);  // end gable at x = +0.5
        quad(a0, a1, b1, b0);  // underside
        paint(glazing);
        quad(b0, b1, c1, c0);  // vertical north-light glazing, faces +z
    }
    glEnd();
}

void RevolvedSurface::build(const std::vector<glm::vec2>& profile, int slices) {
    rows_ = static_cast<int>(profile.size());
    slices_ = slices;
    points_.clear();
    normals_.clear();
    const float kPi = 3.14159265358979f;
    for (int i = 0; i < rows_; ++i) {
        // Normal of the profile curve at this point, in the (r, y) plane.
        const glm::vec2 prev = profile[i > 0 ? i - 1 : i];
        const glm::vec2 next = profile[i + 1 < rows_ ? i + 1 : i];
        const glm::vec2 t = next - prev;
        glm::vec2 n2(t.y, -t.x);
        n2 = glm::length(n2) > 0.0f ? glm::normalize(n2) : glm::vec2(0.0f, 1.0f);

        for (int j = 0; j <= slices; ++j) {
            const float theta = 2.0f * kPi * static_cast<float>(j) / static_cast<float>(slices);
            // Ry(theta) applied to (r, y, 0):
            //   [ cos  0  sin ] [r]   [ r cos ]
            //   [  0   1   0  ] [y] = [   y   ]
            //   [-sin  0  cos ] [0]   [-r sin ]
            glm::mat3 ry(1.0f);
            ry[0] = glm::vec3(std::cos(theta), 0.0f, -std::sin(theta));  // column 0
            ry[2] = glm::vec3(std::sin(theta), 0.0f, std::cos(theta));   // column 2
            points_.push_back(ry * glm::vec3(profile[i].x, profile[i].y, 0.0f));
            normals_.push_back(ry * glm::vec3(n2.x, n2.y, 0.0f));
        }
    }
}

void RevolvedSurface::draw() const {
    const int stride = slices_ + 1;
    for (int i = 0; i + 1 < rows_; ++i) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= slices_; ++j) {
            const glm::vec3& upper = points_[(i + 1) * stride + j];
            const glm::vec3& lower = points_[i * stride + j];
            const glm::vec3& nu = normals_[(i + 1) * stride + j];
            const glm::vec3& nl = normals_[i * stride + j];
            glNormal3f(nu.x, nu.y, nu.z);
            glVertex3f(upper.x, upper.y, upper.z);
            glNormal3f(nl.x, nl.y, nl.z);
            glVertex3f(lower.x, lower.y, lower.z);
        }
        glEnd();
    }
}

}  // namespace team23
