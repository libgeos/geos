//
// Test Suite for geos::noding::snapround::HotPixelIndex

#include <tut/tut.hpp>
#include <geos/geom/CoordinateSequence.h>
#include <geos/noding/snapround/HotPixelIndex.h>

using namespace geos::geom;
using geos::noding::snapround::HotPixelIndex;

namespace tut {

struct test_hotpixelindex_data {};
typedef test_group<test_hotpixelindex_data> group;
typedef group::object object;
group test_hotpixelindex_group("geos::noding::snapround::HotPixelIndex");

// The first point inserted into a shared pixel determines its Z.
template<>
template<>
void object::test<1>()
{
    PrecisionModel pm(1.0);
    const std::vector<Coordinate> points{{0.1, 0.1, 1}, {0.2, 0.2, 2}, {0.3, 0.3, 3}};
    const CoordinateSequence sequence{points[0], points[1], points[2]};

    HotPixelIndex reference(&pm);
    reference.add(points);
    const double z = reference.add(points.front())->getCoordinate().z;

    for (int i = 0; i < 10; ++i) {
        HotPixelIndex fromVector(&pm);
        HotPixelIndex fromSequence(&pm);
        fromVector.add(points);
        fromSequence.add(&sequence);
        ensure_equals(fromVector.add(points.front())->getCoordinate().z, z);
        ensure_equals(fromSequence.add(points.front())->getCoordinate().z, z);
    }
}

} // namespace tut
