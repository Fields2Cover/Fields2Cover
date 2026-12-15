//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#include <boost/math/constants/constants.hpp>
#include "fields2cover/swath_generator/swath_generator_base.h"

namespace f2c::sg {

bool SwathGeneratorBase::getAllowOverlap() const {
  return this->allow_overlap;
}

void SwathGeneratorBase::setAllowOverlap(bool value) {
  this->allow_overlap = value;
}

F2CSwaths SwathGeneratorBase::generateBestSwaths(
    f2c::obj::SGObjective& obj, double op_width, const F2CCell& poly) {
  const double ang = computeBestAngle(obj, op_width, poly);
  F2CSwaths swaths = generateSwaths(ang, op_width, poly);
  if (swaths.size() > 0) {
    return swaths;
  }
  // The objectives score an angle from the cell border alone, so on a cell with
  // a hairline spur the cheapest angle can cover nothing and the cell is skipped
  // without a word. Sweep for an angle that does cover it.
  constexpr int kTries = 8;
  for (int i = 1; i < kTries; ++i) {
    F2CSwaths alt = generateSwaths(
        ang + i * boost::math::constants::pi<double>() / kTries,
        op_width, poly);
    if (alt.size() > 0) {
      return alt;
    }
  }
  return swaths;
}

F2CSwathsByCells SwathGeneratorBase::generateBestSwaths(
    f2c::obj::SGObjective& obj, double op_width, const F2CCells& polys) {
  F2CSwathsByCells swaths;
  for (auto&& p : polys) {
    swaths.emplace_back(generateBestSwaths(obj, op_width, p));
  }
  return swaths;
}

F2CSwathsByCells SwathGeneratorBase::generateSwaths(double angle,
    double op_width, const F2CCells& polys) {
  F2CSwathsByCells swaths;
  for (auto&& p : polys) {
    swaths.emplace_back(generateSwaths(angle, op_width, p));
  }
  return swaths;
}


F2CSwaths SwathGeneratorBase::generateSwaths(double angle,
    double op_width, const F2CCell& poly) {
  auto rot_poly {F2CPoint(0.0, 0.0).rotateFromPoint(-angle, poly)};

  double field_height {rot_poly.getHeight()};
  F2CPoint min_point(rot_poly.getDimMinX(), rot_poly.getDimMinY());
  auto seed_curve = rot_poly.createStraightLongLine(min_point, 0.0);

  double curve_y {-0.5 * op_width};
  F2CMultiLineString paths;
  while (field_height > curve_y + (allow_overlap ? 0.0 : 0.5 * op_width)) {
    curve_y += op_width;
    paths.addGeometry(F2CPoint(0.0, 0.0).rotateFromPoint(angle,
        seed_curve + F2CPoint(0.0, curve_y)));
  }
  // The last line falls outside the field: cover the strip it leaves with a
  // swath at the border, unless that strip is only rounding noise.
  if (allow_overlap &&
      field_height - (curve_y - 0.5 * op_width) > 1e-4 * op_width) {
    paths.addGeometry(F2CPoint(0.0, 0.0).rotateFromPoint(angle,
        seed_curve + F2CPoint(0.0, field_height - 0.5 * op_width)));
  }

  F2CSwaths swaths;
  swaths.append(paths, poly, op_width, f2c::types::SwathType::MAINLAND);
  return swaths;
}


double SwathGeneratorBase::computeCostOfAngle(f2c::obj::SGObjective& obj,
    double ang, double op_width, const F2CCell& poly) {
  if (obj.isFastCompAvailable()) {
    return obj.computeCostWithMinimizingSign(ang, op_width, poly);
  }
  return obj.computeCostWithMinimizingSign(poly,
      generateSwaths(ang, op_width, poly));
}

}  // namespace f2c::sg

