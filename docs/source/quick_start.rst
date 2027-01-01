Quick Start
===========

This page takes you from an installed library to a complete coverage path in
a few lines. If you haven't installed Fields2Cover yet, start with the
:doc:`installation guide <installation>`.

The high-level functions ``planCovRoute`` and ``planCovPath`` run the whole
pipeline — headland generation, swath generation, route planning and path
planning — with sensible defaults. The :doc:`tutorials <tutorials>` show how
to run each module separately and swap the algorithms.

The example field ``test1.xml`` is in the `data folder
<https://github.com/Fields2Cover/Fields2Cover/tree/main/data>`__ of the
repository.

.. tabs:: lang

    .. code-tab:: cpp
        :caption: C++

        #include "fields2cover.h"

        int main() {
          F2CField field = f2c::Parser::importFieldGml("data/test1.xml");
          F2CRobot robot(2.0, 6.0, 0.5, 0.2);

          F2CPath path = f2c::planCovPath(robot, field, false);

          f2c::Visualizer::figure();
          f2c::Visualizer::plot(field.getCellsAbsPosition());
          f2c::Visualizer::plot(path);
          f2c::Visualizer::show();
          return 0;
        }

    .. code-tab:: python
        :caption: Python

        import fields2cover as f2c

        field = f2c.Parser().importFieldGml("data/test1.xml")
        robot = f2c.Robot(2.0, 6.0, 0.5, 0.2)

        path = f2c.planCovPath(robot, field, False)

        f2c.Visualizer.figure()
        f2c.Visualizer.plot(field.getCellsAbsPosition())
        f2c.Visualizer.plot(path)
        f2c.Visualizer.show()

The ``F2CRobot`` here is 2 m wide and covers a 6 m wide swath, with a maximum
curvature of 0.5 m⁻¹ and a maximum curvature change of 0.2 m⁻². The result is
a path that covers the whole field:

.. image:: ../figures/Tutorial_8_1_UTM.png
   :align: center
   :width: 400px

To compile the C++ example, link against Fields2Cover in your
``CMakeLists.txt``:

.. code-block:: cmake

   find_package(Fields2Cover REQUIRED)
   target_link_libraries(<your_target> Fields2Cover)

Compare slopes along and across a pass
--------------------------------------

Use a digital elevation model (DEM) in the same projected coordinate
system as your field. The first band must give elevations in the same
units as the horizontal coordinates after applying its scale and offset.
For example, a field in UTM zone 31 north needs the corresponding UTM
raster, with elevations in metres.

This example uses the geographic field imported above. It measures
the grade in two directions at a single point. A point from
the field's local geometry has the reference point subtracted, so add it
back before sampling. Skip that addition for absolute map coordinates.

.. tabs:: lang

    .. code-tab:: cpp
        :caption: C++

        f2c::Transform::transformToUTM(field);
        f2c::Terrain terrain("elevation.tif");
        F2CPoint point(10, 20);  // local coordinates in the projected field
        auto sample = terrain.sample(point + field.getRefPoint());
        double along = sample.longitudinalGrade(0.0);
        double across = sample.crossGrade(0.0);

    .. code-tab:: python
        :caption: Python

        f2c.Transform.transformToUTM(field)
        terrain = f2c.Terrain("elevation.tif")
        point = f2c.Point(10, 20)
        sample = terrain.sample(point + field.getRefPoint())
        along = sample.longitudinalGrade(0.0)
        across = sample.crossGrade(0.0)

Headings are radians counterclockwise from the positive X axis.
A longitudinal grade of 0.05 means a 5% rise in the heading direction.
A positive cross grade means the ground rises to the left. To compare
passes, sample along each segment at regular intervals. A long straight
pass may have only two stored points.

The sampler interpolates between four pixel centres and differentiates
that surface. At an interior pixel centre it uses the cell extending
towards increasing row and column indices. It raises an exception beyond
the outer centres or if any of the four heights is missing. Use a separate
terrain instance per thread. Sampling does not alter the planned route.
