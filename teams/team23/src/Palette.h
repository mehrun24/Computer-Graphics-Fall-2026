// Colours of the logistics hub, in one place.
#pragma once

#include <citylab/CityLab.h>

namespace team23 {

struct Rgb {
    float r, g, b;
};

inline void paint(const Rgb& c) { glColor3f(c.r, c.g, c.b); }
// Translucent paint for glass; drawn in the last pass with blending on.
inline void paintGlass(const Rgb& c, float alpha) { glColor4f(c.r, c.g, c.b, alpha); }

namespace palette {
// Ground
constexpr Rgb lawn{0.34f, 0.50f, 0.25f};
constexpr Rgb hedge{0.24f, 0.46f, 0.22f};
constexpr Rgb asphalt{0.27f, 0.28f, 0.30f};
constexpr Rgb yardConcrete{0.56f, 0.56f, 0.54f};
constexpr Rgb paving{0.80f, 0.77f, 0.71f};
constexpr Rgb curb{0.86f, 0.86f, 0.84f};
constexpr Rgb markingWhite{0.95f, 0.95f, 0.92f};
constexpr Rgb markingYellow{0.97f, 0.80f, 0.16f};
// Buildings
constexpr Rgb cladding{0.86f, 0.88f, 0.90f};
constexpr Rgb plinth{0.58f, 0.59f, 0.60f};
constexpr Rgb roofMetal{0.70f, 0.72f, 0.74f};
constexpr Rgb officeWhite{0.94f, 0.94f, 0.92f};
constexpr Rgb glass{0.42f, 0.60f, 0.74f};
constexpr Rgb darkGlass{0.20f, 0.30f, 0.38f};
constexpr Rgb frame{0.25f, 0.27f, 0.30f};
// Brand colours of the hub
constexpr Rgb brandBlue{0.10f, 0.36f, 0.66f};
constexpr Rgb brandOrange{0.96f, 0.52f, 0.12f};
// Metal and rubber
constexpr Rgb steel{0.58f, 0.61f, 0.65f};
constexpr Rgb darkSteel{0.28f, 0.30f, 0.33f};
constexpr Rgb rubber{0.09f, 0.09f, 0.10f};
constexpr Rgb craneYellow{0.97f, 0.76f, 0.10f};
constexpr Rgb warningRed{0.85f, 0.14f, 0.12f};
constexpr Rgb white{0.96f, 0.96f, 0.96f};
// Nature and goods
constexpr Rgb trunk{0.42f, 0.30f, 0.20f};
constexpr Rgb leaves{0.27f, 0.52f, 0.24f};
constexpr Rgb leavesLight{0.40f, 0.62f, 0.28f};
constexpr Rgb palletWood{0.72f, 0.56f, 0.36f};
constexpr Rgb cardboard{0.76f, 0.62f, 0.42f};
constexpr Rgb wrapFilm{0.88f, 0.90f, 0.92f};

// Interiors
constexpr Rgb floorConcrete{0.50f, 0.50f, 0.49f};
constexpr Rgb terrazzo{0.60f, 0.58f, 0.54f};
constexpr Rgb carpet{0.36f, 0.40f, 0.46f};
constexpr Rgb ceiling{0.90f, 0.90f, 0.88f};
constexpr Rgb lightPanel{1.0f, 0.98f, 0.90f};
constexpr Rgb rackOrange{0.90f, 0.42f, 0.10f};
constexpr Rgb rackBlue{0.14f, 0.30f, 0.56f};
constexpr Rgb deskTop{0.86f, 0.84f, 0.80f};
constexpr Rgb woodTop{0.62f, 0.44f, 0.28f};
constexpr Rgb parquet{0.44f, 0.32f, 0.22f};
constexpr Rgb chairFabric{0.16f, 0.18f, 0.22f};
constexpr Rgb sofaFabric{0.30f, 0.42f, 0.58f};
constexpr Rgb screen{0.06f, 0.08f, 0.12f};
constexpr Rgb screenGlow{0.30f, 0.62f, 0.86f};
constexpr Rgb potClay{0.62f, 0.36f, 0.24f};
constexpr Rgb stairStone{0.70f, 0.70f, 0.68f};
constexpr Rgb railSteel{0.45f, 0.47f, 0.50f};
constexpr Rgb safetyGreen{0.10f, 0.55f, 0.30f};

// Shipping-container colours, picked by index.
constexpr Rgb containers[] = {
    {0.72f, 0.16f, 0.12f},  // red
    {0.12f, 0.34f, 0.62f},  // blue
    {0.18f, 0.52f, 0.34f},  // green
    {0.92f, 0.55f, 0.14f},  // orange
    {0.55f, 0.57f, 0.60f},  // grey
    {0.10f, 0.50f, 0.58f},  // teal
};
constexpr int kContainerColours = sizeof(containers) / sizeof(containers[0]);

// Car colours, picked by index.
constexpr Rgb cars[] = {
    {0.92f, 0.92f, 0.92f}, {0.15f, 0.16f, 0.18f}, {0.70f, 0.12f, 0.12f},
    {0.20f, 0.36f, 0.62f}, {0.62f, 0.64f, 0.66f}, {0.85f, 0.70f, 0.25f},
};
constexpr int kCarColours = sizeof(cars) / sizeof(cars[0]);
}  // namespace palette

}  // namespace team23
