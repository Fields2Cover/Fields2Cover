// SPDX-License-Identifier: BSD-3-Clause
#pragma once
#ifndef FIELDS2COVER_UTILS_TERRAIN_H_
#define FIELDS2COVER_UTILS_TERRAIN_H_

#include <memory>
#include <string>
#include "fields2cover/types/Point.h"

class GDALDataset;

namespace f2c {

/// Derivatives are rise per unit horizontal distance, not angles or percent.
struct TerrainSample {
  double elevation;
  double dz_dx;
  double dz_dy;

  /// Heading in radians counterclockwise from +X. Positive is uphill.
  double longitudinalGrade(double heading) const;
  /// Positive when the terrain rises towards the vehicle's left.
  double crossGrade(double heading) const;
};

/// Read band 1 of a GDAL elevation raster. Use a projected coordinate
/// system and matching horizontal and vertical units. No reprojection.
/// Use a separate instance per thread (the GDAL dataset is not shared).
class Terrain {
 public:
  explicit Terrain(const std::string& filename);

  /// Bilinear elevation and its local gradient at an absolute map point.
  /// For field-relative coordinates add field.getRefPoint() first.
  /// Throws std::out_of_range beyond the outer pixel centres, and
  /// std::runtime_error for missing data in the interpolation cell.
  TerrainSample sample(const types::Point& point) const;

 private:
  std::unique_ptr<GDALDataset, void(*)(GDALDataset*)> dataset_;
  double inverse_[6];
};

}  // namespace f2c

#endif  // FIELDS2COVER_UTILS_TERRAIN_H_
