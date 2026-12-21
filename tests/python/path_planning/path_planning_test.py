#==============================================================================
#     Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
#                      Author: Gonzalo Mier
#                         BSD-3 License
#==============================================================================

import pytest
import math
import fields2cover as f2c

def near(a, b, error = 1e-7):
  assert abs(a - b) < error


def test_fields2cover_pp_pp_turnDist():
  path1 = f2c.LineString();
  path2 = f2c.LineString();
  path3 = f2c.LineString();
  path1.addPoint( 0.0, 0.0);
  path1.addPoint( 0.0, 1.0);
  path2.addPoint( 3.0, 1.0);
  path2.addPoint( 3.0, 0.0);
  swath1 = f2c.Swath(path1);
  swath2 = f2c.Swath(path2);
  swaths = f2c.Swaths();
  [swaths.push_back(i) for i in [swath1, swath2]]

  robot = f2c.Robot();
  robot.setMaxCurv(1.0/1.5);
  path_planner = f2c.PP_PathPlanning();
  dubins = f2c.PP_DubinsCurves();

  path = path_planner.planPath(robot,swaths, dubins);
  # Precision is quite low so this is just checking a prediction is done
  near(path.length(), 2 + 1.5 * math.pi, 0.1);


def test_fields2cover_pp_pp_findStatesOutside():
  # Dubins U-turn of radius 5 between swaths 10 m apart: a semicircle
  # centred at (15, 22) that peaks at (15, 27).
  line1 = f2c.LineString()
  line1.addPoint(10.0, 2.0)
  line1.addPoint(10.0, 22.0)
  line2 = f2c.LineString()
  line2.addPoint(20.0, 22.0)
  line2.addPoint(20.0, 2.0)
  swaths = f2c.Swaths()
  [swaths.push_back(f2c.Swath(line)) for line in [line1, line2]]
  robot = f2c.Robot(2.1, 2.5)
  robot.setMinTurningRadius(5.0)
  path_planner = f2c.PP_PathPlanning()
  path = path_planner.planPath(robot, swaths, f2c.PP_DubinsCurves())

  border = f2c.LinearRing()
  [border.addPoint(x, y) for x, y in [(0, 0), (30, 0), (30, 30), (0, 30), (0, 0)]]
  obstacle = f2c.LinearRing()
  [obstacle.addPoint(x, y) for x, y in [(13, 25), (17, 25), (17, 28), (13, 28), (13, 25)]]

  field = f2c.Cells(f2c.Cell(border))
  assert len(path_planner.findStatesOutside(path, field)) == 0

  field.addRing(0, obstacle)
  outside = path_planner.findStatesOutside(path, field)
  assert 0 < len(outside) < path.size()
  for i in outside:
    assert path.getState(i).point.getY() > 25.0 - 1e-6

def test_fields2cover_pp_pp_findStatesOutsideFieldMinusMainland():
  # The same U-turn, peaking at (15, 27), with a block of crop in the
  # headland where it peaks: inside the field, but on the mainland.
  line1 = f2c.LineString()
  line1.addPoint(10.0, 2.0)
  line1.addPoint(10.0, 22.0)
  line2 = f2c.LineString()
  line2.addPoint(20.0, 22.0)
  line2.addPoint(20.0, 2.0)
  swaths = f2c.Swaths()
  [swaths.push_back(f2c.Swath(line)) for line in [line1, line2]]
  robot = f2c.Robot(2.1, 2.5)
  robot.setMinTurningRadius(5.0)
  path_planner = f2c.PP_PathPlanning()
  path = path_planner.planPath(robot, swaths, f2c.PP_DubinsCurves())

  def cells(points):
    ring = f2c.LinearRing()
    [ring.addPoint(x, y) for x, y in points + [points[0]]]
    return f2c.Cells(f2c.Cell(ring))
  field = cells([(0, 0), (30, 0), (30, 30), (0, 30)])
  mainland = cells([(0, 0), (30, 0), (30, 22), (0, 22)]).unionOp(
      cells([(12, 24), (18, 24), (18, 30), (12, 30)]))

  assert len(path_planner.findStatesOutside(path, field)) == 0
  outside = path_planner.findStatesOutside(path, field.difference(mainland))
  turn_on_crop = [i for i in outside
                  if path.getState(i).type != f2c.PathSectionType_SWATH]
  assert len(turn_on_crop) > 0
  for i in turn_on_crop:
    p = path.getState(i).point
    assert p.getY() > 24.0 - 1e-6
    assert 12.0 - 1e-6 < p.getX() < 18.0 + 1e-6
