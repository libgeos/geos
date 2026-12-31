//
// Test Suite for geos::algorithm::hull::ConcaveHull

#include <tut/tut.hpp>
#include <tut/tut_macros.hpp>
// geos
#include <geos/algorithm/hull/ConcaveHullOfPolygons.h>
#include <geos/util/IllegalArgumentException.h>
#include <geos/geom/Geometry.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKTWriter.h>
#include <geos/constants.h>
#include <utility.h>
// std
#include <string>
#include <memory>

using geos::algorithm::hull::ConcaveHullOfPolygons;
using geos::io::WKTReader;
using geos::io::WKTWriter;
using geos::geom::Geometry;

namespace tut {

//
// Test Group
//
struct test_concavehullofpolygons_data {
    WKTReader reader_;
    test_concavehullofpolygons_data() {};

    void
    checkHull(const std::string& wkt, double maxLen, const std::string& wktExpected)
    {
        std::unique_ptr<Geometry> geom = reader_.read(wkt);
        std::unique_ptr<Geometry> actual = ConcaveHullOfPolygons::concaveHullByLength(geom.get(), maxLen);
        std::unique_ptr<Geometry> expected = reader_.read(wktExpected);
        ensure_equals_geometry(expected.get(), actual.get());
    }

    void
    checkHullByLenRatio(const std::string& wkt, double lenRatio, const std::string& wktExpected)
    {
        std::unique_ptr<Geometry> geom = reader_.read(wkt);
        std::unique_ptr<Geometry> actual = ConcaveHullOfPolygons::concaveHullByLengthRatio(geom.get(), lenRatio);
        std::unique_ptr<Geometry> expected = reader_.read(wktExpected);
        ensure_equals_geometry(expected.get(), actual.get());
    }

    void
    checkHullTight(const std::string& wkt, double maxLen, const std::string& wktExpected)
    {
        std::unique_ptr<Geometry> geom = reader_.read(wkt);
        std::unique_ptr<Geometry> actual = ConcaveHullOfPolygons::concaveHullByLength(geom.get(), maxLen, true, false);
        std::unique_ptr<Geometry> expected = reader_.read(wktExpected);
        ensure_equals_geometry(expected.get(), actual.get());
    }

    void
    checkHullWithHoles(const std::string& wkt, double maxLen, const std::string& wktExpected)
    {
        std::unique_ptr<Geometry> geom = reader_.read(wkt);
        std::unique_ptr<Geometry> actual = ConcaveHullOfPolygons::concaveHullByLength(geom.get(), maxLen, false, true);
        std::unique_ptr<Geometry> expected = reader_.read(wktExpected);
        // std::cout << "ACTUAL" << std::endl << actual->toText() << std::endl;
        // std::cout << "EXPECT" << std::endl << expected->toText() << std::endl;
        ensure_equals_geometry(expected.get(), actual.get());
    }
};


typedef test_group<test_concavehullofpolygons_data> group;
typedef group::object object;

group test_concavehullofpolygons_group("geos::algorithm::hull::ConcaveHullOfPolygons");


//
// testEmpty
//
template<>
template<>
void object::test<1>()
{

    const std::string wkt = "MULTIPOLYGON EMPTY";
    checkHullTight(wkt, 1000,
        "POLYGON EMPTY" );
  }

//
// testPolygon
//
template<>
template<>
void object::test<2>()
{

    const std::string wkt = "POLYGON ((1 9, 5 8, 9 9, 4 4, 7 1, 2 1, 1 9))";
    checkHullTight(wkt, 1000,
        "POLYGON ((1 9, 5 8, 9 9, 4 4, 7 1, 2 1, 1 9))" );
    checkHull(wkt, 1000,
        "POLYGON ((1 9, 9 9, 7 1, 2 1, 1 9))" );
}

//
// testSimple
//
template<>
template<>
void object::test<3>()
{

    const std::string wkt = "MULTIPOLYGON (((100 200, 100 300, 150 250, 200 300, 200 200, 100 200)), ((100 100, 200 100, 150 50, 100 100)))";
    checkHullTight(wkt, 1000,
        "POLYGON ((100 100, 100 200, 100 300, 150 250, 200 300, 200 200, 200 100, 150 50, 100 100))" );
    checkHull(wkt, 1000,
        "POLYGON ((100 100, 100 200, 100 300, 200 300, 200 200, 200 100, 150 50, 100 100))" );
}

//
// testSimpleNeck
//
template<>
template<>
void object::test<4>()
{

    const std::string wkt = "MULTIPOLYGON (((1 9, 5 8, 9 9, 9 6, 6 4, 4 4, 1 6, 1 9)), ((1 1, 4 3, 6 3, 9 1, 1 1)))";
    checkHullTight(wkt, 0,
        "POLYGON ((4 3, 4 4, 1 6, 1 9, 5 8, 9 9, 9 6, 6 4, 6 3, 9 1, 1 1, 4 3))" );
    checkHullTight(wkt, 2,
        "POLYGON ((6 3, 9 1, 1 1, 4 3, 4 4, 1 6, 1 9, 5 8, 9 9, 9 6, 6 4, 6 3))" );
    checkHullTight(wkt, 6,
        "POLYGON ((1 1, 1 6, 1 9, 5 8, 9 9, 9 6, 9 1, 1 1))" );
}

//
// testPoly3Concave1
//
template<>
template<>
void object::test<5>()
{

    checkHullTight("MULTIPOLYGON (((1 5, 5 8, 5 5, 1 5)), ((5 1, 1 4, 5 4, 5 1)), ((6 8, 9 6, 7 5, 9 4, 6 1, 6 8)))",
       100, "POLYGON ((6 8, 9 6, 7 5, 9 4, 6 1, 5 1, 1 4, 1 5, 5 8, 6 8))" );
}

//
// testPoly3Concave3
//
template<>
template<>
void object::test<6>()
{

    const std::string wkt = "MULTIPOLYGON (((0 7, 4 10, 3 7, 5 6, 4 5, 0 7)), ((4 0, 0 2, 3 4, 5 3, 4 0)), ((9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 6 3, 7 4, 7 6, 5 9, 9 10)))";

    checkHullTight( wkt, 0,
        "POLYGON ((0 2, 3 4, 4 5, 0 7, 4 10, 3 7, 5 6, 7 4, 7 6, 5 9, "
        "9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 6 3, 5 3, 4 0, 0 2))" );
    checkHullTight( wkt, 2,
        "POLYGON ((5 3, 4 0, 0 2, 3 4, 4 5, 0 7, 4 10, 5 9, 9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 6 3, 5 3))" );
    checkHullTight( wkt, 4,
        "POLYGON ((4 0, 0 2, 3 4, 4 5, 0 7, 4 10, 5 9, 9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 4 0))" );
    checkHullTight( wkt, 100,
        "POLYGON ((0 7, 4 10, 9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 4 0, 0 2, 0 7))" );

    checkHullByLenRatio( wkt, 0,
        "POLYGON ((0 2, 3 4, 4 5, 0 7, 4 10, 3 7, 5 6, 7 4, 7 6, 5 9, "
        "9 10, 8 8, 10 9, 8 5, 10 3, 7 0, 6 3, 5 3, 4 0, 0 2))" );
    checkHullByLenRatio( wkt, 0.2,
        "POLYGON ((5 9, 9 10, 10 9, 8 5, 10 3, 7 0, 6 3, 5 3, 4 0, 0 2, 3 4, 4 5, 0 7, 4 10, 5 9))" );
    checkHullByLenRatio( wkt, 0.5,
        "POLYGON ((5 9, 9 10, 10 9, 8 5, 10 3, 7 0, 4 0, 0 2, 3 4, 4 5, 0 7, 4 10, 5 9))" );
    checkHullByLenRatio( wkt, 1,
        "POLYGON ((9 10, 10 9, 10 3, 7 0, 4 0, 0 2, 0 7, 4 10, 9 10))" );
}

//
// testPoly3WithHole
//
template<>
template<>
void object::test<7>()
{
    const std::string wkt = "MULTIPOLYGON (((1 9, 5 9, 5 7, 3 7, 3 5, 1 5, 1 9)), ((1 4, 3 4, 3 2, 5 2, 5 0, 1 0, 1 4)), ((6 9, 8 9, 9 5, 8 0, 6 0, 6 2, 8 5, 6 7, 6 9)))";
    checkHullWithHoles( wkt, 0.99,
        "POLYGON ((1 0, 1 4, 3 4, 3 2, 5 2, 6 2, 8 5, 6 7, 5 7, 3 7, 3 5, 1 5, 1 9, "
        "5 9, 6 9, 8 9, 9 5, 8 0, 6 0, 5 0, 1 0))");
    checkHullWithHoles( wkt, 1,
        "POLYGON ((1 5, 1 9, 5 9, 6 9, 8 9, 9 5, 8 0, 6 0, 5 0, 1 0, 1 4, 1 5), "
        "(3 4, 3 2, 5 2, 6 2, 8 5, 6 7, 5 7, 3 7, 3 5, 3 4))");
    checkHullWithHoles( wkt, 2.5,
        "POLYGON ((1 5, 1 9, 5 9, 6 9, 8 9, 9 5, 8 0, 6 0, 5 0, 1 0, 1 4, 1 5), "
        "(3 4, 3 2, 5 2, 6 2, 8 5, 6 7, 5 7, 3 7, 3 5, 3 4))");
    checkHullWithHoles( wkt, 4,
        "POLYGON ((1 5, 1 9, 5 9, 6 9, 8 9, 9 5, 8 0, 6 0, 5 0, 1 0, 1 4, 1 5), "
        "(5 2, 6 2, 8 5, 6 7, 5 7, 3 5, 5 2))");
    checkHullWithHoles( wkt, 9,
        "POLYGON ((6 9, 8 9, 9 5, 8 0, 6 0, 5 0, 1 0, 1 4, 1 5, 1 9, 5 9, 6 9))");
}

// testPolygonHole
template<>
template<>
void object::test<8>()
{
    checkHullByLenRatio(
        "MULTIPOLYGON (((1 1, 10 3, 19 1, 16 8, 19 7, 19 19, 10 20, 8 17, 1 19, 1 1), (3 4, 5 10, 3 16, 9 14, 14 15, 15 9, 13 5, 3 4)))", 
        0.9, 
        "POLYGON ((10 20, 19 19, 19 7, 19 1, 10 3, 1 1, 1 19, 10 20), (13 5, 15 9, 14 15, 9 14, 3 16, 5 10, 3 4, 13 5))" );    
}


// testPolygonNestedPoly
template<>
template<>
void object::test<9>()
{
    checkHullByLenRatio(
        "MULTIPOLYGON (((1 1, 10 3, 19 1, 16 8, 19 7, 19 19, 10 20, 8 17, 1 19, 1 1), (3 4, 5 10, 3 16, 9 14, 14 15, 15 9, 13 5, 3 4)), ((6 10, 7 13, 10 12, 12 13, 13 11, 11 9, 13 8, 9 6, 6 6, 7 8, 6 10)))", 
        0.9, 
        "MULTIPOLYGON (((10 20, 19 19, 19 7, 19 1, 10 3, 1 1, 1 19, 10 20), (13 5, 15 9, 14 15, 9 14, 3 16, 5 10, 3 4, 13 5)), ((7 13, 10 12, 12 13, 13 11, 11 9, 13 8, 9 6, 6 6, 7 8, 6 10, 7 13)))" );    
}

template<>
template<>
void object::test<10>()
{
    set_test_name("boundary erosion keeps outer polygons connected");

    std::unique_ptr<Geometry> input = reader_.read(
        "MULTIPOLYGON (((0 0, 1 0, 2 1, 1 1, 0 0)), "
        "((8 2, 8 4, 10 4, 10 2, 8 2)), "
        "((4 9, 5 9, 5 8, 4 8, 4 9)))");
    for (bool tight : {false, true}) {
        for (bool holesAllowed : {false, true}) {
            double lastArea = std::numeric_limits<double>::infinity();
            for (double ratio : {0.47, 0.25, 0.0}) {
                std::unique_ptr<Geometry> hull =
                    ConcaveHullOfPolygons::concaveHullByLengthRatio(
                        input.get(), ratio, tight, holesAllowed);
                ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
                ensure(hull->isValid());
                ensure(hull->covers(input.get()));
                ensure(hull->getArea() <= lastArea);
                lastArea = hull->getArea();
            }
        }
    }
}

template<>
template<>
void object::test<11>()
{
    set_test_name("nested polygon inside hole does not freeze erosion");

    std::unique_ptr<Geometry> input = reader_.read(
        "MULTIPOLYGON ("
        "((0 0, 10 0, 10 10, 0 10, 0 0), (2 2, 8 2, 8 8, 2 8, 2 2)), "
        "((4 4, 6 4, 6 6, 4 6, 4 4)), "
        "((20 0, 22 0, 22 2, 20 2, 20 0)))");
    std::unique_ptr<Geometry> outerConvex = reader_.read(
        "POLYGON ((0 0, 10 0, 22 0, 22 2, 10 10, 0 10, 0 0))");
    std::unique_ptr<Geometry> hull =
        ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), 0.0, true, false);
    ensure(hull->isValid());
    ensure(hull->covers(input.get()));
    ensure(hull->getArea() < outerConvex->getArea());
}

template<>
template<>
void object::test<12>()
{
    set_test_name("three-square example and concave bay stay connected without chord links");

    std::unique_ptr<Geometry> squares = reader_.read(
        "MULTIPOLYGON (((10 20, 20 20, 20 10, 10 10, 10 20)), "
        "((20 30, 30 30, 30 20, 20 20, 20 30)), "
        "((80 90, 90 90, 90 80, 80 80, 80 90)))");
    std::unique_ptr<Geometry> squaresHull =
        ConcaveHullOfPolygons::concaveHullByLengthRatio(squares.get(), 0.1);
    ensure_equals(squaresHull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
    ensure(squaresHull->isValid());
    ensure(squaresHull->covers(squares.get()));

    // C-shaped concave bay chords must not be misclassified as polygon boundary edges.
    std::unique_ptr<Geometry> cShape = reader_.read(
        "MULTIPOLYGON ("
        "((0 0, 10 0, 10 2, 2 2, 2 8, 10 8, 10 10, 0 10, 0 0)), "
        "((3 4, 5 4, 5 6, 3 6, 3 4)))");
    std::unique_ptr<Geometry> bayHull =
        ConcaveHullOfPolygons::concaveHullByLengthRatio(cShape.get(), 0.0, true, false);
    ensure_equals(bayHull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
    ensure(bayHull->isValid());
    ensure(bayHull->covers(cShape.get()));
}

template<>
template<>
void object::test<13>()
{
    set_test_name("touching an edge splits the shell constraint");
    auto input = reader_.read(
        "MULTIPOLYGON (((0 0, 10 0, 10 10, 0 10, 0 0)), "
        "((10 5, 12 4, 12 6, 10 5)))");
    for (double ratio : {0.0, 1.0}) {
        auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), ratio);
        ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
        ensure(hull->isValid());
        ensure(hull->covers(input.get()));
    }
}

template<>
template<>
void object::test<14>()
{
    set_test_name("A polygon touching a bay at a vertex or along an edge remains outside");

    for (const auto& ring : {"((2 2, 5 4, 5 6, 3 6, 2 2))", "((2 4, 5 4, 5 6, 2 4))"}) {
        auto input = reader_.read(std::string(
            "MULTIPOLYGON (((0 0, 10 0, 10 2, 2 2, 2 8, 10 8, 10 10, 0 10, 0 0)), ") + ring + ")");
        ensure(input->isValid());
        for (double ratio : {0.0, 0.5, 1.0}) {
            auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), ratio);
            ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
            ensure(hull->isValid());
            ensure(hull->covers(input.get()));
        }
    }
}

template<>
template<>
void object::test<15>()
{
    set_test_name("An island within a hole stays nested across collection levels");
    auto input = reader_.read(
        "GEOMETRYCOLLECTION (POLYGON EMPTY, MULTIPOLYGON (((0 0, 10 0, 10 10, 0 10, 0 0), "
        "(2 2, 2 8, 8 8, 8 2, 2 2)), ((3 3, 4 3, 4 4, 3 4, 3 3))), "
        "POLYGON ((20 0, 22 0, 22 2, 20 2, 20 0)))");
    auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), 1);
    // Erosion preserves the original hole and the island within it.
    ensure(hull->isValid());
    ensure(hull->covers(input.get()));
    ensure_equals(hull->getNumGeometries(), std::size_t(2));
    ensure_equals(hull->getArea(), input->convexHull()->getArea() - 36 + 1);
}

template<>
template<>
void object::test<16>()
{
    set_test_name("A collapsed shell has no incident segment");
    auto input = reader_.read(
        "MULTIPOLYGON (((0 0, 2 0, 2 2, 0 2, 0 0)), ((4 0, 4 0, 4 0)), ((4 0, 4 0, 4 0)))");
    ensure_THROW(ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), 0),
                 geos::util::IllegalArgumentException);
}

template<>
template<>
void object::test<17>()
{
    set_test_name("lower threshold does not select a larger bridge");
    auto input = reader_.read(
        "MULTIPOLYGON (((80 20, 81 20, 81 26, 80 26, 80 20)), "
        "((20 80, 27 80, 27 82, 20 82, 20 80)), "
        "((50 90, 58 90, 58 95, 50 95, 50 90)))");
    for (bool holes : {false, true}) {
        auto outer = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), 1, false, holes);
        for (double ratio : {0.8, 0.7, 0.1, 0.0}) {
            auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), ratio, false, holes);
            ensure(hull->isValid());
            ensure(hull->covers(input.get()));
            ensure(outer->covers(hull.get()));
            outer = std::move(hull);
        }
    }
}

template<>
template<>
void object::test<18>()
{
    set_test_name("single-polygon hole erosion does not detach fill triangles");

    const std::string wkt =
        "POLYGON ((-12 -4, 3 -4, -4 -3, -2 0, -8 1, -8 6, "
        "-2 9, 0 3, 2 9, 8 6, 8 1, 2 0, 10 -4, "
        "12 -4, 12 12, -12 12, -12 -4))";
    auto input = reader_.read(wkt);
    auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), 0.3, false, true);
    ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
    ensure(hull->isValid());
    ensure(hull->covers(input.get()));
    ensure_equals(hull->getNumGeometries(), std::size_t(1));
}

template<>
template<>
void object::test<19>()
{
    set_test_name("distant flat polygons recover connectivity beyond default 4x frame");

    for (const std::string& wkt : {
        std::string("MULTIPOLYGON (((-100 -1, 0 0, -100 1, -100 -1)), ((200 0, 300 -1, 300 1, 200 0)))"),
        std::string("MULTIPOLYGON (((-100 -1e-6, 0 0, -100 1e-6, -100 -1e-6)), ((200 0, 300 -1e-6, 300 1e-6, 200 0)))")
    }) {
        auto input = reader_.read(wkt);
        for (double ratio : {0.0, 1.0}) {
            auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(input.get(), ratio);
            ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
            ensure(hull->isValid());
            ensure(hull->covers(input.get()));
        }
    }
}

template<>
template<>
void object::test<20>()
{
    set_test_name("bridge vertices preserve M at ratio 0 and getFill handles zero-area and reuse");

    // XYM and XYZM bridge vertices preserve unambiguous shell measures at ratio 0 and 1.
    auto inputM = reader_.read(
        "MULTIPOLYGON M (((0 0 1, 1 0 2, 1 1 3, 0 1 4, 0 0 1)), "
        "((3 0 5, 4 0 6, 4 1 7, 3 1 8, 3 0 5)))");
    for (double ratio : {0.0, 1.0}) {
        auto hull = ConcaveHullOfPolygons::concaveHullByLengthRatio(inputM.get(), ratio);
        ensure(hull->hasM());
        ensure_equals(hull->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
        ensure(hull->isValid());
        ensure(hull->covers(inputM.get()));
        auto expected = reader_.read(
            "POLYGON M ((0 0 1, 0 1 4, 1 1 3, 3 1 8, 4 1 7, 4 0 6, 3 0 5, 1 0 2, 0 0 1))");
        ensure_equals_geometry_xyzm(hull.get(), expected.get());
    }

    auto inputZM = reader_.read(
        "MULTIPOLYGON ZM (((0 0 1 10, 1 0 2 20, 1 1 3 30, 0 1 4 40, 0 0 1 10)), "
        "((3 0 5 50, 4 0 6 60, 4 1 7 70, 3 1 8 80, 3 0 5 50)))");
    auto hullZM = ConcaveHullOfPolygons::concaveHullByLengthRatio(inputZM.get(), 0.0);
    auto expectedZM = reader_.read(
        "POLYGON ZM ((0 0 1 10, 0 1 4 40, 1 1 3 30, 3 1 8 80, 4 1 7 70, "
        "4 0 6 60, 3 0 5 50, 1 0 2 20, 0 0 1 10))");
    ensure_equals_geometry_xyzm(hullZM.get(), expectedZM.get());

    // Zero-area input returns POLYGON EMPTY for getFill() as well as getHull().
    auto collapsed = reader_.read("POLYGON ((0 0, 0 0, 0 0))");
    auto emptyFill = ConcaveHullOfPolygons::concaveFillByLength(collapsed.get(), 0.7);
    ensure_equals(emptyFill->getGeometryTypeId(), geos::geom::GEOS_POLYGON);
    ensure(emptyFill->isEmpty());

    // Calling getHull() then getFill() on the same instance is safe.
    ConcaveHullOfPolygons reuse(inputM.get());
    reuse.setMaximumEdgeLengthRatio(0.5);
    auto h1 = reuse.getHull();
    auto f1 = reuse.getFill();
    ensure(h1->isValid() && !h1->isEmpty());
    ensure(f1->isValid() && !f1->isEmpty());
}

} // namespace tut
