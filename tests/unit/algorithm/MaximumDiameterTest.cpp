// Tests for geos::algorithm::MinimumBoundingCircle::getMaximumDiameter

#include <tut/tut.hpp>
#include <geos/algorithm/MinimumBoundingCircle.h>
#include <geos/io/WKTReader.h>
#include <utility.h>

namespace tut {

struct test_maximumdiameter_data {
    geos::io::WKTReader reader;

    void check(const std::string& wkt, const std::string& expected)
    {
        auto input = reader.read(wkt);
        geos::algorithm::MinimumBoundingCircle mbc(input.get());
        auto diameter = mbc.getMaximumDiameter();
        ensure_equals_geometry(diameter.get(), expected);
    }
};

typedef test_group<test_maximumdiameter_data> group;
typedef group::object object;

group test_maximumdiameter_group("geos::algorithm::MaximumDiameter");

template<>
template<>
void object::test<1>()
{
    set_test_name("Degenerate hulls");
    check("MULTIPOINT EMPTY", "LINESTRING EMPTY");
    check("CIRCULARSTRING EMPTY", "LINESTRING EMPTY");
    check("GEOMETRYCOLLECTION (POINT (1 2), CIRCULARSTRING EMPTY)", "POINT (1 2)");
    check("MULTIPOINT ((1 2), (1 2))", "POINT (1 2)");
    check("LINESTRING (1 2, 1 6, 1 4)", "LINESTRING (1 2, 1 6)");
}

template<>
template<>
void object::test<2>()
{
    set_test_name("One endpoint is inside the bounding circle");
    check("MULTIPOINT ((0 5), (-4 -3), (4 -3), (0 -4))", "LINESTRING (0 5, 0 -4)");
}

template<>
template<>
void object::test<3>()
{
    set_test_name("Both endpoints are inside the bounding circle");
    // The circle is centred at the origin with radius 25.
    check("POLYGON ((0 25, 5 24, 10 21, 17 15, 22 8, 23 5, 24 0, 20 -15, 10 -16, "
          "-10 -16, -20 -15, -24 0, -23 5, -22 8, -17 15, -10 21, -5 24, 0 25))",
          "LINESTRING (-24 0, 24 0)");
}

} // namespace tut
