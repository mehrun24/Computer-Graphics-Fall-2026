#include "Bezier.h"

#include <algorithm>
#include <cmath>

namespace team23 {

using namespace citylab;

namespace {
// Linear interpolation (1-t)a + tb, written out instead of using a library helper.
glm::vec3 lerp3(const glm::vec3& a, const glm::vec3& b, float t) { return a + (b - a) * t; }
}  // namespace

glm::vec3 CubicBezier::point(float t) const {
    const glm::vec3 a = lerp3(p[0], p[1], t);  // round 1
    const glm::vec3 b = lerp3(p[1], p[2], t);
    const glm::vec3 c = lerp3(p[2], p[3], t);
    const glm::vec3 d = lerp3(a, b, t);        // round 2
    const glm::vec3 e = lerp3(b, c, t);
    return lerp3(d, e, t);                     // round 3: B(t)
}

glm::vec3 CubicBezier::derivative(float t) const {
    const float s = 1.0f - t;
    return 3.0f * (s * s * (p[1] - p[0]) + 2.0f * s * t * (p[2] - p[1]) + t * t * (p[3] - p[2]));
}

void BezierPath::buildClosedCatmullRom(const std::vector<glm::vec3>& w) {
    segments_.clear();
    const int n = static_cast<int>(w.size());
    for (int i = 0; i < n; ++i) {
        const glm::vec3& prev = w[(i + n - 1) % n];
        const glm::vec3& p0 = w[i];
        const glm::vec3& p1 = w[(i + 1) % n];
        const glm::vec3& next = w[(i + 2) % n];
        CubicBezier b;
        b.p[0] = p0;
        b.p[1] = p0 + (p1 - prev) / 6.0f;
        b.p[2] = p1 - (next - p0) / 6.0f;
        b.p[3] = p1;
        segments_.push_back(b);
    }

    // Arc-length table, sampled at equal steps of t.
    arcLength_.assign(1, 0.0f);
    glm::vec3 last = pointAt(0.0f);
    const int samples = n * kSamplesPerSegment;
    for (int k = 1; k <= samples; ++k) {
        const glm::vec3 p = pointAt(static_cast<float>(k) / kSamplesPerSegment);
        arcLength_.push_back(arcLength_.back() + glm::length(p - last));
        last = p;
    }
}

void BezierPath::locate(float u, int& seg, float& t) const {
    const float n = static_cast<float>(segments_.size());
    u = std::fmod(u, n);
    if (u < 0.0f) u += n;
    seg = std::min(static_cast<int>(u), static_cast<int>(segments_.size()) - 1);
    t = u - static_cast<float>(seg);
}

glm::vec3 BezierPath::pointAt(float u) const {
    int seg;
    float t;
    locate(u, seg, t);
    return segments_[seg].point(t);
}

glm::vec3 BezierPath::derivativeAt(float u) const {
    int seg;
    float t;
    locate(u, seg, t);
    return segments_[seg].derivative(t);
}

float BezierPath::parameterAtDistance(float s) const {
    const float total = length();
    if (total <= 0.0f) return 0.0f;
    s = std::fmod(s, total);
    if (s < 0.0f) s += total;
    // First table entry whose length is >= s, then interpolate inside the step.
    const auto it = std::lower_bound(arcLength_.begin(), arcLength_.end(), s);
    const int k = std::max(1, static_cast<int>(it - arcLength_.begin()));
    const float a = arcLength_[k - 1], b = arcLength_[k];
    const float f = b > a ? (s - a) / (b - a) : 0.0f;
    return (static_cast<float>(k - 1) + f) / kSamplesPerSegment;
}

float BezierPath::distanceAtParameter(float u) const {
    if (arcLength_.size() < 2) return 0.0f;
    int seg;
    float t;
    locate(u, seg, t);
    // The table step that holds u, then interpolate inside it (as parameterAtDistance does).
    const float x = (static_cast<float>(seg) + t) * kSamplesPerSegment;
    const int k = std::min(static_cast<int>(x), static_cast<int>(arcLength_.size()) - 2);
    return arcLength_[k] + (arcLength_[k + 1] - arcLength_[k]) * (x - static_cast<float>(k));
}

void BezierPath::drawCurve(int stepsPerSegment) const {
    const int steps = stepsPerSegment * segmentCount();
    glBegin(GL_LINE_STRIP);
    for (int k = 0; k <= steps; ++k) {
        const glm::vec3 p = pointAt(static_cast<float>(k) / stepsPerSegment);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
}

void BezierPath::drawControlPolygon() const {
    glBegin(GL_LINE_STRIP);
    for (const CubicBezier& b : segments_) {
        for (int i = 0; i < 3; ++i) glVertex3f(b.p[i].x, b.p[i].y, b.p[i].z);
    }
    const glm::vec3& first = segments_.front().p[0];
    glVertex3f(first.x, first.y, first.z);
    glEnd();
}

}  // namespace team23
