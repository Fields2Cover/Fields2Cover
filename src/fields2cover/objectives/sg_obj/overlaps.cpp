//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#include "fields2cover/objectives/sg_obj/overlaps.h"

namespace f2c::obj {

double Overlaps::computeCost(const F2CCell& poly, const F2CSwaths& swaths) {
  return computeCost(F2CCells(poly), swaths);
}

double Overlaps::computeCost(const F2CCells& poly, const F2CSwaths& swaths) {
  double area_overlaped {0.0};
  std::vector<F2CCells> areas;
  for (const auto& swath : swaths) {
    const F2CCells area = swath.areaCovered(poly);
    for (const auto& other : areas) {
      if (area.intersects(other)) {
        area_overlaped += area.intersection(other).area();
      }
    }
    areas.emplace_back(area);
  }
  return area_overlaped / poly.area();
}


}  // namespace f2c::obj

