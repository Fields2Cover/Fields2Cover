//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#include <gtest/gtest.h>
#include <algorithm>
#include <random>
#include "fields2cover/types.h"
#include "fields2cover/objectives/rp_obj/direct_dist_path_obj.h"
#include "fields2cover/route_planning/route_planner_base.h"
#include "fields2cover.h"

TEST(fields2cover_rp_route_plan_base, simple_example) {
  f2c::Random rand(4);
  F2CCells cells {
    F2CCell(F2CLinearRing({
          F2CPoint(0,0), F2CPoint(2,0),F2CPoint(2,2),F2CPoint(0,2), F2CPoint(0,0)
    }))
  };
  cells.addRing(0, F2CLinearRing({
          F2CPoint(.4,.4), F2CPoint(.4,.6),F2CPoint(.6,.6),F2CPoint(.6,.4), F2CPoint(.4,.4)
  }));
  cells.addRing(0, F2CLinearRing({
          F2CPoint(1.2,1.2), F2CPoint(1.2,1.6),F2CPoint(1.6,1.6),F2CPoint(1.6,1.2), F2CPoint(1.2,1.2)
  }));

  cells *= 3e1;

  f2c::hg::ConstHL const_hl;
  F2CCells no_hl = const_hl.generateHeadlandArea(cells, 1, 3);
  auto hl_swaths = const_hl.generateHeadlandSwaths(cells, 1, 3, false);

  f2c::decomp::BoustrophedonDecomp decomp;
  decomp.setSplitAngle(M_PI/2.0);
  auto decomp_cells = decomp.decompose(no_hl);

  f2c::sg::BruteForce bf;
  F2CSwathsByCells swaths = bf.generateSwaths(M_PI/2.0, 5, decomp_cells);

  f2c::rp::RoutePlannerBase route_planner;
  F2CRoute route = route_planner.genRoute(hl_swaths[1], swaths);

  EXPECT_FALSE(route.isEmpty());
  EXPECT_GT(route.sizeVectorSwaths(), 1);
  EXPECT_EQ(route.sizeVectorSwaths(), route.sizeConnections());

  /*
  f2c::Visualizer::figure();
  f2c::Visualizer::plot(cells);
  //f2c::Visualizer::plot(no_hl);
  //f2c::Visualizer::plot(hl_swaths[1]);
  //f2c::Visualizer::plot(decomp_cells);
  //for (auto&& c : route.getConnections())
  f2c::Visualizer::plot(route);
  f2c::Visualizer::show();
  */
}

TEST(fields2cover_rp_route_plan_base, redirect_flag) {
  f2c::Random rand(4);
  F2CCells cells {
    F2CCell(F2CLinearRing({
          F2CPoint(0,0), F2CPoint(2,0),F2CPoint(2,2),F2CPoint(0,2), F2CPoint(0,0)
    }))
  };
  cells.addRing(0, F2CLinearRing({
          F2CPoint(.4,.4), F2CPoint(.4,.6),F2CPoint(.6,.6),F2CPoint(.6,.4), F2CPoint(.4,.4)
  }));
  cells.addRing(0, F2CLinearRing({
          F2CPoint(1.2,1.2), F2CPoint(1.2,1.6),F2CPoint(1.6,1.6),F2CPoint(1.6,1.2), F2CPoint(1.2,1.2)
  }));

  cells *= 3e1;

  f2c::hg::ConstHL const_hl;
  F2CCells no_hl = const_hl.generateHeadlandArea(cells, 1, 3);
  auto hl_swaths = const_hl.generateHeadlandSwaths(cells, 1, 3, false);

  f2c::decomp::BoustrophedonDecomp decomp;
  decomp.setSplitAngle(M_PI/2.0);
  auto decomp_cells = decomp.decompose(no_hl);

  f2c::sg::BruteForce bf;
  F2CSwathsByCells swaths = bf.generateSwaths(M_PI/2.0, 5, decomp_cells);

  f2c::rp::RoutePlannerBase route_planner;
  F2CRoute route = route_planner.genRoute(hl_swaths[1], swaths, false, 1e-4, false);
  
  F2CSwaths old_swaths = swaths.flatten();
  F2CSwaths new_swaths;
  for (size_t sbc = 0; sbc < route.sizeVectorSwaths(); ++sbc) {
    new_swaths.append(route.getSwaths(sbc));
  }

  EXPECT_EQ(new_swaths.size(), old_swaths.size());
  
  for (size_t s = 0; s < new_swaths.size(); ++s) {
    F2CSwath old_swath = old_swaths.at(s);
    F2CSwath new_swath = new_swaths.at(s);
    EXPECT_TRUE(new_swath.hasSameDir(old_swath));
  }

  EXPECT_FALSE(route.isEmpty());
  EXPECT_GT(route.sizeVectorSwaths(), 1);
  EXPECT_EQ(route.sizeVectorSwaths(), route.sizeConnections());

  /*
  f2c::Visualizer::figure();
  f2c::Visualizer::plot(cells);
  //f2c::Visualizer::plot(no_hl);
  //f2c::Visualizer::plot(hl_swaths[1]);
  //f2c::Visualizer::plot(decomp_cells);
  //for (auto&& c : route.getConnections())
  f2c::Visualizer::plot(route);
  f2c::Visualizer::show();
  */
}




TEST(fields2cover_rp_route_plan_base, shortestGraphDoesNotLeaveTheCells) {
  F2CCell cell_a {F2CLinearRing({
      F2CPoint(0,0), F2CPoint(10,0), F2CPoint(10,10), F2CPoint(0,10), F2CPoint(0,0)})};
  F2CCell cell_b {F2CLinearRing({
      F2CPoint(20,0), F2CPoint(30,0), F2CPoint(30,10), F2CPoint(20,10), F2CPoint(20,0)})};

  F2CSwath swath_a {F2CLineString({F2CPoint(2,5), F2CPoint(8,5)}), 1};
  F2CSwath swath_b {F2CLineString({F2CPoint(22,5), F2CPoint(28,5)}), 1};
  F2CSwaths swaths;
  swaths.emplace_back(swath_a);
  swaths.emplace_back(swath_b);
  F2CSwathsByCells swaths_by_cells;
  swaths_by_cells.emplace_back(swaths);

  // Only cell_a is given, so swath_b is outside every cell of the graph.
  F2CCells cells_a {cell_a};
  f2c::rp::RoutePlannerBase route_planner;
  F2CGraph2D g = route_planner.createShortestGraph(cells_a, swaths_by_cells, 1e-4);

  EXPECT_TRUE(g.shortestPath(swath_b.startPoint(), swath_a.startPoint()).empty());
  EXPECT_FALSE(g.shortestPath(swath_a.startPoint(), swath_a.endPoint()).empty());
}

// genRoute has a second, shorter overload. Every call shape that compiled before
// it existed must still compile, pick the same overload and give the same route.
TEST(fields2cover_rp_route_plan_base, genRouteKeepsItsCallShapes) {
  F2CCells cells {F2CCell(F2CLinearRing({
      F2CPoint(0, 0), F2CPoint(60, 0), F2CPoint(60, 40), F2CPoint(0, 40),
      F2CPoint(0, 0)}))};
  F2CSwaths swaths;
  for (int x = 5; x < 60; x += 10) {
    swaths.append(F2CLineString({F2CPoint(x, 1), F2CPoint(x, 39)}), cells, 10);
  }
  F2CSwathsByCells swaths_by_cells;
  swaths_by_cells.emplace_back(swaths);

  f2c::rp::RoutePlannerBase route_planner;
  F2CRoute two_args = route_planner.genRoute(cells, swaths_by_cells);
  F2CRoute five_args =
      route_planner.genRoute(cells, swaths_by_cells, false, 1e-4, true);
  F2CRoute seven_args =
      route_planner.genRoute(cells, swaths_by_cells, false, 1e-4, true, 1, false);

  ASSERT_FALSE(two_args.isEmpty());
  EXPECT_EQ(two_args.length(), five_args.length());
  EXPECT_EQ(two_args.length(), seven_args.length());
  EXPECT_EQ(two_args.asLineString().size(), seven_args.asLineString().size());
}

namespace {

// Field 0..30 x 0..40 with 10 vertical swaths 3 m apart, x = 1.5 .. 28.5.
F2CSwathsByCells parallelSwaths(const F2CCells& cells, int n) {
  F2CSwaths swaths;
  for (int i = 0; i < n; ++i) {
    double x = 1.5 + 3.0 * i;
    swaths.append(F2CLineString({F2CPoint(x, 1), F2CPoint(x, 39)}), cells, 3);
  }
  F2CSwathsByCells swaths_by_cells;
  swaths_by_cells.emplace_back(swaths);
  return swaths_by_cells;
}

// Swaths of the route, in the order they are driven.
F2CSwaths drivenSwaths(const F2CRoute& route) {
  F2CSwaths order;
  for (size_t i = 0; i < route.sizeVectorSwaths(); ++i) {
    order.append(route.getSwaths(i));
  }
  return order;
}

// Narrowest U-turn the route asks for, between consecutive swaths.
double narrowestUTurn(const F2CRoute& route) {
  F2CSwaths order = drivenSwaths(route);
  double narrowest = 1e9;
  for (size_t i = 0; i + 1 < order.size(); ++i) {
    narrowest = std::min(narrowest,
        order.at(i).endPoint().distance(order.at(i + 1).startPoint()));
  }
  return narrowest;
}

}  // namespace

TEST(fields2cover_rp_route_plan_base, minTurnWidthDefaultsToZero) {
  f2c::rp::RoutePlannerBase route_planner;
  EXPECT_EQ(route_planner.getMinTurnWidth(), 0.0);
  route_planner.setMinTurnWidth(6.0);
  EXPECT_EQ(route_planner.getMinTurnWidth(), 6.0);
}

TEST(fields2cover_rp_route_plan_base, minTurnWidthSkipsSwaths) {
  F2CCells cells {F2CCell(F2CLinearRing({
      F2CPoint(0, 0), F2CPoint(30, 0), F2CPoint(30, 40), F2CPoint(0, 40),
      F2CPoint(0, 0)}))};
  F2CSwathsByCells swaths = parallelSwaths(cells, 10);

  f2c::rp::RoutePlannerBase route_planner;
  F2CRoute adjacent = route_planner.genRoute(cells, swaths);
  ASSERT_EQ(drivenSwaths(adjacent).size(), 10);
  // Without a width the optimizer joins neighbours, 3 m apart.
  EXPECT_NEAR(narrowestUTurn(adjacent), 3.0, 1e-6);

  route_planner.setMinTurnWidth(6.0);
  F2CRoute skipping = route_planner.genRoute(cells, swaths);
  ASSERT_EQ(drivenSwaths(skipping).size(), 10);
  // With 6 m, no U-turn joins neighbours: every swath is still covered.
  EXPECT_GE(narrowestUTurn(skipping), 6.0 - 1e-6);
}

TEST(fields2cover_rp_route_plan_base, minTurnWidthWithoutRedirect) {
  F2CCells cells {F2CCell(F2CLinearRing({
      F2CPoint(0, 0), F2CPoint(30, 0), F2CPoint(30, 40), F2CPoint(0, 40),
      F2CPoint(0, 0)}))};
  F2CSwathsByCells swaths = parallelSwaths(cells, 10);
  // Alternate directions, as a boustrophedon field book would give them.
  for (size_t i = 1; i < swaths[0].size(); i += 2) {
    swaths[0].at(i).reverse();
  }

  f2c::rp::RoutePlannerBase route_planner;
  route_planner.setMinTurnWidth(6.0);
  F2CRoute route = route_planner.genRoute(cells, swaths, false, 1e-4, false);
  ASSERT_EQ(drivenSwaths(route).size(), 10);
  EXPECT_GE(narrowestUTurn(route), 6.0 - 1e-6);
}

TEST(fields2cover_rp_route_plan_base, minTurnWidthStillCoversTwoSwaths) {
  F2CCells cells {F2CCell(F2CLinearRing({
      F2CPoint(0, 0), F2CPoint(6, 0), F2CPoint(6, 40), F2CPoint(0, 40),
      F2CPoint(0, 0)}))};
  F2CSwathsByCells swaths = parallelSwaths(cells, 2);

  f2c::rp::RoutePlannerBase route_planner;
  route_planner.setMinTurnWidth(6.0);
  F2CRoute route = route_planner.genRoute(cells, swaths);
  // Only a narrow turn joins them, so it is used rather than dropping one.
  EXPECT_EQ(drivenSwaths(route).size(), 2);
}

// Rows at 45 degrees meet the border and the obstacle at an angle. Skipping
// swaths must not trade the narrow U-turns for sideways steps round a corner,
// which the path can only drive as square corners.
TEST(fields2cover_rp_route_plan_base, minTurnWidthOnSlantedRows) {
  F2CCell field {F2CLinearRing({
      F2CPoint(0, 0), F2CPoint(300, 0), F2CPoint(300, 200), F2CPoint(0, 200),
      F2CPoint(0, 0)})};
  field.addRing(F2CLinearRing({
      F2CPoint(60, 50), F2CPoint(72, 50), F2CPoint(72, 62), F2CPoint(60, 62),
      F2CPoint(60, 50)}));
  field.addRing(F2CLinearRing({
      F2CPoint(220, 60), F2CPoint(235, 60), F2CPoint(235, 70),
      F2CPoint(220, 70), F2CPoint(220, 60)}));
  f2c::hg::ConstHL const_hl;
  F2CCells mainland = const_hl.generateHeadlands(F2CCells(field), 10.0);
  F2CRobot robot(2.0, 3.0);
  robot.setMinTurningRadius(3.0);
  f2c::sg::BruteForce bf;
  F2CSwathsByCells swaths = bf.generateSwaths(M_PI / 4.0, 3.0, mainland);

  f2c::pp::PathPlanning path_planner;
  f2c::pp::DubinsCurves dubins;
  f2c::rp::RoutePlannerBase next_row;
  F2CRoute route_before = next_row.genRoute(mainland, swaths);
  F2CPath before = path_planner.planPath(robot, route_before, dubins);

  f2c::rp::RoutePlannerBase skip_row;
  skip_row.setMinTurnWidth(6.0);
  F2CRoute route_after = skip_row.genRoute(mainland, swaths);
  F2CPath after = path_planner.planPath(robot, route_after, dubins);

  EXPECT_EQ(drivenSwaths(route_after).size(), swaths.sizeTotal());
  EXPECT_LE(after.countSharpTurns(), before.countSharpTurns());
}
