//=============================================================================
//    Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
//                     Author: Gonzalo Mier
//                        BSD-3 License
//=============================================================================

#pragma once
#ifndef FIELDS2COVER_PATH_PLANNING_PATH_PLANNING_H_
#define FIELDS2COVER_PATH_PLANNING_PATH_PLANNING_H_

#include <utility>
#include <vector>
#include "fields2cover/types.h"
#include "fields2cover/path_planning/turning_base.h"

namespace f2c::pp {

/// Path planning class to connect a path using a TurningBase class method
class PathPlanning {
 public:
  /// Compute the coverage path using a route as a reference.
  static F2CPath planPath(const F2CRobot& robot, const F2CRoute& route,
      TurningBase& turn);

  /// Compute path that covers the swaths in order,
  /// using a path planner to connect swaths.
  static F2CPath planPath(const F2CRobot& robot, const F2CSwaths& swaths,
      TurningBase& turn);

  /// Compute path that goes from the end of the last swath in a F2CSwaths
  /// to the beginning of the first one in another F2CSwaths.
  static F2CPath planPathForConnection(const F2CRobot& robot,
      const F2CSwaths& s1, const F2CMultiPoint& mp, const F2CSwaths& s2,
      TurningBase& turn);

  /// Compute path that connects two points with angles and visit middle points.
  static F2CPath planPathForConnection(const F2CRobot& robot,
      const F2CPoint& p1, double ang1,
      const F2CMultiPoint& mp,
      const F2CPoint& p2, double ang2,
      TurningBase& turn);

  /// Radius swept by a turn with continuous curvature. Wider than the minimum
  /// turning radius, as the clothoid ramps spend part of the deflection.
  static double getSmoothTurningRadius(const F2CRobot& robot);

  /// Indices of the states of a path that lie outside an area: beyond its
  /// border or inside one of its holes (obstacles). States on the border
  /// count as inside.
  ///
  /// Turns are built from start/end poses only, so a turn can swing out of
  /// the headland or through an obstacle. Use this to detect those cases.
  ///
  /// A turn can also stay inside the field and still cross the mainland,
  /// e.g. ground of another cell that is not covered yet. To catch that,
  /// pass the field minus the mainland and ignore the SWATH states, which lie
  /// on the mainland by design.
  ///
  /// @param path Path to check.
  /// @param area Area the path should stay in, e.g. the field with the
  ///     obstacles as holes.
  /// @return Indices into path.getStates(), in increasing order. Empty if
  ///     the whole path is inside the area.
  static std::vector<size_t> findStatesOutside(const F2CPath& path,
      const F2CCells& area);
};

}  // namespace f2c::pp

#endif  // FIELDS2COVER_PATH_PLANNING_PATH_PLANNING_H_
