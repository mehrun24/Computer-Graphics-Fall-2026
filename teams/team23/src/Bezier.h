// Cubic Bézier segments and a closed path made of them. All curve maths is
// our own (de Casteljau); no GLM curve or spline helpers are used.
#pragma once

#include <vector>

#include <citylab/CityLab.h>

namespace team23 {

struct CubicBezier {
    glm::vec3 p[4];

    // de Casteljau: three rounds of linear interpolation.
    glm::vec3 point(float t) const;
    // B'(t) = 3[(1-t)^2 (P1-P0) + 2(1-t)t (P2-P1) + t^2 (P3-P2)]
    glm::vec3 derivative(float t) const;
};

class BezierPath {
public:
    // A closed Catmull-Rom spline through the waypoints, stored as one cubic
    // Bézier per span:  B0 = Pi,  B1 = Pi + (Pi+1 - Pi-1)/6,
    //                   B2 = Pi+1 - (Pi+2 - Pi)/6,  B3 = Pi+1.
    // Neighbouring segments share B3/B0 and their B2, B3, B1 are collinear
    // with B3 in the middle, so every joint is C1.
    void buildClosedCatmullRom(const std::vector<glm::vec3>& waypoints);

    int segmentCount() const { return static_cast<int>(segments_.size()); }
    const CubicBezier& segment(int i) const { return segments_[i]; }
    float length() const { return arcLength_.empty() ? 0.0f : arcLength_.back(); }

    // u runs from 0 to segmentCount(): the whole part picks the segment, the
    // fraction is that segment's t (equal steps in t).
    glm::vec3 pointAt(float u) const;
    glm::vec3 derivativeAt(float u) const;

    // Inverse of the arc-length table: the u that lies s metres along the path.
    float parameterAtDistance(float s) const;
    // The other way round: how many metres along the path u is.
    float distanceAtParameter(float u) const;

    void drawCurve(int stepsPerSegment) const;  // GL_LINE_STRIP
    void drawControlPolygon() const;            // control points and their polygon

private:
    void locate(float u, int& seg, float& t) const;

    std::vector<CubicBezier> segments_;
    static constexpr int kSamplesPerSegment = 64;
    std::vector<float> arcLength_;  // cumulative length at u = k / kSamplesPerSegment
};

}  // namespace team23
