// The main structures of the logistics hub. Each function places its
// structure with the data in Layout.h and draws its parts in nested frames.
#pragma once

#include "Geometry.h"
#include "Layout.h"

namespace team23 {

// Cross-dock warehouse: warehouse -> dock bay -> bay parts (3 levels).
// animatedBay is left out here and drawn every frame by drawAnimatedDockBay.
void drawWarehouse(const Warehouse& w, int animatedBay);
void drawAnimatedDockBay(const Warehouse& w, int bay, float doorOpen, float lipDegrees);

// Three-storey office: building -> floor -> window parts.
void drawOffice(const Office& o);
// The pivot rotation of one entrance leaf (side -1 left, +1 right), office frame.
void officeLeafMatrix(const Office& o, int side);

// Security gatehouse; its boom barrier is drawn on its own because it moves.
void drawGatehouse(const Gatehouse& g);
void drawBarrierBoom(const Gatehouse& g, float openDegrees);

// Rail-mounted gantry crane over the container stacks (the landmark).
// The fixed frame is static; the trolley, hoist and load move:
// crane -> trolley (joint 1, x) -> load (joint 2: hoist y, swing and tilt) -> container.
// loadX, loadY: the middle of the spreader in the crane's frame.
void drawGantryCrane(const GantryCrane& c);
void drawCraneTrolley(const GantryCrane& c, float trolleyX, float loadX, float loadY, float tiltDegrees);

// Water tower; its tank is a surface of revolution built in init().
void drawWaterTower(const WaterTower& t, const RevolvedSurface& tank);

}  // namespace team23
