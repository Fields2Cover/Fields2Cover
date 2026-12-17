//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#include <utility>
#include "fields2cover/headland_generator/constant_headland.h"

namespace f2c::hg {

F2CCells ConstHL::generateHeadlands(
    const F2CCells& field, double dist_headland) {
  return field.buffer(-dist_headland);
}

F2CCells ConstHL::generateHeadlands(
    const F2CCells& field, double dist_border, double dist_obstacles) {
  if (dist_border == dist_obstacles) {
    return generateHeadlands(field, dist_border);
  }
  F2CCells mainland;
  for (auto&& cell : field) {
    F2CCells inner =
      F2CCells(F2CCell(cell.getExteriorRing())).buffer(-dist_border);
    F2CCells obstacles;
    for (size_t i = 0; i + 1 < cell.size(); ++i) {
      obstacles = obstacles.unionOp(
        F2CCells(F2CCell(cell.getInteriorRing(i))).buffer(dist_obstacles));
    }
    if (!obstacles.isEmpty()) {
      inner = inner.difference(obstacles);
    }
    for (auto&& c : inner) {
      mainland.addGeometry(c);
    }
  }
  return mainland;
}

F2CCells ConstHL::generateHeadlandArea(
    const F2CCells& field, double swath_width, int n_swaths) {
  return field.buffer(-swath_width * n_swaths);
}

std::vector<F2CCells> ConstHL::generateHeadlandSwaths(
    const F2CCells& field, double swath_width, int n_swaths, bool dir_out2in) {
  std::vector<F2CCells> hl;
  if (dir_out2in) {
    for (int i = 0; i < n_swaths; ++i) {
      hl.emplace_back(field.buffer(-swath_width * (i + 0.5)));
    }
  } else {
    hl.emplace_back(field.buffer(-swath_width * (n_swaths - 0.5)));
    for (int i = 1; i < n_swaths; ++i) {
      hl.emplace_back(hl.back().buffer(swath_width));
    }
  }
  return hl;
}


}  // namespace f2c::hg

