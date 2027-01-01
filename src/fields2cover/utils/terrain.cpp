// SPDX-License-Identifier: BSD-3-Clause
#include "fields2cover/utils/terrain.h"

#include <gdal_priv.h>
#include <ogr_spatialref.h>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace f2c {

double TerrainSample::longitudinalGrade(double heading) const {
  return dz_dx * std::cos(heading) + dz_dy * std::sin(heading);
}

double TerrainSample::crossGrade(double heading) const {
  return -dz_dx * std::sin(heading) + dz_dy * std::cos(heading);
}

Terrain::Terrain(const std::string& filename)
    : dataset_(nullptr, [](GDALDataset* ds) { GDALClose(ds); }) {
  GDALAllRegister();
  dataset_.reset(static_cast<GDALDataset*>(
      GDALOpen(filename.c_str(), GA_ReadOnly)));
  if (!dataset_ || dataset_->GetRasterCount() < 1 ||
      dataset_->GetRasterXSize() < 2 || dataset_->GetRasterYSize() < 2) {
    throw std::runtime_error("Terrain needs a readable 2x2 or larger raster");
  }
  const auto* srs = dataset_->GetSpatialRef();
  if (srs && srs->IsGeographic()) {
    throw std::invalid_argument("Project the elevation raster before sampling");
  }
  double transform[6];
  if (dataset_->GetGeoTransform(transform) != CE_None ||
      !GDALInvGeoTransform(transform, inverse_)) {
    throw std::runtime_error("Terrain needs an invertible geotransform");
  }
}

TerrainSample Terrain::sample(const types::Point& point) const {
  // GDAL maps pixel corners. Interpolate between pixel centres instead.
  // Map coordinates can be millions of metres from the origin. Round
  // to a centre only within the floating-point error of the affine sum.
  auto pixel = [&point](const double* inv) {
    const double a = inv[1] * point.X();
    const double b = inv[2] * point.Y();
    const double value = inv[0] + a + b - 0.5;
    const double tolerance = 4 * std::numeric_limits<double>::epsilon() *
        (std::abs(inv[0]) + std::abs(a) + std::abs(b) + 0.5);
    const double nearest = std::round(value);
    return std::abs(value - nearest) <= tolerance ? nearest : value;
  };
  const double u = pixel(inverse_);
  const double v = pixel(inverse_ + 3);
  auto* band = dataset_->GetRasterBand(1);
  const int last_col = band->GetXSize() - 1;
  const int last_row = band->GetYSize() - 1;
  if (!(u >= 0 && u <= last_col && v >= 0 && v <= last_row)) {
    throw std::out_of_range("Point outside terrain pixel centres");
  }
  // At the last centre use the cell immediately to its left or above.
  const int col = std::min(static_cast<int>(u), last_col - 1);
  const int row = std::min(static_cast<int>(v), last_row - 1);
  const double x = u - col;
  const double y = v - row;
  if (!(band->GetMaskFlags() & GMF_ALL_VALID)) {
    unsigned char mask[4];
    auto* validity = band->GetMaskBand();
    if (!validity || validity->RasterIO(GF_Read, col, row, 2, 2,
        mask, 2, 2, GDT_Byte, 0, 0) != CE_None ||
        std::find(mask, mask + 4, 0) != mask + 4) {
      throw std::runtime_error("Missing terrain data in interpolation cell");
    }
  }
  double z[4];
  if (band->RasterIO(GF_Read, col, row, 2, 2, z, 2, 2,
      GDT_Float64, 0, 0) != CE_None) {
    throw std::runtime_error("Cannot read terrain heights");
  }
  const double scale = band->GetScale();
  const double offset = band->GetOffset();
  for (double& h : z) {
    h = h * scale + offset;
    if (!std::isfinite(h)) {
      throw std::runtime_error("Non-finite terrain height");
    }
  }
  const double top = z[0] + x * (z[1] - z[0]);
  const double bottom = z[2] + x * (z[3] - z[2]);
  const double du = (1 - y) * (z[1] - z[0]) + y * (z[3] - z[2]);
  const double dv = bottom - top;
  // Chain rule also handles rotated grids and north-up (negative Y) pixels.
  return {top + y * dv, du * inverse_[1] + dv * inverse_[4],
      du * inverse_[2] + dv * inverse_[5]};
}

}  // namespace f2c
