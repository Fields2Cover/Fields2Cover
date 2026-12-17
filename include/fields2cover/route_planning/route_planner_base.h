//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#pragma once
#ifndef FIELDS2COVER_ROUTE_PLANNING_ROUTE_PLANNING_BASE_H_
#define FIELDS2COVER_ROUTE_PLANNING_ROUTE_PLANNING_BASE_H_

#include <vector>
#include <map>
#include <optional>
#include <limits>
#include <utility>
#include "fields2cover/types.h"
#include "fields2cover/objectives/rp_obj/rp_objective.h"
#include "fields2cover/objectives/rp_obj/direct_dist_path_obj.h"
#include "fields2cover/route_planning/route_generator_base.h"
#include "fields2cover/route_planning/single_cell_swaths_order_base.h"

namespace f2c::rp {

class RoutePlannerBase : public RouteGeneratorBase {
 public:
  /// Generate route to cover the swaths on a field.
  ///   If two consecutive swaths are far away,
  ///   the route connects both through the headland.
  ///
  /// @param cells Headland swath rings used to travel through the headlands
  /// @param swaths_by_cells Swaths to be covered.
  /// @param show_log Show log from the optimizer
  /// @param d_tol Tolerance distance to consider if two points are the same.
  /// @param redirect_swaths Whether to allow redirecting swaths
  /// @param time_limit_seconds Maximum time to spend on optimization
  /// @param search_for_optimum If true, uses guided local search which may take longer
  ///        but can find more optimal solutions. If false, uses automatic search which is faster
  ///        but may find less optimal solutions.
  /// @return Route that covers all the swaths
  virtual F2CRoute genRoute(
      const F2CCells& cells, const F2CSwathsByCells& swaths_by_cells,
      bool show_log = false, double d_tol = 1e-4, bool redirect_swaths = true,
      long int time_limit_seconds = 1, bool search_for_optimum = false);

  /// Generate route to cover the swaths on a field, with the optimizer
  ///   settings left at their defaults.
  ///
  /// This is the common interface every route generator answers. The overload
  /// above stays the way to reach the optimizer settings.
  ///
  /// @param cells Headland swath rings used to travel through the headlands
  /// @param swaths_by_cells Swaths to be covered.
  /// @param d_tol Tolerance distance to consider if two points are the same.
  /// @return Route that covers all the swaths
  F2CRoute genRoute(
      const F2CCells& cells, const F2CSwathsByCells& swaths_by_cells,
      double d_tol = 1e-4) const override;

  /// Set the start and the end of the route.
  void setStartAndEndPoint(const F2CPoint& p);

  /// Set the narrowest U-turn the vehicle can drive between two swaths.
  ///
  /// A U-turn joins two swaths that run in opposite directions. When the
  /// ends it joins are closer than \a width, the vehicle cannot drive it as
  /// a simple turn: a forward-only vehicle with turning radius R needs about
  /// 2R, and a narrower turn loops out further into the headland or into an
  /// obstacle. A short link that keeps the heading cannot be driven either
  /// when it steps sideways with too little room ahead for an S-curve of
  /// radius width / 2, or when its headland path is a detour: it goes round
  /// a corner of the field or of an obstacle and the path is left with a
  /// square corner there. These links get a large extra cost, so the
  /// optimizer skips swaths when it can and only uses them when nothing else
  /// covers the field. Links that carry straight on are not affected. The
  /// route itself keeps the real connections. Zero, the default, disables
  /// the penalty.
  ///
  /// Meant for forward-only turning (e.g. Dubins). A vehicle that can
  /// reverse (e.g. Reeds-Shepp) turns between adjacent swaths in less room
  /// than a skipped-swath half circle needs, so leave it at zero there.
  ///
  /// @param width Narrowest U-turn width, e.g. 2 * min turning radius.
  void setMinTurnWidth(double width);

  /// Narrowest U-turn width set by setMinTurnWidth. Zero if not set.
  double getMinTurnWidth() const;

  /// Create graph to compute the shortest path between two points
  ///   in the headlands.
  ///
  /// @param cells Headland swath rings used to travel through the headlands
  /// @param swaths_by_cells Swaths to be covered.
  /// @param d_tol Tolerance distance to consider if two points are the same.
  virtual F2CGraph2D createShortestGraph(
      const F2CCells& cells, const F2CSwathsByCells& swaths_by_cells,
      double d_tol) const;

  /// Create graph to compute the cost of covering the swaths in a given order.
  ///
  /// @param cells Headland swath rings used to travel through the headlands
  /// @param swaths_by_cells Swaths to be covered.
  /// @param shortest_graph Graph to compute the shortest path
  ///          between two nodes.
  /// @param d_tol Tolerance distance to consider if two points are the same.
  virtual F2CGraph2D createCoverageGraph(
      const F2CCells& cells, const F2CSwathsByCells& swaths_by_cells,
      F2CGraph2D& shortest_graph,
      double d_tol, bool redirect_swaths = true) const;


  virtual ~RoutePlannerBase() = default;

  /// Use the optimizer to generate the index of the points of the best
  ///   coverage route.
  /// @param cov_graph Graph representing the coverage problem
  /// @param show_log Whether to show optimization logs
  /// @param time_limit_seconds Maximum time to spend on optimization
  /// @param use_guided_local_search If true, uses guided local search which may take longer
  ///        but can find more optimal solutions. If false, uses automatic search which is faster
  ///        but may find less optimal solutions.
  virtual std::vector<long long int> computeBestRoute(
      const F2CGraph2D& cov_graph, bool show_log, long int time_limit_seconds,
      bool use_guided_local_search = true) const;

  /// Tranform index of points to an actual Route.
  virtual F2CRoute transformSolutionToRoute(
      const std::vector<long long int>& route_ids,
      const F2CSwathsByCells& swaths_by_cells,
      const F2CGraph2D& coverage_graph,
      F2CGraph2D& shortest_graph) const;

 protected:
  std::optional<F2CPoint> r_start_end;
  double min_turn_width_ {0.0};

 private:
  /// Shared body of both genRoute overloads.
  F2CRoute genRouteImpl(
      const F2CCells& cells, const F2CSwathsByCells& swaths_by_cells,
      bool show_log, double d_tol, bool redirect_swaths,
      long int time_limit_seconds, bool search_for_optimum) const;
};



}  // namespace f2c::rp

#endif  // FIELDS2COVER_ROUTE_PLANNING_ROUTE_PLANNING_BASE_H_

