//
// Test Suite for C-API GEOSClipByRect

#include <tut/tut.hpp>
// geos
#include <geos_c.h>
#include <geos/constants.h>
// std
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

#include "capi_test_utils.h"

namespace tut {
//
// Test Group
//

// Common data used in test cases.
struct test_capigeosclipbyrect_data : public capitest::utility {

    void
    checkClipByRect(
        const char* wktInput,
        double xmin, double ymin,
        double xmax, double ymax,
        const char* wktExpected)
    {
        input_ = fromWKT(wktInput);
        result_ = GEOSClipByRect(input_, xmin, ymin, xmax, ymax);
        expected_ = fromWKT(wktExpected);

        bool equal = GEOSEquals(result_, expected_) == 1;
        if (!equal) {
            wkt_ = GEOSWKTWriter_write(wktw_, expected_);
            std::printf("EXP: %s\n", wkt_);
            GEOSFree(wkt_);
            wkt_ = GEOSWKTWriter_write(wktw_, result_);
            std::printf("OBT: %s\n", wkt_);
        }
        ensure(equal);
    }

    void
    checkClipByRectIdentical(
        const char* wktInput,
        double xmin, double ymin,
        double xmax, double ymax,
        const char* wktExpected)
    {
        auto destroy = [](GEOSGeometry * g) {
            GEOSGeom_destroy(g);
        };
        std::unique_ptr<GEOSGeometry, decltype(destroy)> input(fromWKT(wktInput), destroy);
        std::unique_ptr<GEOSGeometry, decltype(destroy)> result(
            GEOSClipByRect(input.get(), xmin, ymin, xmax, ymax), destroy);
        std::unique_ptr<GEOSGeometry, decltype(destroy)> expected(fromWKT(wktExpected), destroy);

        ensure("GEOSClipByRect returned NULL", result.get() != nullptr);
        bool equal = GEOSEqualsIdentical(result.get(), expected.get()) == 1;
        if(!equal) {
            char* wkt = GEOSWKTWriter_write(wktw_, expected.get());
            std::printf("EXP: %s\n", wkt);
            GEOSFree(wkt);
            wkt = GEOSWKTWriter_write(wktw_, result.get());
            std::printf("OBT: %s\n", wkt);
            GEOSFree(wkt);
        }
        ensure(equal);
    }

    void
    checkClipByRectLineXY(
        const std::vector<std::pair<double, double>>& inputCoords,
        double xmin, double ymin,
        double xmax, double ymax,
        const std::vector<std::pair<double, double>>& expectedCoords)
    {
        auto destroy = [](GEOSGeometry * g) {
            GEOSGeom_destroy(g);
        };
        auto makeLine = [&](const std::vector<std::pair<double, double>>& pts) {
            if(pts.empty()) {
                return std::unique_ptr<GEOSGeometry, decltype(destroy)>(
                    GEOSGeom_createEmptyCollection(GEOS_GEOMETRYCOLLECTION), destroy);
            }
            GEOSCoordSequence* cs = GEOSCoordSeq_create(static_cast<unsigned int>(pts.size()), 2);
            for(std::size_t i = 0; i < pts.size(); ++i) {
                GEOSCoordSeq_setXY(cs, static_cast<unsigned int>(i), pts[i].first, pts[i].second);
            }
            return std::unique_ptr<GEOSGeometry, decltype(destroy)>(GEOSGeom_createLineString(cs), destroy);
        };
        auto input = makeLine(inputCoords);
        auto expected = makeLine(expectedCoords);
        std::unique_ptr<GEOSGeometry, decltype(destroy)> result(
            GEOSClipByRect(input.get(), xmin, ymin, xmax, ymax), destroy);
        ensure("GEOSClipByRect returned NULL", result.get() != nullptr);
        ensure(GEOSEqualsIdentical(result.get(), expected.get()) == 1);
    }

    void
    checkClipByRectLineXYZ(
        const std::vector<std::array<double, 3>>& inputCoords,
        double xmin, double ymin,
        double xmax, double ymax,
        const std::vector<std::array<double, 3>>& expectedCoords)
    {
        auto destroy = [](GEOSGeometry * g) {
            GEOSGeom_destroy(g);
        };
        auto makeLine = [&](const std::vector<std::array<double, 3>>& pts) {
            GEOSCoordSequence* cs = GEOSCoordSeq_create(static_cast<unsigned int>(pts.size()), 3);
            for(std::size_t i = 0; i < pts.size(); ++i) {
                GEOSCoordSeq_setXYZ(cs, static_cast<unsigned int>(i), pts[i][0], pts[i][1], pts[i][2]);
            }
            return std::unique_ptr<GEOSGeometry, decltype(destroy)>(GEOSGeom_createLineString(cs), destroy);
        };
        auto input = makeLine(inputCoords);
        auto expected = makeLine(expectedCoords);
        std::unique_ptr<GEOSGeometry, decltype(destroy)> result(
            GEOSClipByRect(input.get(), xmin, ymin, xmax, ymax), destroy);
        ensure("GEOSClipByRect returned NULL", result.get() != nullptr);
        ensure(GEOSEqualsIdentical(result.get(), expected.get()) == 1);
    }
};

typedef test_group<test_capigeosclipbyrect_data> group;
typedef group::object object;

group test_capigeosclipbyrect_group("capi::GEOSClipByRect");

//
// Test Cases
//

/// Point outside
template<>
template<>
void object::test<1>()
{
    checkClipByRect(
        "POINT(0 0)",
        10, 10, 20, 20,
        "POINT EMPTY"
        );
}

/// Point inside
template<>
template<>
void object::test<2>()
{
    checkClipByRectIdentical(
        "POINT(15 15)",
        10, 10, 20, 20,
        "POINT(15 15)"
        );
}

/// Point on boundary
template<>
template<>
void object::test<3>()
{
    checkClipByRect(
        "POINT(15 10)",
        10, 10, 20, 20,
        "POINT EMPTY"
        );
}

/// Line outside
template<>
template<>
void object::test<4>()
{
    checkClipByRect(
        "LINESTRING(0 0, -5 5)",
        10, 10, 20, 20,
        "LINESTRING EMPTY"
        );
}

/// Line inside
template<>
template<>
void object::test<5>()
{
    checkClipByRectIdentical(
        "LINESTRING(15 15, 16 15)",
        10, 10, 20, 20,
        "LINESTRING(15 15, 16 15)"
        );
}

template<>
template<>
void object::test<6>()
{
    set_test_name("line on two rectangle edges");
    checkClipByRectIdentical(
        "LINESTRING(10 15, 10 10, 15 10)",
        10, 10, 20, 20,
        "LINESTRING(10 15, 10 10, 15 10)"
        );
}

/// Line splitting rectangle
template<>
template<>
void object::test<7>()
{
    checkClipByRectIdentical(
        "LINESTRING(10 5, 25 20)",
        10, 10, 20, 20,
        "LINESTRING (15 10, 20 15)"
        );
}

/// Polygon shell (CCW) fully on rectangle boundary
template<>
template<>
void object::test<8>()
{
    checkClipByRect(
        "POLYGON((10 10, 20 10, 20 20, 10 20, 10 10))",
        10, 10, 20, 20,
        "POLYGON((10 10, 20 10, 20 20, 10 20, 10 10))"
        );
}

/// Polygon shell (CW) fully on rectangle boundary
template<>
template<>
void object::test<9>()
{
    checkClipByRect(
        "POLYGON((10 10, 10 20, 20 20, 20 10, 10 10))",
        10, 10, 20, 20,
        "POLYGON((10 10, 20 10, 20 20, 10 20, 10 10))"
        );
}

/// Polygon hole (CCW) fully on rectangle boundary
template<>
template<>
void object::test<10>()
{
    checkClipByRect(
        "POLYGON((0 0, 0 30, 30 30, 30 0, 0 0),(10 10, 20 10, 20 20, 10 20, 10 10))",
        10, 10, 20, 20,
        "POLYGON EMPTY"
        );
}

/// Polygon hole (CW) fully on rectangle boundary
template<>
template<>
void object::test<11>()
{
    checkClipByRect(
        "POLYGON((0 0, 0 30, 30 30, 30 0, 0 0),(10 10, 10 20, 20 20, 20 10, 10 10))",
        10, 10, 20, 20,
        "POLYGON EMPTY"
        );
}

/// Polygon fully within rectangle
template<>
template<>
void object::test<12>()
{
    const char* wkt = "POLYGON((1 1, 1 30, 30 30, 30 1, 1 1),(10 10, 20 10, 20 20, 10 20, 10 10))";
    checkClipByRectIdentical(
        wkt,
        0, 0, 40, 40,
        wkt);
}

/// Polygon overlapping rectangle
template<>
template<>
void object::test<13>()
{
    checkClipByRectIdentical(
        "POLYGON((0 0, 0 30, 30 30, 30 0, 0 0),(10 10, 20 10, 20 20, 10 20, 10 10))",
        5, 5, 15, 15,
        "POLYGON ((5 5, 5 15, 10 15, 10 10, 15 10, 15 5, 5 5))"
        );
}

/// Clipping invalid polygon
template<>
template<>
void object::test<14>
()
{
    geom1_ = fromWKT("POLYGON((1410 2055, 1410 2056, 1410 2057, 1410 2055))");
    geom2_ = GEOSClipByRect(geom1_, -8, -8, 2056, 2056);
    if (geom2_ != nullptr) {
        wkt_ = GEOSWKTWriter_write(wktw_, geom2_);
        std::printf("OBT: %s\n", wkt_);
    }
    ensure(nullptr == geom2_);
}

// Polygon fully covering rectangle
// https://trac.osgeo.org/postgis/ticket/4904
template<>
template<>
void object::test<15>
()
{
    //  POLYGON((0 0,10 0,10 10,0 10))
    //  Clip by ST_MakeEnvelope(2,2,5,5)
    GEOSCoordSequence *cs = GEOSCoordSeq_create(5, 2);
    GEOSCoordSeq_setXY(cs, 0,  0,  0);
    GEOSCoordSeq_setXY(cs, 1, 10,  0);
    GEOSCoordSeq_setXY(cs, 2, 10, 10);
    GEOSCoordSeq_setXY(cs, 3,  0, 10);
    GEOSCoordSeq_setXY(cs, 4,  0,  0);
    GEOSGeometry *shell = GEOSGeom_createLinearRing(cs); // take ownership of cs
    input_ = GEOSGeom_createPolygon(shell, NULL, 0); // take ownership of shell
    result_ = GEOSClipByRect(input_, 2, 2, 5, 5);
    expected_ = GEOSGeomFromWKT("POLYGON ((2 2, 2 5, 5 5, 5 2, 2 2))");
    ensure_geometry_equals(result_, expected_);
}

/// Empty combinations - always return GEOMETRYCOLLECTION EMPTY
template<>
template<>
void object::test<16>
()
{
    std::vector<const char*> variants{
        "POINT EMPTY",
        "LINESTRING EMPTY",
        "POLYGON EMPTY",
        "MULTIPOINT EMPTY",
        "MULTILINESTRING EMPTY",
        "MULTIPOLYGON EMPTY",
        "GEOMETRYCOLLECTION EMPTY",
        "LINEARRING EMPTY",
    };
    for (const auto& wkt : variants) {
        GEOSGeometry* a = fromWKT(wkt);
        GEOSGeometry* b = GEOSClipByRect(a, 0, 0, 1, 1);
        ensure("GEOS_GEOMETRYCOLLECTION", GEOSGeomTypeId(b) == GEOS_GEOMETRYCOLLECTION);
        GEOSGeom_destroy(a);
        GEOSGeom_destroy(b);
    }
}

template<>
template<>
void object::test<17>()
{
    set_test_name("curved inputs");
    useContext();

    input_ = fromWKT("CIRCULARSTRING (0 0, 1 1, 2 0)");
    ensure(input_ != nullptr);

    result_ = GEOSClipByRect_r(ctxt_, input_, 0, 0, 1, 1);
    ensure(result_ == nullptr);

    GEOSCurveToLineParams_setMaxStepDegrees_r(ctxt_, curveToLineParams_, 1);
    GEOSContext_setCurveToLineParams_r(ctxt_, curveToLineParams_);

    // Input converted to line, output not converted to curve
    result_ = GEOSClipByRect_r(ctxt_, input_, 0, 0, 1, 1);
    ensure(result_);
    ensure_equals(GEOSGeomTypeId_r(ctxt_, result_), GEOS_LINESTRING);
    GEOSGeom_destroy_r(ctxt_, result_);

    // Input converted to line, output converted to curve
    GEOSContext_setLineToCurveParams_r(ctxt_, lineToCurveParams_);
    result_ = GEOSClipByRect_r(ctxt_, input_, 0, 0, 1, 1);
    ensure_equals(GEOSGeomTypeId_r(ctxt_, result_), GEOS_CIRCULARSTRING);
}

/// Point Z inside
template<>
template<>
void object::test<18>()
{
    checkClipByRectIdentical(
        "POINT Z (15 15 100)",
        10, 10, 20, 20,
        "POINT Z (15 15 100)"
        );
}

/// Line Z inside
template<>
template<>
void object::test<19>()
{
    checkClipByRectIdentical(
        "LINESTRING Z (15 15 0, 16 15 100)",
        10, 10, 20, 20,
        "LINESTRING Z (15 15 0, 16 15 100)"
        );
}

/// Line Z splitting rectangle
template<>
template<>
void object::test<20>()
{
    checkClipByRectIdentical(
        "LINESTRING Z (0 15 0, 100 15 100)",
        10, 10, 20, 20,
        "LINESTRING Z (10 15 10, 20 15 20)"
        );
}

/// Polygon Z overlapping rectangle
template<>
template<>
void object::test<21>()
{
    checkClipByRectIdentical(
        "POLYGON Z ((0 0 100, 0 30 100, 30 30 100, 30 0 100, 0 0 100),(10 10 100, 20 10 100, 20 20 100, 10 20 100, 10 10 100))",
        5, 5, 15, 15,
        "POLYGON Z ((5 5 100, 5 15 100, 10 15 100, 10 10 100, 15 10 100, 15 5 100, 5 5 100))"
        );
}

/// Polygon Z enclosing rectangle
template<>
template<>
void object::test<22>()
{
    checkClipByRectIdentical(
        "POLYGON Z ((0 0 100, 0 30 100, 30 30 100, 30 0 100, 0 0 100))",
        5, 5, 15, 15,
        "POLYGON Z ((5 5 100, 5 15 100, 15 15 100, 15 5 100, 5 5 100))"
        );
}

/// Multipoint overlapping
template<>
template<>
void object::test<25>()
{
    checkClipByRectIdentical(
        "MULTIPOINT((1 1),(6 4),(5 4))",
        0, 0, 5, 5,
        "POINT(1 1)"
        );
}


/// Multipoint overlapping
template<>
template<>
void object::test<26>()
{
    checkClipByRectIdentical(
        "MULTIPOINT((1 1),(3 4),(5 4))",
        0, 0, 5, 5,
        "MULTIPOINT((1 1),(3 4))"
        );
}

/// Linestring overlapping
template<>
template<>
void object::test<27>()
{
    checkClipByRectIdentical(
        "LINESTRING(0 0,1 1,3 4,5 4)",
        0, 0, 5, 5,
        "LINESTRING(0 0,1 1,3 4,5 4)"
        );
}

template<>
template<>
void object::test<28>()
{
    set_test_name("invalid clipping rectangle");

    input_ = fromWKT("POLYGON ((10 10, 0 10, 0 0, 10 0, 10 10))");
    ensure("ymax = NaN", GEOSClipByRect(input_, 2, -5, 8, geos::DoubleNotANumber) == nullptr);
    ensure("xmax < xmin",GEOSClipByRect(input_, 2, -5, 1, 10) == nullptr);
}


template<>
template<>
void object::test<29>()
{
    set_test_name("line exits along the boundary (Trac #1056)");
    checkClipByRectIdentical(
        "LINESTRING(0 0, 0 15, 15 15, 1 1)",
        0, 0, 10, 10,
        "MULTILINESTRING((0 0, 0 10), (10 10, 1 1))");
}

template<>
template<>
void object::test<30>()
{
    set_test_name("line enters along the boundary and continues inside");
    checkClipByRectIdentical(
        "LINESTRING Z (0 15 15, 0 5 5, 5 5 5)",
        0, 0, 10, 10,
        "LINESTRING Z (0 10 10, 0 5 5, 5 5 5)");
}

template<>
template<>
void object::test<31>()
{
    set_test_name("segment spans an edge with both endpoints outside");
    checkClipByRectIdentical(
        "LINESTRING(-5 0, 15 0)",
        0, 0, 10, 10,
        "LINESTRING(0 0, 10 0)");
}

template<>
template<>
void object::test<32>()
{
    set_test_name("line only touches the rectangle at a repeated corner");
    checkClipByRectIdentical(
        "LINESTRING(9 11, 10 10, 10 10, 10 20)",
        0, 0, 10, 10,
        "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<33>()
{
    set_test_name("entry rounded onto the top edge");
    checkClipByRectIdentical(
        "LINESTRING(-1 3.0000000000000004, 2 3)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<34>()
{
    set_test_name("exit rounded onto the top edge");
    checkClipByRectIdentical(
        "LINESTRING(2 3, -1 3.0000000000000004)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<35>()
{
    set_test_name("both ends outside and one on the extension of an edge");
    checkClipByRectIdentical(
        "LINESTRING(4 3, -5 3.0000000000000004)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<36>()
{
    set_test_name("entry along the top edge");
    checkClipByRectIdentical(
        "LINESTRING(-1 3, 2 3)",
        1, 1, 3, 3,
        "LINESTRING(1 3, 2 3)");
}

template<>
template<>
void object::test<37>()
{
    set_test_name("a shallow crossing just inside the top edge");
    checkClipByRectIdentical(
        "LINESTRING(-1 2.9999999999999996, 2 3)",
        1, 1, 3, 3,
        "LINESTRING(1 3, 2 3)");
}

template<>
template<>
void object::test<38>()
{
    set_test_name("shallow exterior segments that round onto top edge are rejected or trimmed cleanly");
    // Exact y=3 crossing at x=4 (outside [1,3]x[1,3])
    checkClipByRectIdentical(
        "LINESTRING(-5 3.0000000000000004, 13 2.9999999999999996)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
    checkClipByRectIdentical(
        "LINESTRING(13 2.9999999999999996, -5 3.0000000000000004)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");

    // Exact y=3 crossing at corner x=3 (point contact only)
    checkClipByRectIdentical(
        "LINESTRING(-5 3.0000000000000004, 11 2.9999999999999996)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
    checkClipByRectIdentical(
        "LINESTRING(11 2.9999999999999996, -5 3.0000000000000004)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");

    // Exact y=3 crossing at x=2 -> enters boundary at (2, 3) and exits at (3, 3)
    checkClipByRectIdentical(
        "LINESTRING(-5 3.0000000000000004, 9 2.9999999999999996)",
        1, 1, 3, 3,
        "LINESTRING(2 3, 3 3)");
    checkClipByRectIdentical(
        "LINESTRING(9 2.9999999999999996, -5 3.0000000000000004)",
        1, 1, 3, 3,
        "LINESTRING(3 3, 2 3)");
}

template<>
template<>
void object::test<39>()
{
    set_test_name("boundary line inside MultiLineString within GeometryCollection is retained");
    checkClipByRectIdentical(
        "GEOMETRYCOLLECTION(POINT(5 5), MULTILINESTRING((0 -1, 0 5, 2 5)))",
        0, 0, 10, 10,
        "GEOMETRYCOLLECTION(LINESTRING(0 0, 0 5, 2 5), POINT(5 5))");
}

template<>
template<>
void object::test<40>()
{
    set_test_name("disjoint shallow segments do not manufacture boundary edges");
    checkClipByRectIdentical(
        "LINESTRING(-3e16 3.5, 120000000000000016 1)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
    checkClipByRectIdentical(
        "LINESTRING(120000000000000016 1, -3e16 3.5)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
    checkClipByRectIdentical(
        "LINESTRING(-16 3.000000000000002, 25.8 2.9999999999999973)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
    checkClipByRectIdentical(
        "LINESTRING(25.8 2.9999999999999973, -16 3.000000000000002)",
        1, 1, 3, 3,
        "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<41>()
{
    set_test_name("near-boundary crossings preserve lines and polygon area");
    checkClipByRectIdentical(
        "LINESTRING(4 2, -1e-16 2)",
        0, 0, 3, 3,
        "LINESTRING(3 2, 0 2)");
    checkClipByRectIdentical(
        "LINESTRING(1 2, -1e-16 2)",
        0, 0, 3, 3,
        "LINESTRING(1 2, 0 2)");
    checkClipByRectIdentical(
        "LINESTRING(4 0, -1e-16 0)",
        0, 0, 3, 3,
        "LINESTRING(3 0, 0 0)");
    checkClipByRectIdentical(
        "POLYGON((4 1, -1e-16 1, -1e-16 2, 4 2, 4 1))",
        0, 0, 3, 3,
        "POLYGON((0 1, 0 2, 3 2, 3 1, 0 1))");
    checkClipByRectIdentical(
        "POLYGON((4 1, 4 2, -1e-16 2, -1e-16 1, 4 1))",
        0, 0, 3, 3,
        "POLYGON((0 1, 0 2, 3 2, 3 1, 0 1))");
}

template<>
template<>
void object::test<42>()
{
    set_test_name("axis-aligned segments with extreme coordinates are clipped cleanly");
    checkClipByRectIdentical(
        "LINESTRING(-1e17 2, 2 2)",
        1, 1, 3, 3,
        "LINESTRING(1 2, 2 2)");
    checkClipByRectIdentical(
        "LINESTRING(-1e17 3, 1e17 3)",
        1, 1, 3, 3,
        "LINESTRING(1 3, 3 3)");
    checkClipByRectIdentical(
        "LINESTRING(-1e308 2, 1e308 2)",
        1, 1, 3, 3,
        "LINESTRING(1 2, 3 2)");
    checkClipByRectIdentical(
        "LINESTRING(-1e-320 2, 1e10 2)",
        0, 0, 3, 3,
        "LINESTRING(0 2, 3 2)");
}

template<>
template<>
void object::test<43>()
{
    set_test_name("retaining a boundary entry with NaN Z preserves Z dimensionality");
    checkClipByRectIdentical(
        "GEOMETRYCOLLECTION(POINT(11 11), LINESTRING Z (-5 0 NaN, 5 0 10, 5 5 100))",
        0, 0, 10, 10,
        "LINESTRING Z (0 0 NaN, 5 0 10, 5 5 100)");
    checkClipByRectIdentical(
        "GEOMETRYCOLLECTION(LINESTRING Z (-5 0 NaN, 5 0 10, 5 5 100), POINT(11 11))",
        0, 0, 10, 10,
        "LINESTRING Z (0 0 55, 5 0 10, 5 5 100)");
}

template<>
template<>
void object::test<44>()
{
    set_test_name("Z interpolation near an endpoint avoids cancellation in both directions");
    checkClipByRectIdentical(
        "LINESTRING Z (0 0 9007199254740992, 1 0 0.5)",
        -1, -1, 0.9999999999999999, 1,
        "LINESTRING Z (0 0 9007199254740992, 0.9999999999999999 0 1.5)");
    checkClipByRectIdentical(
        "LINESTRING Z (1 0 0.5, 0 0 9007199254740992)",
        -1, -1, 0.9999999999999999, 1,
        "LINESTRING Z (0.9999999999999999 0 1.5, 0 0 9007199254740992)");
}

template<>
template<>
void object::test<45>()
{
    set_test_name("exact orientation rejects corner-touching and exterior high-cancellation segments");
    checkClipByRectLineXY({{-1.0, -7.0}, {1e17, 7e17}}, 30, 217, 31, 218, {});
    checkClipByRectLineXY({{1e17, 7e17}, {-1.0, -7.0}}, 30, 217, 31, 218, {});
    checkClipByRectLineXY({{-0.9999999999999999, -7.0}, {1e17, 7e17}}, 30, 217, 31, 218, {});
    checkClipByRectLineXY({{1e17, 7e17}, {-0.9999999999999999, -7.0}}, 30, 217, 31, 218, {});
}

template<>
template<>
void object::test<46>()
{
    set_test_name("diagonal crossings with extreme overflow and underflow coordinates are preserved");
    checkClipByRectLineXY({{-1e308, -1e308}, {2.0, 2.0}}, 0, 0, 10, 10, {{0.0, 0.0}, {2.0, 2.0}});
    checkClipByRectLineXY({{2.0, 2.0}, {-1e308, -1e308}}, 0, 0, 10, 10, {{2.0, 2.0}, {0.0, 0.0}});
    checkClipByRectLineXY(
        {{-1e-200, -1e-200}, {2e-200, 2e-200}},
        0, 0, 1e-200, 1e-200,
        {{0.0, 0.0}, {1e-200, 1e-200}});
    checkClipByRectLineXY(
        {{2e-200, 2e-200}, {-1e-200, -1e-200}},
        0, 0, 1e-200, 1e-200,
        {{1e-200, 1e-200}, {0.0, 0.0}});
}

template<>
template<>
void object::test<47>()
{
    set_test_name("correctly rounded interpolation handles cancellation and underflow symmetrically");
    checkClipByRectLineXY({{-1e17, -1e17}, {1e17, 1e17}}, 1, 0, 3, 4, {{1.0, 1.0}, {3.0, 3.0}});
    checkClipByRectLineXY({{1e17, 1e17}, {-1e17, -1e17}}, 1, 0, 3, 4, {{3.0, 3.0}, {1.0, 1.0}});
    checkClipByRectLineXY(
        {{-1.0, -1.0}, {2.0, 1.9999999999999998}},
        0, -1, 1, 0,
        {{0.0, -7.401486830834377e-17}, {7.401486830834378e-17, 0.0}});
    checkClipByRectLineXYZ(
        {{-1.0, 0.0, -1e17}, {1.0, 0.0, 100000000000000016.0}},
        0, 0, 1, 1,
        {{0.0, 0.0, 8.0}, {1.0, 0.0, 100000000000000016.0}});
    checkClipByRectLineXYZ(
        {{1.0, 0.0, 100000000000000016.0}, {-1.0, 0.0, -1e17}},
        0, 0, 1, 1,
        {{1.0, 0.0, 100000000000000016.0}, {0.0, 0.0, 8.0}});
    checkClipByRectLineXYZ(
        {{-1e-200, 0.0, 0.0}, {1e150, 0.0, 1e300}},
        0, 0, 10, 10,
        {{0.0, 0.0, 1e-50}, {10.0, 0.0, 1e151}});
    checkClipByRectLineXYZ(
        {{1e150, 0.0, 1e300}, {-1e-200, 0.0, 0.0}},
        0, 0, 10, 10,
        {{10.0, 0.0, 1e151}, {0.0, 0.0, 1e-50}});
}

template<>
template<>
void object::test<48>()
{
    set_test_name("zero-width rectangle rejects diagonal point contact");
    checkClipByRectLineXY({{-1.0, -1e17}, {1.0, 100000000000000016.0}}, 0, -100, 0, 100, {});
    checkClipByRectLineXY({{1.0, 100000000000000016.0}, {-1.0, -1e17}}, 0, -100, 0, 100, {});
}

template<>
template<>
void object::test<49>()
{
    set_test_name("infinite rectangle bounds clip diagonal segments without throwing");
    const double inf = std::numeric_limits<double>::infinity();
    checkClipByRectLineXY({{-1.0, 1.0}, {1.0, 2.0}}, 0, 0, inf, 3, {{0.0, 1.5}, {1.0, 2.0}});
    checkClipByRectLineXY({{1.0, 2.0}, {-1.0, 1.0}}, 0, 0, inf, 3, {{1.0, 2.0}, {0.0, 1.5}});
    checkClipByRectLineXY({{1.0, -1.0}, {2.0, 1.0}}, 0, 0, 3, inf, {{1.5, 0.0}, {2.0, 1.0}});
    checkClipByRectLineXY({{-1.0, 11.0}, {11.0, -1.0}}, -inf, 0, 10, 10, {{0.0, 10.0}, {10.0, 0.0}});
    checkClipByRectLineXY({{-1.0, 11.0}, {11.0, -1.0}}, 0, 0, inf, inf, {{0.0, 10.0}, {10.0, 0.0}});
}

template<>
template<>
void object::test<50>()
{
    set_test_name("non-finite XY coordinates fail cleanly instead of entering exact arithmetic");
    auto destroy = [](GEOSGeometry * g) {
        GEOSGeom_destroy(g);
    };
    const double inf = std::numeric_limits<double>::infinity();
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::vector<std::vector<std::pair<double, double>>> cases = {
        {{1.0, -1.0}, {inf, 5.0}},
        {{1.0, -1.0}, {-1.0, nan}},
        {{0.0, 1.0}, {0.0, nan}, {0.0, 8.0}},
        {{0.0, -1.0}, {0.0, 2.0}, {0.0, nan}, {0.0, 8.0}},
        {{11.0, 1.0}, {inf, 5.0}},
    };
    for(const auto& pts : cases) {
        GEOSCoordSequence* cs = GEOSCoordSeq_create(static_cast<unsigned int>(pts.size()), 2);
        for(std::size_t i = 0; i < pts.size(); ++i) {
            GEOSCoordSeq_setXY(cs, static_cast<unsigned int>(i), pts[i].first, pts[i].second);
        }
        std::unique_ptr<GEOSGeometry, decltype(destroy)> input(GEOSGeom_createLineString(cs), destroy);
        std::unique_ptr<GEOSGeometry, decltype(destroy)> result(
            GEOSClipByRect(input.get(), 0, 0, 10, 10), destroy);
        ensure("expected NULL for non-finite XY input", result.get() == nullptr);
    }
}

template<>
template<>
void object::test<51>()
{
    set_test_name("underflow to zero preserves sign bit");
    auto destroy = [](GEOSGeometry * g) {
        GEOSGeom_destroy(g);
    };
    const double m = std::numeric_limits<double>::denorm_min();
    GEOSCoordSequence* cs = GEOSCoordSeq_create(2, 2);
    GEOSCoordSeq_setXY(cs, 0, -3.0, -m);
    GEOSCoordSeq_setXY(cs, 1, 1.0, 0.0);
    std::unique_ptr<GEOSGeometry, decltype(destroy)> input(GEOSGeom_createLineString(cs), destroy);
    std::unique_ptr<GEOSGeometry, decltype(destroy)> result(GEOSClipByRect(input.get(), 0, -1, 1, 1), destroy);
    ensure("GEOSClipByRect returned NULL", result.get() != nullptr);
    const GEOSCoordSequence* rcs = GEOSGeom_getCoordSeq(result.get());
    double rx = 0.0;
    double ry = 0.0;
    ensure(GEOSCoordSeq_getXY(rcs, 0, &rx, &ry) == 1);
    ensure_equals(rx, 0.0);
    ensure_equals(ry, 0.0);
    ensure("expected -0.0 on negative underflow", std::signbit(ry));
}

} // namespace tut

