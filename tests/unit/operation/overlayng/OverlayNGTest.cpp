//
// Test Suite for geos::operation::overlayng::OverlayNG class.

#include <tut/tut.hpp>
#include <utility.h>

// geos
#include <geos/operation/overlayng/OverlayNG.h>

// std
#include <memory>
#include <utility>

using namespace geos::geom;
using namespace geos::operation::overlayng;
using namespace geos::noding;
using geos::io::WKTReader;
using geos::io::WKTWriter;

namespace tut {
//
// Test Group
//

// Common data used by all tests
struct test_overlayng_data {

    WKTReader r;
    WKTWriter w;
    double tol{0.0};

    void
    setEqualityTolerance(double d)
    {
        tol = d;
    }

    void
    testOverlay(const std::string& a, const std::string& b, const std::string& expected, int opCode, double scaleFactor)
    {
        std::unique_ptr<PrecisionModel> pm;
        if (scaleFactor > 0)
            pm.reset(new PrecisionModel(scaleFactor));
        else
            pm.reset(new PrecisionModel());

        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        std::unique_ptr<Geometry> geom_expected = r.read(expected);


        auto geom_result = OverlayNG::overlay(geom_a.get(), geom_b.get(), opCode, pm.get());

        //std::string wkt_result = w.write(geom_result.get());
        //std::cout << std::endl << wkt_result << std::endl;
        ensure_equals_geometry_xyzm(geom_result.get(), geom_expected.get(), tol);
    }

    void
    testOverlayExact(const std::string& a, const std::string& b, const std::string& expected, int opCode, double scaleFactor)
    {
        std::unique_ptr<PrecisionModel> pm;
        if (scaleFactor > 0)
            pm.reset(new PrecisionModel(scaleFactor));
        else
            pm.reset(new PrecisionModel());

        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        std::unique_ptr<Geometry> geom_expected = r.read(expected);
        std::unique_ptr<Geometry> geom_result = OverlayNG::overlay(geom_a.get(), geom_b.get(), opCode, pm.get());
        // std::string wkt_result = w.write(geom_result.get());
        // std::cout << std::endl << wkt_result << std::endl;
        ensure_equals_exact_geometry(geom_expected.get(), geom_result.get(), tol);
    }

    void
    testOverlayNoOpt(const std::string& a, const std::string& b, const std::string& expected, int opCode, double scaleFactor)
    {
        PrecisionModel pm(scaleFactor);
        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        std::unique_ptr<Geometry> geom_expected = r.read(expected);
        OverlayNG ov(geom_a.get(), geom_b.get(), &pm, opCode);
        ov.setOptimized(true);
        std::unique_ptr<Geometry> geom_result = ov.getResult();
        ensure_equals_geometry(geom_expected.get(), geom_result.get());
    }

};

typedef test_group<test_overlayng_data> group;
typedef group::object object;

group test_overlayng_group("geos::operation::overlayng::OverlayNG");

//
// Test Cases
//

//  Square overlapping square
template<>
template<>
void object::test<1> ()
{
    std::string a = "POLYGON((1000 1000, 2000 1000, 2000 2000, 1000 2000, 1000 1000))";
    std::string b = "POLYGON((1500 1500, 2500 1500, 2500 2500, 1500 2500, 1500 1500))";
    std::string exp = "POLYGON((1500 2000,2000 2000,2000 1500,1500 1500,1500 2000))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyGCBothIntersection
template<>
template<>
void object::test<2> ()
{
    std::string a = "GEOMETRYCOLLECTION EMPTY";
    std::string b = "GEOMETRYCOLLECTION EMPTY";
    std::string exp = "GEOMETRYCOLLECTION EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyAPolygonIntersection
template<>
template<>
void object::test<3> ()
{
    std::string a = "POLYGON EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyBIntersection
template<>
template<>
void object::test<4> ()
{
    std::string a = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string b = "POLYGON EMPTY";
    std::string exp = "POLYGON EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyABIntersection
template<>
template<>
void object::test<5> ()
{
    std::string a = "POLYGON EMPTY";
    std::string b = "POLYGON EMPTY";
    std::string exp = "POLYGON EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyADifference
template<>
template<>
void object::test<6> ()
{
    std::string a = "POLYGON EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON EMPTY";
    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 1);
}

//  testEmptyAUnion
template<>
template<>
void object::test<7> ()
{
    std::string a = "POLYGON EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

//  testEmptyASymDifference
template<>
template<>
void object::test<8> ()
{
    std::string a = "POLYGON EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    testOverlay(a, b, exp, OverlayNG::SYMDIFFERENCE, 1);
}

//  testEmptyLinePolygonIntersection
template<>
template<>
void object::test<9> ()
{
    std::string a = "LINESTRING EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "LINESTRING EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testEmptyLinePolygonDifference
template<>
template<>
void object::test<10> ()
{
    std::string a = "LINESTRING EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "LINESTRING EMPTY";
    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 1);
}

//  testEmptyPointPolygonIntersection
template<>
template<>
void object::test<11> ()
{
    std::string a = "POINT EMPTY";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POINT EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testDisjointIntersection
template<>
template<>
void object::test<12> ()
{
    std::string a = "POLYGON ((60 90, 90 90, 90 60, 60 60, 60 90))";
    std::string b = "POLYGON ((200 300, 300 300, 300 200, 200 200, 200 300))";
    std::string exp = "POLYGON EMPTY";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testAreaLineIntersection
template<>
template<>
void object::test<13> ()
{
    set_test_name("testAreaLineIntersection");

    std::string a = "POLYGON ((360 200, 220 200, 220 180, 300 180, 300 160, 300 140, 360 200))";
    std::string b = "MULTIPOLYGON (((280 180, 280 160, 300 160, 300 180, 280 180)), ((220 230, 240 230, 240 180, 220 180, 220 230)))";
    // std::string exp = "POLYGON ((220 200, 240 200, 240 180, 220 180, 220 200))";
    std::string exp = "GEOMETRYCOLLECTION (LINESTRING (280 180, 300 180, 300 160), POLYGON ((220 180, 220 200, 240 200, 240 180, 220 180)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testBoxTriIntersection
template<>
template<>
void object::test<14> ()
{
    std::string a = "POLYGON ((0 6, 4 6, 4 2, 0 2, 0 6))";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON ((3 2, 1 2, 2 5, 3 2))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testBoxTriUnion
template<>
template<>
void object::test<15> ()
{
    std::string a = "POLYGON ((0 6, 4 6, 4 2, 0 2, 0 6))";
    std::string b = "POLYGON ((1 0, 2 5, 3 0, 1 0))";
    std::string exp = "POLYGON ((0 6, 4 6, 4 2, 3 2, 3 0, 1 0, 1 2, 0 2, 0 6))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

//  test2spikesIntersection
template<>
template<>
void object::test<16> ()
{
    std::string a = "POLYGON ((0 100, 40 100, 40 0, 0 0, 0 100))";
    std::string b = "POLYGON ((70 80, 10 80, 60 50, 11 20, 69 11, 70 80))";
    std::string exp = "MULTIPOLYGON (((40 80, 40 62, 10 80, 40 80)), ((40 38, 40 16, 11 20, 40 38)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// //  test2spikesUnion
template<>
template<>
void object::test<17> ()
{
    std::string a = "POLYGON ((0 100, 40 100, 40 0, 0 0, 0 100))";
    std::string b = "POLYGON ((70 80, 10 80, 60 50, 11 20, 69 11, 70 80))";
    std::string exp = "POLYGON ((0 100, 40 100, 40 80, 70 80, 69 11, 40 16, 40 0, 0 0, 0 100), (40 62, 40 38, 60 50, 40 62))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

//  testTriBoxIntersection
template<>
template<>
void object::test<18> ()
{
    std::string a = "POLYGON ((68 35, 35 42, 40 9, 68 35))";
    std::string b = "POLYGON ((20 60, 50 60, 50 30, 20 30, 20 60))";
    std::string exp = "POLYGON ((37 30, 35 42, 50 39, 50 30, 37 30))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testNestedShellsIntersection
template<>
template<>
void object::test<19> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "POLYGON ((120 180, 180 180, 180 120, 120 120, 120 180))";
    std::string exp = "POLYGON ((120 180, 180 180, 180 120, 120 120, 120 180))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

//  testNestedShellsUnion
template<>
template<>
void object::test<20> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "POLYGON ((120 180, 180 180, 180 120, 120 120, 120 180))";
    std::string exp = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

//  testATouchingNestedPolyUnion
template<>
template<>
void object::test<21> ()
{
    std::string a = "MULTIPOLYGON (((0 200, 200 200, 200 0, 0 0, 0 200), (50 50, 190 50, 50 200, 50 50)), ((60 100, 100 60, 50 50, 60 100)))";
    std::string b = "POLYGON ((135 176, 180 176, 180 130, 135 130, 135 176))";
    std::string exp = "MULTIPOLYGON (((0 0, 0 200, 50 200, 200 200, 200 0, 0 0), (50 50, 190 50, 50 200, 50 50)), ((50 50, 60 100, 100 60, 50 50)))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}


// testTouchingPolyDifference
template<>
template<>
void object::test<22> ()
{
    std::string a = "POLYGON ((200 200, 200 0, 0 0, 0 200, 200 200), (100 100, 50 100, 50 200, 100 100))";
    std::string b = "POLYGON ((150 100, 100 100, 150 200, 150 100))";
    std::string exp = "MULTIPOLYGON (((0 0, 0 200, 50 200, 50 100, 100 100, 150 100, 150 200, 200 200, 200 0, 0 0)), ((50 200, 150 200, 100 100, 50 200)))";
    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 1);
}

// testTouchingHoleUnion
template<>
template<>
void object::test<23> ()
{
    std::string a = "POLYGON ((100 300, 300 300, 300 100, 100 100, 100 300), (200 200, 150 200, 200 300, 200 200))";
    std::string b = "POLYGON ((130 160, 260 160, 260 120, 130 120, 130 160))";
    std::string exp = "POLYGON ((100 100, 100 300, 200 300, 300 300, 300 100, 100 100), (150 200, 200 200, 200 300, 150 200))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testTouchingMultiHoleUnion
template<>
template<>
void object::test<24> ()
{
    std::string a = "POLYGON ((100 300, 300 300, 300 100, 100 100, 100 300), (200 200, 150 200, 200 300, 200 200), (250 230, 216 236, 250 300, 250 230), (235 198, 300 200, 237 175, 235 198))";
    std::string b = "POLYGON ((130 160, 260 160, 260 120, 130 120, 130 160))";
    std::string exp = "POLYGON ((100 300, 200 300, 250 300, 300 300, 300 200, 300 100, 100 100, 100 300), (200 300, 150 200, 200 200, 200 300), (250 300, 216 236, 250 230, 250 300), (300 200, 235 198, 237 175, 300 200))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testBoxLineIntersection
template<>
template<>
void object::test<25> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "LINESTRING (50 150, 150 150)";
    std::string exp = "LINESTRING (100 150, 150 150)";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testBoxLineUnion
template<>
template<>
void object::test<26> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "LINESTRING (50 150, 150 150)";
    std::string exp = "GEOMETRYCOLLECTION (POLYGON ((100 200, 200 200, 200 100, 100 100, 100 150, 100 200)), LINESTRING (50 150, 100 150))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testAdjacentBoxesIntersection
template<>
template<>
void object::test<27> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "POLYGON ((300 200, 300 100, 200 100, 200 200, 300 200))";
    std::string exp = "LINESTRING (200 100, 200 200)";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testAdjacentBoxesUnion
template<>
template<>
void object::test<28> ()
{
    std::string a = "POLYGON ((100 200, 200 200, 200 100, 100 100, 100 200))";
    std::string b = "POLYGON ((300 200, 300 100, 200 100, 200 200, 300 200))";
    std::string exp = "POLYGON ((100 100, 100 200, 200 200, 300 200, 300 100, 200 100, 100 100))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testCollapseBoxGoreIntersection
template<>
template<>
void object::test<29> ()
{
    std::string a = "MULTIPOLYGON (((1 1, 5 1, 5 0, 1 0, 1 1)), ((1 1, 5 2, 5 4, 1 4, 1 1)))";
    std::string b = "POLYGON ((1 0, 1 2, 2 2, 2 0, 1 0))";
    std::string exp = "POLYGON ((2 0, 1 0, 1 1, 1 2, 2 2, 2 1, 2 0))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testCollapseBoxGoreUnion
template<>
template<>
void object::test<30> ()
{
    std::string a = "MULTIPOLYGON (((1 1, 5 1, 5 0, 1 0, 1 1)), ((1 1, 5 2, 5 4, 1 4, 1 1)))";
    std::string b = "POLYGON ((1 0, 1 2, 2 2, 2 0, 1 0))";
    std::string exp = "POLYGON ((2 0, 1 0, 1 1, 1 2, 1 4, 5 4, 5 2, 2 1, 5 1, 5 0, 2 0))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testSnapBoxGoreIntersection
template<>
template<>
void object::test<31> ()
{
    std::string a = "MULTIPOLYGON (((1 1, 5 1, 5 0, 1 0, 1 1)), ((1 1, 5 2, 5 4, 1 4, 1 1)))";
    std::string b = "POLYGON ((4 3, 5 3, 5 0, 4 0, 4 3))";
    std::string exp = "MULTIPOLYGON (((4 3, 5 3, 5 2, 4 2, 4 3)), ((4 0, 4 1, 5 1, 5 0, 4 0)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testSnapBoxGoreUnion
template<>
template<>
void object::test<32> ()
{
    std::string a = "MULTIPOLYGON (((1 1, 5 1, 5 0, 1 0, 1 1)), ((1 1, 5 2, 5 4, 1 4, 1 1)))";
    std::string b = "POLYGON ((4 3, 5 3, 5 0, 4 0, 4 3))";
    std::string exp = "POLYGON ((1 1, 1 4, 5 4, 5 3, 5 2, 5 1, 5 0, 4 0, 1 0, 1 1), (1 1, 4 1, 4 2, 1 1))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testCollapseTriBoxIntersection
template<>
template<>
void object::test<33> ()
{
    std::string a = "POLYGON ((1 2, 1 1, 9 1, 1 2))";
    std::string b = "POLYGON ((9 2, 9 1, 8 1, 8 2, 9 2))";
    std::string exp = "LINESTRING (8 1, 9 1)";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testCollapseTriBoxUnion
template<>
template<>
void object::test<34> ()
{
    std::string a = "POLYGON ((1 2, 1 1, 9 1, 1 2))";
    std::string b = "POLYGON ((9 2, 9 1, 8 1, 8 2, 9 2))";
    std::string exp = "MULTIPOLYGON (((1 1, 1 2, 8 1, 1 1)), ((8 1, 8 2, 9 2, 9 1, 8 1)))";
    testOverlay(a, b, exp, OverlayNG::UNION, 1);
}

// testDisjointIntersectionNoOpt
template<>
template<>
void object::test<35> ()
{
    std::string a = "POLYGON ((60 90, 90 90, 90 60, 60 60, 60 90))";
    std::string b = "POLYGON ((200 300, 300 300, 300 200, 200 200, 200 300))";
    std::string exp = "POLYGON EMPTY";
    testOverlayNoOpt(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testMultiPolygonNarrowGap
template<>
template<>
void object::test<36> ()
{
    std::string a = "MULTIPOLYGON (((1 9, 5.7 9, 5.7 1, 1 1, 1 9)), ((9 9, 9 1, 6 1, 6 9, 9 9)))";
    std::string b = "POLYGON EMPTY";
    std::string exp = "POLYGON ((1 9, 6 9, 9 9, 9 1, 6 1, 1 1, 1 9))";
    testOverlayNoOpt(a, b, exp, OverlayNG::UNION, 1);
}

// testCollapseTriBoxUnion
template<>
template<>
void object::test<37> ()
{
    set_test_name("testCollapseTriBoxUnion");

    std::string a = "POLYGON ((1 3.3, 1.3 1.4, 3.1 1.4, 3.1 0.9, 1.3 0.9, 1 -0.2, 0.8 1.3, 1 3.3))";
    std::string b = "POLYGON ((1 2.9, 2.9 2.9, 2.9 1.3, 1.7 1, 1.3 0.9, 1 0.4, 1 2.9))";
    std::string exp = "MULTILINESTRING ((1 1, 1 0), (1 3, 1 1), (1 1, 2 1, 3 1))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testAreaLinePointIntersection
template<>
template<>
void object::test<38> ()
{
    std::string a = "POLYGON ((100 100, 200 100, 200 150, 250 100, 300 100, 300 150, 350 100, 350 200, 100 200, 100 100))";
    std::string b = "POLYGON ((100 140, 170 140, 200 100, 400 100, 400 30, 100 30, 100 140))";
    std::string exp = "GEOMETRYCOLLECTION (POINT (350 100), LINESTRING (250 100, 300 100), POLYGON ((100 100, 100 140, 170 140, 200 100, 100 100)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testPolyPolyTouchIntersection
template<>
template<>
void object::test<39> ()
{
    std::string a = "POLYGON ((300 0, 100 0, 100 100, 300 100, 300 0))";
    std::string b = "POLYGON ((100 200, 300 200, 300 100, 200 100, 200 0, 100 0, 100 200))";
    std::string exp = "GEOMETRYCOLLECTION (LINESTRING (200 100, 300 100), POLYGON ((200 0, 100 0, 100 100, 200 100, 200 0)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testPolygonFlatCollapseIntersection
template<>
template<>
void object::test<40> ()
{
    std::string a = "POLYGON ((200 100, 150 200, 250 200, 150 200, 100 100, 200 100))";
    std::string b = "POLYGON ((50 150, 250 150, 250 50, 50 50, 50 150))";
    std::string exp = "POLYGON ((175 150, 200 100, 100 100, 125 150, 175 150))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

// testCollapseTriBoxesIntersection
template<>
template<>
void object::test<41> ()
{
    std::string a = "MULTIPOLYGON (((1 4, 1 1, 2 1, 2 4, 1 4)), ((9 4, 9 1, 10 1, 10 4, 9 4)))";
    std::string b = "POLYGON ((0 2, 11 3, 11 2, 0 2))";
    std::string exp = "GEOMETRYCOLLECTION (LINESTRING (1 2, 2 2), POLYGON ((9 2, 9 3, 10 3, 10 2, 9 2)))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 1);
}

template<>
template<>
void object::test<42> ()
{
    std::string a = "POLYGON ((0 0, 4 0, 4 4, 0 4, 0 0), (1 1, 1 2, 2 1, 1 1), (1 2, 1 3, 2 3, 1 2), (2 3, 3 3, 3 2, 2 3))";
    std::string b = "POLYGON ((2 1, 3 1, 3 2, 2 1))";
    std::string exp = "POLYGON ((3 2, 3 1, 2 1, 3 2))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<43> ()
{
    set_test_name("testPolygonLineIntersectionOrder");
    std::string a = "POLYGON ((1 1, 1 9, 9 9, 9 7, 3 7, 3 3, 9 3, 9 1, 1 1))";
    std::string b = "MULTILINESTRING ((2 10, 2 0), (4 10, 4 0))";
    std::string exp = "MULTILINESTRING ((2 9, 2 1), (4 9, 4 7), (4 3, 4 1))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<44> ()
{
    set_test_name("testPolygonLineVerticalntersection");
    std::string a = "POLYGON ((-200 -200, 200 -200, 200 200, -200 200, -200 -200))";
    std::string b = "LINESTRING (-100 100, -100 -100)";
    std::string exp = "LINESTRING (-100 100, -100 -100)";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<45> ()
{
    set_test_name("testPolygonLineHorizontalIntersection");
    std::string a = "POLYGON ((10 90, 90 90, 90 10, 10 10, 10 90))";
    std::string b = "LINESTRING (20 50, 80 50)";
    std::string exp = "LINESTRING (20 50, 80 50)";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<46> ()
{
    set_test_name("CurvePolygon/CurvePolygon intersection -> CurvePolygon");

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE((10 0, 0 0, 0 10, 10 10), CIRCULARSTRING (10 10, 15 5, 10 0)))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE((10 10, 20 10, 20 0, 10 0), CIRCULARSTRING (10 0, 5 5, 10 10)))";
    std::string exp = "CURVEPOLYGON (CIRCULARSTRING (10 10, 15 5, 10 0, 5 5, 10 10))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<47>()
{
    set_test_name("CurvePolygon/CurvePolygon symdifference -> MultiSurface");

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE((10 0, 0 0, 0 10, 10 10), CIRCULARSTRING (10 10, 15 5, 10 0)))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE((10 10, 20 10, 20 0, 10 0), CIRCULARSTRING (10 0, 5 5, 10 10)))";
    std::string exp = "MULTISURFACE (CURVEPOLYGON (COMPOUNDCURVE ((10 0, 0 0, 0 10, 10 10), CIRCULARSTRING (10 10, 5 5, 10 0))), CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (10 0, 15 5, 10 10), (10 10, 20 10, 20 0, 10 0))))";
    testOverlay(a, b, exp, OverlayNG::SYMDIFFERENCE, 0);
}

template<>
template<>
void object::test<48>()
{
    set_test_name("Polygon/CircularString intersection -> CircularString");

    std::string a = "POLYGON ((10 0, 10 10, 0 10, 0 0, 10 0))";
    std::string b = "CIRCULARSTRING (5 0, 10 5, 15 0)";
    std::string exp = "CIRCULARSTRING (5 0, 6.464466094067262 3.5355339059327378, 10 5)";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<49>()
{
    set_test_name("CircularString / CircularString intersection -> MultiPoint");

    std::string a = "CIRCULARSTRING (-5 0, 0 5, 5 0)";
    std::string b = "CIRCULARSTRING (-5 5, 0 0, 5 5)";
    std::string exp = "MULTIPOINT ((4.330127018922194 2.5), (-4.330127018922194 2.5))";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<50>()
{
    set_test_name("CircularString / CircularString intersection -> MultiCurve");
    std::string a = "CIRCULARSTRING (-5 0, 0 5, 5 0)";
    std::string b = "CIRCULARSTRING (4 3, 0 -5, -4 3)";
    std::string exp = "MULTICURVE (CIRCULARSTRING (-5 0, -4.743416490252569 1.58113883008419, -4 3), CIRCULARSTRING (4 3, 4.743416490252569 1.5811388300841898, 5 0))";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<51>()
{
    set_test_name("CircularString / CircularString difference -> CircularString");
    std::string a = "CIRCULARSTRING (-5 0, 0 5, 5 0)";
    std::string b = "CIRCULARSTRING (4 3, 0 -5, -4 3)";
    std::string exp = "CIRCULARSTRING (-4 3, 0 5, 4 3)";

    setEqualityTolerance(1e-15);
    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 0);
}

template<>
template<>
void object::test<52>()
{
    set_test_name("CircularString / CircularString symdifference -> MultiCurve");
    std::string a = "CIRCULARSTRING (-5 0, 0 5, 5 0)";
    std::string b = "CIRCULARSTRING (4 3, 0 -5, -4 3)";
    std::string exp = "MULTICURVE (CIRCULARSTRING (-4 3, 0 5, 4 3), CIRCULARSTRING (5 0, 0 -5, -5 0))";

    setEqualityTolerance(1e-15);
    testOverlay(a, b, exp, OverlayNG::SYMDIFFERENCE, 0);
}

template<>
template<>
void object::test<53>()
{
    set_test_name("CompoundCurves / LineString -> MultiPoint");

    std::string a = "COMPOUNDCURVE ((-5 0, -1 0), CIRCULARSTRING (-1 0, 0 1, 1 0))";
    std::string b = "LINESTRING (-3 -1, -4 1, 1 0)";
    std::string exp = "MULTIPOINT ((-0.923076923076923 0.3846153846153846), (1 0), (-3.5 0))";

    setEqualityTolerance(1e-15);
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<54>()
{
    set_test_name("CircularString / CircularString -> Point (tangent)");

    std::string a = "CIRCULARSTRING (5 3, 5 0, 0 -5, -5 0, 4 3)";
    std::string b = "CIRCULARSTRING (-5 10, 0 15, 5 10, 4 7, -5 10)";
    std::string exp = "POINT (0 5)";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<55>()
{
    set_test_name("Polygon / CurvePolygon -> CurvePolygon");

    std::string a = "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0))";
    std::string b = "CURVEPOLYGON (CIRCULARSTRING (4 5, 5 6, 6 5, 5 4, 4 5))";
    std::string exp = "CURVEPOLYGON ((0 0, 10 0, 10 10, 0 10, 0 0), CIRCULARSTRING (4 5, 5 6, 6 5, 5 4, 4 5))";

    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 0);
}

template<>
template<>
void object::test<56>()
{
    set_test_name("CircularString / Point -> Point");

    std::string a = "CIRCULARSTRING (-5 0, 0 5, 5 0)";
    std::string b = "POINT (4 3)";
    std::string exp = b;

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<57>()
{
    set_test_name("CompoundCurve / MultiPoint -> MultiPoint");

    std::string a = "COMPOUNDCURVE ((-10 5, -5 0), CIRCULARSTRING (-5 0, 0 5, 5 0))";
    std::string b = "MULTIPOINT (4 3, -7 2, 0 0)";
    std::string exp = "MULTIPOINT (4 3, -7 2)";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<58>()
{
    set_test_name("CurvePolygon / MultiPoint -> MultiPoint");

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE( CIRCULARSTRING(-5 0, 0 5, 5 0), (5 0, -5 0)))";
    std::string b = "MULTIPOINT (0 0, 4 3, 2 2, 4 4)";
    std::string exp = "MULTIPOINT (0 0, 4 3, 2 2)";
    
    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<59>()
{
    set_test_name("MultiSurface / MultiPoint -> MultiPoint");

    std::string a = "MULTISURFACE(CURVEPOLYGON (COMPOUNDCURVE( CIRCULARSTRING(-5 0, 0 5, 5 0), (5 0, -5 0))), ((4 4, 5 4, 5 5, 4 4)))";
    std::string b = "MULTIPOINT (0 0, 4 3, 2 2, 4.5 4.1)";
    std::string exp = b;

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<60>()
{
    set_test_name("Union of MultiSurface / MultiPoint -> MultiSurface");

    std::string a = "MULTISURFACE(CURVEPOLYGON (COMPOUNDCURVE( CIRCULARSTRING(-5 0, 0 5, 5 0), (5 0, -5 0))), ((4 4, 5 4, 5 5, 4 4)))";
    std::string b = "MULTIPOINT (0 0, 4 3, 2 2, 4.5 4.1)";
    std::string exp = a;

    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<61>()
{
    set_test_name("Union of CurvePolygon / CurvePolygon -> CurvePolygon");

    std::string a = "CURVEPOLYGON (CIRCULARSTRING (-5 0, 0 5, 5 0, 0 4, -5 0))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE((-5 0, 5 0), CIRCULARSTRING (5 0, 0 4, -5 0)))";

    std::string exp = "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-5 0, 0 5, 5 0), (5 0, -5 0)))";

    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<62>()
{
    set_test_name("CircularString self-union");

    std::string a = "CIRCULARSTRING (0 0, 1 1, 2 0, 3 -1, 4 0)";

    std::string exp = "CIRCULARSTRING (0 0, 1 1, 2 0, 3 -1, 4 0)";

    testOverlay(a, a, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<63>()
{
    set_test_name("Union of CurvePolygon / CurvePolygon -> CurvePolygon");

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-1.1087328289561522 -0.2365594619955851, -1.2116499629412223 -0.2219284209572556, -1.3064159292035398 -0.1792035398230087), (-1.3064159292035398 -0.1792035398230087, -1.2982128297312812 -0.0461310372730352), CIRCULARSTRING (-1.2982128297312812 -0.0461310372730352, -1.2213760168089367 -0.1591592707276735, -1.1087328289561522 -0.2365594619955851)))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE ((-1.277492733105557 0.2899949746553787,  -0.8433316896087282 -0.1241204385865409), CIRCULARSTRING (-0.8433316896087282 -0.1241204385865409, -0.9646131918909476 -0.2072935239179199, -1.1087328289561522 -0.2365594619955851, -1.2213760168089367 -0.1591592707276735, -1.2982128297312812 -0.0461310372730352), (-1.2982128297312812 -0.0461310372730352, -1.277492733105557 0.2899949746553787)))";

    std::string exp = "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-1.1087328289561522 -0.2365594619955851, -1.2116499629412223 -0.2219284209572556, -1.3064159292035398 -0.1792035398230087), (-1.3064159292035398 -0.1792035398230087, -1.2982128297312812 -0.0461310372730352, -1.277492733105557 0.2899949746553787, -0.8433316896087282 -0.1241204385865409), CIRCULARSTRING (-0.8433316896087282 -0.1241204385865409, -0.9646131918909476 -0.2072935239179199, -1.1087328289561522 -0.2365594619955851)))";

    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<64>()
{
    set_test_name("Union of CurvePolygon / CurvePolygon -> CurvePolygon (2)");

    std::string a = "MULTISURFACE (CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-1.266592920353982 0.4668141592920354, -1.1143440097781072 0.502208020974126, -0.9610873502585282 0.4714695673823874, -1.1432212469102676 0.4224569115784076, -1.277492733105557 0.2899949746553787), (-1.277492733105557 0.2899949746553787, -1.266592920353982 0.4668141592920354))), CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-0.7885401828539679 0.3170953789649493, -0.7421261955995471 0.0873215546859087, -0.8433316896087282 -0.1241204385865409), (-0.8433316896087282 -0.1241204385865409, -0.7885401828539679 0.3170953789649493))), CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-1.1087328289561522 -0.2365594619955851, -1.2116499629412223 -0.2219284209572556, -1.3064159292035398 -0.1792035398230087), (-1.3064159292035398 -0.1792035398230087, -1.2982128297312812 -0.0461310372730352), CIRCULARSTRING (-1.2982128297312812 -0.0461310372730352, -1.2213760168089367 -0.1591592707276735, -1.1087328289561522 -0.2365594619955851))))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-0.9610873502585282 0.4714695673823874, -0.8624070192245114 0.4081497467816552, -0.7885401828539679 0.3170953789649493), (-0.7885401828539679 0.3170953789649493, -0.8433316896087282 -0.1241204385865409), CIRCULARSTRING (-0.8433316896087282 -0.1241204385865409, -0.9646131918909476 -0.2072935239179199, -1.1087328289561522 -0.2365594619955851, -1.2213760168089367 -0.1591592707276735, -1.2982128297312812 -0.0461310372730352), (-1.2982128297312812 -0.0461310372730352, -1.277492733105557 0.2899949746553787), CIRCULARSTRING (-1.277492733105557 0.2899949746553787, -1.1432212469102676 0.4224569115784076, -0.9610873502585282 0.4714695673823874)))";

    std::string exp = "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (-1.266592920353982 0.4668141592920354, -1.1143440097781072 0.502208020974126, -0.9610873502585282 0.4714695673823874, -0.8624070192245114 0.4081497467816552, -0.7885401828539679 0.3170953789649493, -0.7421261955995471 0.0873215546859087, -0.8433316896087282 -0.1241204385865409, -0.9646131918909476 -0.2072935239179199, -1.1087328289561522 -0.2365594619955851, -1.2116499629412223 -0.2219284209572556, -1.3064159292035398 -0.1792035398230087), (-1.3064159292035398 -0.1792035398230087, -1.2982128297312812 -0.0461310372730352, -1.277492733105557 0.2899949746553787, -1.266592920353982 0.4668141592920354)))";

    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<65>()
{
    set_test_name("Intersection of circular CurvePolygon with itself");

    std::string a = "CURVEPOLYGON (CIRCULARSTRING (-1 0,0 1,1 0,0 -1,-1 0))";

    testOverlay(a, a, a, OverlayNG::INTERSECTION, 0);
}

// Regression test: the boundaries of the operands cross just across a
// half-cell boundary from the nearest double of the crossing. Without placing
// the node in the cell of the exact crossing, the intersection fails.
template<>
template<>
void object::test<66>()
{
    set_test_name("Union of CurvePolygon with CurvePolygon containing only linear edges");
    // https://github.com/libgeos/geos/issues/1613

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE ((2.2174 14.391, 2.2167 14.391, 2.2163 14.3916, 2.2171 14.3923), CIRCULARSTRING (2.2171 14.3923, 2.2175 14.3918, 2.2174 14.391)))";
    std::string b = "CURVEPOLYGON ((2.2167 14.391, 2.2158 14.3911, 2.2163 14.3916, 2.2167 14.391))";

    std::string exp = "CURVEPOLYGON (COMPOUNDCURVE ((2.2174 14.391, 2.2167 14.391, 2.2158 14.3911, 2.2163 14.3916, 2.2171 14.3923), CIRCULARSTRING (2.2171 14.3923, 2.2175 14.3918, 2.2174 14.391)))";

    setEqualityTolerance(1e-4);
    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}

template<>
template<>
void object::test<67>()
{
    set_test_name("Difference of two CircularStrings representing same path with different control points");
    // https://github.com/libgeos/geos/issues/1605

    std::string a = "CIRCULARSTRING(5 5, 7 1, 5 0)";
    std::string b = "CIRCULARSTRING(5 5, 7 4, 5 0)";

    std::string exp = "LINESTRING EMPTY";

    testOverlay(a, b, exp, OverlayNG::DIFFERENCE, 0);
}

template<>
template<>
void object::test<68>()
{
    set_test_name("Union of two CurvePolygons sharing and edge defined with different control points");
    // https://github.com/libgeos/geos/issues/1606

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE((5 0, 0 0, 0 5, 5 5), CIRCULARSTRING(5 5, 7 1, 5 0)))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE((5 0, 10 0, 10 5, 5 5), CIRCULARSTRING(5 5, 7 4, 5 0)))";

    std::string exp = "POLYGON ((5 0, 0 0, 0 5, 5 5, 10 5, 10 0, 5 0))";

    testOverlay(a, b, exp, OverlayNG::UNION, 0);
}


template<>
template<>
void object::test<69>()
{
    set_test_name("Intersection of two CurvePolygons sharing and edge defined with different control points");
    // https://github.com/libgeos/geos/issues/1606

    std::string a = "CURVEPOLYGON (COMPOUNDCURVE((5 0, 0 0, 0 5, 5 5), CIRCULARSTRING(5 5, 7 1, 5 0)))";
    std::string b = "CURVEPOLYGON (COMPOUNDCURVE((5 0, 10 0, 10 5, 5 5), CIRCULARSTRING(5 5, 7 4, 5 0)))";

    std::string exp = "CIRCULARSTRING (5 5, 7.5 2.5, 5 0)";

    testOverlay(a, b, exp, OverlayNG::INTERSECTION, 0);
}

template<>
template<>
void object::test<70>()
{
    set_test_name("Intersection succeeds at a near-half-grid fixed precision");
    auto a = r.read("POLYGON ((-48.404225529999998 -5.0067209500000001, -48.404226645700533 -5.0066261829361647, -48.404226071884779 -5.0066747824165594, -48.404225529999998 -5.0067209500000001))");
    auto b = r.read("POLYGON ((-48.404225526798065 -5.006720954048145, -48.404228013904287 -5.0065102959894476, -48.404975132381281 -5.0041457218802918, -48.404225526798065 -5.006720954048145))");
    ensure(a->isValid() && b->isValid());
    PrecisionModel pm(1e12);
    // These three intersections form the area boundary after independent
    // rounding to the requested grid. Lower-dimensional contact is allowed.
    auto expectedArea = r.read("POLYGON ((-48.404225530085 -5.006720942755, -48.4042266457 -5.006626183023, -48.404226066361 -5.006675253063, -48.404225530085 -5.006720942755))");
    for (const auto& operands : {std::pair<const Geometry*, const Geometry*>(a.get(), b.get()),
                                 std::pair<const Geometry*, const Geometry*>(b.get(), a.get())}) {
        auto result = OverlayNG::overlay(operands.first, operands.second, OverlayNG::INTERSECTION, &pm);
        ensure(result->isValid());
        const Geometry* area = nullptr;
        std::size_t areaCount = 0;
        for (std::size_t i = 0; i < result->getNumGeometries(); ++i) {
            const Geometry* part = result->getGeometryN(i);
            if (part->getDimension() == 2) {
                area = part;
                ++areaCount;
            }
        }
        ensure_equals("one area component", areaCount, std::size_t(1));
        ensure_equals_geometry(area, expectedArea.get());
    }
}

} // namespace tut
