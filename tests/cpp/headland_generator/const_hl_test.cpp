//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#include <gtest/gtest.h>
#include <fstream>
#include "fields2cover/headland_generator/constant_headland.h"
#include "fields2cover/utils/random.h"
#include "fields2cover/types.h"

TEST(fields2cover_hl_const_gen, empty_area) {
  f2c::Random rand;
  f2c::hg::ConstHL hl_gen;

  auto field = rand.generateRandField(1e3, 5);
  EXPECT_NEAR(field.area(), 1e3, 1e-2);
  auto no_hl = hl_gen.generateHeadlands(field.getField(), 1e2);
  EXPECT_NEAR(no_hl.area(), 0, 1e-7);
}

TEST(fields2cover_hl_const_gen, border_area) {
  f2c::Random rand;
  f2c::hg::ConstHL hl_gen;

  auto field = rand.generateRandField(1e5, 5);
  auto no_hl = hl_gen.generateHeadlands(field.getField(), 1.0);
  auto extra_hl = hl_gen.generateHeadlands(field.getField(), -1.0);

  EXPECT_GT(field.area(), 0);
  EXPECT_NEAR(field.area(), 1e5, 1);
  EXPECT_NEAR(no_hl.area(), 1e5 * 0.9, 1e4);
  EXPECT_GT(no_hl.area() / field.area(), 0.9);
  EXPECT_LT(no_hl.area() / field.area(), 0.999);
  EXPECT_NEAR(extra_hl.area(), 1e5 * 1.1, 1e4);
  EXPECT_LT(extra_hl.area() / field.area(), 1.1);
  EXPECT_GT(extra_hl.area() / field.area(), 1.001);
}

TEST(fields2cover_hl_const_gen, border_swaths) {
  f2c::Random rand (4242);
  f2c::hg::ConstHL hl_gen;

  F2CField field = rand.generateRandField(1e4, 5);
  std::vector<F2CCells> hl_swaths = hl_gen.generateHeadlandSwaths(field.getField(), 3.0, 10);
  F2CCells no_hl = hl_gen.generateHeadlandArea(field.getField(), 3.0, 10);

  EXPECT_NEAR(field.area(), 1e4, 1e-3);
  EXPECT_EQ(hl_swaths.size(), 10);
  for (size_t i = 0; i < hl_swaths.size()-1; ++i) {
    if (i > 0) {
      EXPECT_LT(hl_swaths[i + 1].area(), hl_swaths[i].area());
    } else {
      EXPECT_LT(hl_swaths[i].area(), field.area());
    }
    EXPECT_EQ(hl_swaths[i].size(), 1);
  }
  EXPECT_GT(hl_swaths.back().area(), no_hl.area());
}



namespace {

F2CLinearRing rect(double x0, double y0, double x1, double y1) {
  return F2CLinearRing({F2CPoint(x0, y0), F2CPoint(x1, y0), F2CPoint(x1, y1),
      F2CPoint(x0, y1), F2CPoint(x0, y0)});
}

}  // namespace

TEST(fields2cover_hl_const_gen, obstacle_width) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 100, 100))};
  field.addRing(0, rect(45, 45, 55, 55));

  // Border shrunk by 10 (80 x 80); the 10 x 10 obstacle grown by 2 keeps
  // its square corners, as buffer does (14 x 14).
  auto mainland = hl_gen.generateHeadlands(field, 10.0, 2.0);
  EXPECT_NEAR(mainland.area(), 80 * 80 - 14 * 14, 1e-6);
  ASSERT_EQ(mainland.size(), 1);
  EXPECT_EQ(mainland.getGeometry(0).size(), 2);

  // An obstacle distance of 0 leaves the obstacle as it is.
  EXPECT_NEAR(hl_gen.generateHeadlands(field, 10.0, 0.0).area(),
      80 * 80 - 100, 1e-6);

  // A wider obstacle distance takes more mainland.
  EXPECT_LT(hl_gen.generateHeadlands(field, 10.0, 5.0).area(),
      mainland.area());
}

TEST(fields2cover_hl_const_gen, obstacle_width_equal_distances) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 100, 100))};
  field.addRing(0, rect(45, 45, 55, 55));
  field.addRing(0, rect(10, 70, 20, 80));

  EXPECT_NEAR(hl_gen.generateHeadlands(field, 4.0, 4.0).area(),
      hl_gen.generateHeadlands(field, 4.0).area(), 1e-9);
}

TEST(fields2cover_hl_const_gen, obstacle_width_without_obstacles) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 100, 50))};

  auto mainland = hl_gen.generateHeadlands(field, 5.0, 1.0);
  EXPECT_NEAR(mainland.area(), 90 * 40, 1e-6);
  EXPECT_NEAR(mainland.area(),
      hl_gen.generateHeadlands(field, 5.0).area(), 1e-6);
}

TEST(fields2cover_hl_const_gen, obstacle_width_merging_obstacles) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 100, 100))};
  // 3 m apart: separate with a 1 m distance, merged with a 2 m one.
  field.addRing(0, rect(40, 45, 48, 55));
  field.addRing(0, rect(51, 45, 59, 55));

  auto apart = hl_gen.generateHeadlands(field, 10.0, 1.0);
  ASSERT_EQ(apart.size(), 1);
  EXPECT_EQ(apart.getGeometry(0).size(), 3);

  auto merged = hl_gen.generateHeadlands(field, 10.0, 2.0);
  ASSERT_EQ(merged.size(), 1);
  EXPECT_EQ(merged.getGeometry(0).size(), 2);
}

TEST(fields2cover_hl_const_gen, obstacle_width_splits_mainland) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 100, 40))};
  // A long obstacle across the field: once grown it reaches past the
  // shrunk border on both sides and cuts the mainland in two.
  field.addRing(0, rect(2, 18, 98, 22));

  auto mainland = hl_gen.generateHeadlands(field, 5.0, 2.0);
  EXPECT_EQ(mainland.size(), 2);
  // 90 x 30 shrunk border minus the 90 x 8 band of the grown obstacle.
  EXPECT_NEAR(mainland.area(), 90 * 30 - 90 * 8, 1e-6);
}

TEST(fields2cover_hl_const_gen, obstacle_width_several_cells) {
  f2c::hg::ConstHL hl_gen;
  F2CCells field {F2CCell(rect(0, 0, 50, 50))};
  field.addGeometry(F2CCell(rect(100, 0, 150, 50)));
  field.addRing(1, rect(120, 20, 130, 30));

  auto mainland = hl_gen.generateHeadlands(field, 5.0, 1.0);
  EXPECT_EQ(mainland.size(), 2);
  EXPECT_NEAR(mainland.area(), 40 * 40 + 40 * 40 - 12 * 12, 1e-6);
}
