# SPDX-License-Identifier: BSD-3-Clause
import math

import pytest
import fields2cover as f2c


def test_sample_projected_grid(tmp_path):
    # GDAL's ASCII grid driver needs no additional Python dependencies.
    raster = tmp_path / "hill.asc"
    raster.write_text(
        "ncols 2\nnrows 2\nxllcorner 100\nyllcorner 200\n"
        "cellsize 10\nNODATA_value -9999\n3 4\n1 2\n"
    )
    terrain = f2c.Terrain(str(raster))
    sample = terrain.sample(f2c.Point(110, 210))
    assert sample.elevation == pytest.approx(2.5)
    assert sample.dz_dx == pytest.approx(0.1)
    assert sample.dz_dy == pytest.approx(0.2)
    assert sample.longitudinalGrade(math.pi / 2) == pytest.approx(0.2)
    assert sample.crossGrade(math.pi / 2) == pytest.approx(-0.1)
    with pytest.raises(RuntimeError, match="outside"):
        terrain.sample(f2c.Point(90, 210))
