# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- `RoutePlannerBase::setMinTurnWidth`, the narrowest U-turn the vehicle can drive. The optimizer joins neighbouring swaths because that is the shortest link, but swaths closer than twice the turning radius cannot be joined by a simple forward turn: the turn loops out into the headland or into an obstacle. Such U-turns now get a large extra cost, so the route skips swaths when it can. So do short links that keep the heading but step sideways with no room for an S-curve, or whose headland path is a detour: on rows that meet the border at an angle they go round a corner of the field or of an obstacle, where the path would be left with a square corner. Zero, the default, keeps the previous behaviour.
- `Path::countSharpTurns` and `Path::maxHeadingJump`, which report the corners a path turns through on the spot. `PathPlanning` leaves a corner square when no turn fits there and reports nothing, so a path can look complete and not be drivable.
- `f2c::decomp::simplifyForDecomposition`, which drops border detail below a share of the robot's coverage width before a field is decomposed. A decomposition splits a field wherever its border turns back on itself, and a digitised border does that on details of a few centimetres: the field comes back cut into pieces that exist only in the survey, each paying for a headland it does not need. Over 305 real fields and two robots this returns 30% fewer cells while the area moves by less than a tenth of a percent, and every arm of a five-way headland comparison gains from it. The result is not clipped to the input -- simplifying moves the border both ways -- so it takes ground already inside the field, not the raw boundary.
- `SingleCellSwathsOrderBase::setStartAndEndPoint`, so BOUSTROPHEDON, SNAKE, SPIRAL and CUSTOM can start where the machine actually stands. The route begins at the cell nearest that point and returns to it, the same contract `RoutePlannerBase` already offered.
- `SingleCellSwathsOrderBase::genRoute`, which gives BOUSTROPHEDON, SNAKE, SPIRAL and CUSTOM a route whose connections are driven through the headland. `genSortedSwaths` is unchanged and still returns the bare order; a bare order ignores the boundary, so a snake or spiral skip cuts over covered ground on a field that is not convex.
- `SingleCellSwathsOrderBase::genSortedSwaths` overload taking `F2CSwathsByCells`, which orders each cell on its own so a pattern never runs across cells.
- `f2c::rp::RouteGeneratorBase`, the common interface of both route planner families. BOUSTROPHEDON, SNAKE, SPIRAL, CUSTOM and the TSP planner all answer `genRoute(cells, swaths_by_cells, d_tol)`, so a caller can hold any of them behind one type instead of branching on the mode. `RoutePlannerBase` keeps its existing `genRoute` overload, which is still the way to reach the optimizer settings.
- `Transform::transformToFieldCRS` for a `Point` and a `LineString`, the inverse of `transformToPrevCRS`. Data that arrives next to a field, such as a start pose or a set of crop rows, comes in the field's original CRS, while the field itself works in its own CRS with the reference point taken out. There was no way back in: a caller had to convert and subtract the reference point by hand. On a field that was never transformed, only the reference point is taken out.

### Fixed
- `SnakeOrder` no longer reads past the end of a cell with fewer than two swaths. With one swath the reverse started one past the end, and with none the loop bound wrapped around; since the orderers sort each cell on its own, a single-swath cell was enough to crash it.
-  Moving out of an `F2CPoint` left it without a buffer, and assigning to it afterwards crashed. `std::swap` does exactly that, so `std::reverse`, `std::sort` and `std::rotate` on a `vector<F2CPoint>` ended in a segmentation fault. A moved-from point now keeps an empty buffer of its own.
- `Point::intersectionOfLines` no longer sends the result arbitrarily far away for two lines a fraction of a degree apart. The parallel check compared the determinant to exactly 0, but two real-world collinear borders -- a redundant vertex on an otherwise straight, digitized field edge -- produce a determinant that is 0 only up to rounding, dividing by which is what actually blew up.
- `ReqHL::generateHeadlands` no longer collapses a mainland to nearly nothing on a heavily digitized border. Offsetting hundreds of segments by widely different amounts crosses the resulting ring many times over; cleaning that up fell to `LinearRing::filterSelfIntersections`, which resolves one crossing at a time and drops every point between the two segments involved -- most of a real border, if that crossing is a distant one. The exterior ring's offset is now cleaned up with a GEOS buffer instead, which can also come back as more than one mainland cell where the ring legitimately splits.
- `LinearRing::getParallelLine` no longer sends a corner's offset vertex arbitrarily far from the polygon when its two sides need very different offset distances. The plain line-line miter join has no limit on how far the intersection can land as the corner sharpens; past 4 times the larger of the two offsets it now bevels (the two offset segment endpoints, joined directly) instead of following the miter out. On real fields this let `ReqHL`'s mainland reach up to 273 m outside the field it came from, occasionally taking a coverage swath with it.
- `SingleCellSwathsOrderBase::genRoute` drove the cells in the order the decomposition happened to produce them, and always entered each one from the same end. That order carries no geometric meaning, so the route crossed the field to reach a cell it could have taken on the way, and entered cells against the direction it arrived from. Cells are now ordered by what it costs to reach them -- distance measured through the headland graph, plus the turn needed to leave one cell and line up on the next -- and a cell is driven in reverse when its far end is the nearer one. A single cell has no order to choose and is untouched.
- `F2CSwathsByCells::flatten` gave every cell's swaths the ids they had inside that cell, so the ids repeated across cells. `F2CSwaths::sort` orders on the id alone, so ordering a flattened multi-cell set interleaved the cells instead of covering them one after another. Flattened swaths are now numbered from 0.
- `f2c::rp::CustomOrder` accepted an order with duplicate or out-of-range values and only reported it when the order was used. It is now checked when it is set, and the order must be a permutation of `0..n-1`.
- `F2CGraph2D::getNodes` handed its nodes back in the order an `unordered_map` happened to hold them. That is not the order the node ids were handed out in, and it is not the same order on another build, yet the ids `getEdges` reports index exactly that vector -- so a caller resolving an edge through it joined the wrong pair of points, silently, and differently on another machine. The nodes now come back in id order, so `getNodes()[i]` is `indexToNode(i)`.

## [2.1.1] - 2026-09-21

### Fixed
- Install the Python bindings relative to `CMAKE_INSTALL_PREFIX`, so ROS RPM packages keep them under `/opt/ros/<distro>` instead of leaving unpackaged files in `/usr/lib64/pythonX.Y/site-packages`.

## [2.1.0] - 2026-09-03

### Added
- `f2c::hg::ReqHL`, a headland generator that sizes each border on its own: a border the swaths run along is only entered, while a border they end on takes a whole turn. The difference is left to the mainland instead of being given up on every border.
- `HeadlandGeneratorBase::generateHeadlands` overloads taking a robot and the track angles, and `maxHLWidthRequired`.
- `F2CLinearRing::getParallelLine`, `bufferOutwards`, `bufferInwards`, `filterSelfIntersections`, `removePoint`, `getSegment`, `getLastSegment`, `segmentLength` and `segmentAng`, to offset each segment of a ring by its own distance.
- `Geometry::contains`, the other side of `Geometry::within`.
- `f2c::hg::CorridorHL`, a headland generator that opens a corridor where cells border each other instead of shrinking every border. Only the part of an edge a neighbour actually touches is cut, and the corridor comes out of the smaller cell so the larger neighbour keeps its shape; cells of the same size split it evenly. Edges facing the outer boundary or a void are left untouched.
- `f2c::hg::CorridorHL::corridorShares`, the rule that generator applies, on its own: for each pair of cells that share a border it reports the two perimeters, whether they count as the same size, how much of the corridor each cell gives, and the border they share.
- `f2c::hg::CorridorShareMode`, to split every corridor evenly (`SYMMETRIC`) instead of giving it all to the smaller cell (`ASYMMETRIC`, the default). `CorridorHL::corridorShares` takes it as an argument, and `CorridorHL::setShareMode`/`getShareMode` set the mode `generateHeadlands` applies.
- Python module is built as a proper package with scikit-build-core (`pip install .`); version is taken from `CMakeLists.txt` and exposed as `fields2cover.__version__`.
- Source distribution published to PyPI (`pip install fields2cover`).

### Fixed
- `f2c::hg::CorridorHL` no longer opens a corridor where two cells only meet at a corner. The neighbour is buffered by a tolerance to find the shared border, which turned a single shared point into a few millimetres of "border" on every edge reaching it; in a field of cells meeting at one point that carved a disc out of the middle and made every slice a neighbour of every other.
- `Cells::splitByLine` no longer throws `std::invalid_argument` when a split leaves a piece touching itself at a single point. Reinflating each split piece went through `Cell::buffer`, which only accepts a single polygon back; a positive buffer on a pinched piece can separate it into two. A `MultiLineString` split also no longer silently keeps only the first line's cut: reinflating after every individual line let GEOS collapse the next cut into a no-op, so every line is now buffered and cut in one pass instead of one after another.
- `F2CCells::getCellBorder`, `getInteriorRing` and `addRing` no longer segfault on an empty polygon or an out-of-range index; they throw `std::out_of_range` like `getGeometry` does.
- `NSwathModified::computeCost` read the wrong neighbouring point for the first edge: `(i - 1) % ring.size()` wraps a `size_t` to `SIZE_MAX % n`, which is not the previous vertex. The cost of a polygon now no longer depends on which vertex its ring starts from.
- `generateBestSwaths` no longer returns an angle that covers nothing. The objectives estimate the cost from the cell border alone, so a cell with a hairline spur could score best on an angle producing no swath at all and was silently left uncovered.

### Changed
- `CorridorHL`'s tolerances (the neighbour-buffer, spur, same-size and minimum-border thresholds) are private member variables instead of constants hidden in the .cpp file, visible directly on the class in the header.
- The decomposition tutorial carves a corridor between cells instead of running the headland generator a second time, which also shrank the outer boundary.
- `cmake --install` places the python module in the interpreter's site-packages instead of calling `setup.py install`.
- Building the python module requires CMake >= 3.18 and Python >= 3.9.

## [2.0.0] - 07-02-2024

- Route planner travelling through the headlands

## [1.3.0] - 21-04-2023

- Add decomposition algorithms: trapezoidal, boustrophedon
  


## [1.2.0] - 17-10-2022
### Added
- Tests to do cover < 90% functions

### Changes
- SG use the objective function as a parameter instead of a template.
- RP do not save the swaths and modify them using the functions provided
- PP do not save the robot and use the robot params with a param on the function.

### Changes
- Objectives are split for each of the modules.
- Global objective renamed to SG objective.
- Path objective renamed to RP objective.

### Added
- PP objective
- HL objective




## [1.1.0]
### Added
- On HL module: constant headland algorithm.
- On SG module: brute force algorithm.
- On RP module: Boustrophedon, custom, snake and spiral.
- On PP module: Dubins and Reeds-Sheep with/without continuous curvature.
- Objective functions are split between global and path cost functions.













