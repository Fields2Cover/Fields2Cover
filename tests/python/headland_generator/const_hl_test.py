#==============================================================================
#     Copyright (C) 2021-2024 Wageningen University - All Rights Reserved
#                      Author: Gonzalo Mier
#                         BSD-3 License
#==============================================================================

import pytest
import fields2cover as f2c

def near(a, b):
  assert pytest.approx(a) == pytest.approx(b)

def test_fields2cover_hl_const_gen_emptyArea():
  rand = f2c.Random();
  field = rand.generateRandField(1e3, 5);
  near(field.area(), 1e3);

  hl_gen = f2c.HG_Const_gen();
  no_hl = hl_gen.generateHeadlands(field.getField(), 1e2);
  near(no_hl.area(), 0);

def test_fields2cover_hl_const_gen_borderArea():
  rand = f2c.Random();
  field = rand.generateRandField(1e5, 5);

  hl_gen = f2c.HG_Const_gen();
  no_hl = hl_gen.generateHeadlands(field.getField(), 1.0);

  assert field.area() > 0;
  near(field.area(), 1e5);
  assert (no_hl.area() < 1e5 * 0.99);
  assert (no_hl.area() > 1e5 * 0.9);
  assert (no_hl.area() / field.area() > 0.9);
  assert (no_hl.area() / field.area() < 1.0);

  extra_hl = hl_gen.generateHeadlands(field.getField(), -10.0);
  assert (field.area() < extra_hl.area());



def rect(x0, y0, x1, y1):
  ring = f2c.LinearRing()
  for x, y in [(x0, y0), (x1, y0), (x1, y1), (x0, y1), (x0, y0)]:
    ring.addPoint(x, y)
  return ring

def test_fields2cover_hl_const_gen_obstacleWidth():
  hl_gen = f2c.HG_Const_gen()
  field = f2c.Cells(f2c.Cell(rect(0, 0, 100, 100)))
  field.addRing(0, rect(45, 45, 55, 55))

  mainland = hl_gen.generateHeadlands(field, 10.0, 2.0)
  assert mainland.area() == pytest.approx(80 * 80 - 14 * 14)
  assert mainland.size() == 1

  assert hl_gen.generateHeadlands(field, 4.0, 4.0).area() == \
      pytest.approx(hl_gen.generateHeadlands(field, 4.0).area())
