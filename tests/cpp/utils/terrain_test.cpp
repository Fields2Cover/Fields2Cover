// SPDX-License-Identifier: BSD-3-Clause
#include <gtest/gtest.h>
#include <gdal_priv.h>
#include <array>
#include <cmath>
#include <limits>
#include <stdexcept>
#include "fields2cover/utils/terrain.h"

namespace {
using f2c::types::Point;

class TerrainTest : public ::testing::Test {
 protected:
  const char* file = "/vsimem/f2c-terrain.tif";
  void TearDown() override { VSIUnlink(file); }

  void write(std::array<double, 9> heights,
      std::array<double, 6> transform = {100, 2, 0, 200, 0, -4},
      bool geographic = false) {
    GDALAllRegister();
    auto* driver = GetGDALDriverManager()->GetDriverByName("GTiff");
    ASSERT_NE(driver, nullptr);
    auto* ds = driver->Create(file, 3, 3, 1, GDT_Float64, nullptr);
    ASSERT_NE(ds, nullptr);
    EXPECT_EQ(CE_None, ds->SetGeoTransform(transform.data()));
    if (geographic) {
      OGRSpatialReference srs;
      ASSERT_EQ(OGRERR_NONE, srs.importFromEPSG(4326));
      EXPECT_EQ(CE_None, ds->SetSpatialRef(&srs));
    }
    auto* band = ds->GetRasterBand(1);
    EXPECT_EQ(CE_None, band->SetNoDataValue(-9999));
    EXPECT_EQ(CE_None, band->SetScale(0.5));
    EXPECT_EQ(CE_None, band->SetOffset(10));
    EXPECT_EQ(CE_None, band->RasterIO(GF_Write, 0, 0, 3, 3, heights.data(),
        3, 3, GDT_Float64, 0, 0));
    GDALClose(ds);
  }
};

TEST_F(TerrainTest, planeAndHeadings) {
  write({0, 1, 2, 4, 5, 6, 8, 9, 10});
  f2c::Terrain dem(file);
  const auto s = dem.sample(Point(102, 197));
  EXPECT_DOUBLE_EQ(s.elevation, 10.75);
  EXPECT_DOUBLE_EQ(s.dz_dx, 0.25);
  EXPECT_DOUBLE_EQ(s.dz_dy, -0.5);
  EXPECT_DOUBLE_EQ(s.longitudinalGrade(0), 0.25);
  EXPECT_DOUBLE_EQ(s.crossGrade(0), -0.5);
  EXPECT_NEAR(s.longitudinalGrade(M_PI / 2), -0.5, 1e-12);
  EXPECT_NEAR(s.crossGrade(M_PI / 2), -0.25, 1e-12);
  EXPECT_NEAR(s.longitudinalGrade(M_PI), -0.25, 1e-12);
}

TEST_F(TerrainTest, bilinearSurface) {
  write({0, 0, 0, 0, 8, 0, 0, 0, 0});
  const auto s = f2c::Terrain(file).sample(Point(101.5, 196));
  EXPECT_DOUBLE_EQ(s.elevation, 10.5);
  EXPECT_DOUBLE_EQ(s.dz_dx, 1.0);
  EXPECT_DOUBLE_EQ(s.dz_dy, -0.25);
}

TEST_F(TerrainTest, rotatedGrid) {
  // Row increases east, column increases north.
  write({0, 2, 4, 6, 8, 10, 12, 14, 16}, {0, 0, 3, 0, 2, 0});
  const auto s = f2c::Terrain(file).sample(Point(3, 2));
  EXPECT_NEAR(s.elevation, 12, 1e-12);
  EXPECT_NEAR(s.dz_dx, 1, 1e-12);
  EXPECT_NEAR(s.dz_dy, 0.5, 1e-12);
}

TEST_F(TerrainTest, centreLimitsAndInvalidCoordinates) {
  write({0, 1, 2, 3, 4, 5, 6, 7, 8});
  f2c::Terrain dem(file);
  EXPECT_DOUBLE_EQ(dem.sample(Point(101, 198)).elevation, 10);
  EXPECT_DOUBLE_EQ(dem.sample(Point(105, 190)).elevation, 14);
  EXPECT_THROW(dem.sample(Point(100.99, 198)), std::out_of_range);
  EXPECT_THROW(dem.sample(Point(105, 189.99)), std::out_of_range);
  EXPECT_THROW(dem.sample(Point(NAN, 196)), std::out_of_range);
}

TEST_F(TerrainTest, fractionalPixelsAtMapScale) {
  write({0, 1, 2, 3, 4, 5, 6, 7, 8}, {587048, 0.3, 0, 5737990, 0, -0.3});
  f2c::Terrain dem(file);
  EXPECT_NEAR(dem.sample(Point(587048.15, 5737989.85)).elevation, 10, 1e-8);
  EXPECT_NEAR(dem.sample(Point(587048.75, 5737989.25)).elevation, 14, 1e-8);
  EXPECT_THROW(dem.sample(Point(587048.149, 5737989.85)), std::out_of_range);
}

TEST_F(TerrainTest, missingHeightInvalidatesOnlyLocalCell) {
  write({-9999, 0, 0, 0, 0, 0, 0, 0, 0});
  f2c::Terrain dem(file);
  EXPECT_THROW(dem.sample(Point(102, 196)), std::runtime_error);
  EXPECT_DOUBLE_EQ(dem.sample(Point(104, 192)).dz_dx, 0);
}

TEST_F(TerrainTest, nonFiniteHeight) {
  write({std::numeric_limits<double>::infinity(), 0, 0, 0, 0, 0, 0, 0, 0});
  EXPECT_THROW(f2c::Terrain(file).sample(Point(102, 196)), std::runtime_error);
}

TEST_F(TerrainTest, singularGrid) {
  write({}, {0, 1, 1, 0, 2, 2});
  EXPECT_THROW(f2c::Terrain{file}, std::runtime_error);
}

TEST_F(TerrainTest, rejectGeographicCoordinates) {
  write({}, {0, 1, 0, 0, 0, -1}, true);
  EXPECT_THROW(f2c::Terrain{file}, std::invalid_argument);
}
}  // namespace
