//
// Test Suite for geos::operation::overlayng::OverlayNGRobust class.
//
// Useful place for test cases raised by 3rd party software, that will be using
// Geometry->Intersection(), Geometry->Union(), etc, that call into the
// OverlayNGRobust utility class that bundles up different precision models
// and noders to provide a "best case" overlay for all inputs.
//

#include <tut/tut.hpp>
#include <tut/tut_macros.hpp>
#include <utility.h>

// geos
#include <geos/operation/overlayng/OverlayNGRobust.h>
#include <geos/operation/overlayng/OverlayNG.h>

// std
#include <memory>

using geos::geom::Coordinate;
using geos::geom::CoordinateXY;
using geos::geom::Geometry;
using geos::geom::GeometryFactory;
using geos::io::WKTReader;
using geos::io::WKTWriter;
using geos::operation::overlayng::OverlayNGRobust;
using geos::operation::overlayng::OverlayNG;

namespace tut {
//
// Test Group
//

// Common data used by all tests
struct test_overlayngrobust_data {

    WKTReader r;
    WKTWriter w;
    GeometryFactory::Ptr factory;

    test_overlayngrobust_data() : factory(GeometryFactory::create()) {};

    void
    testOverlay(const std::string& a, const std::string& b, const std::string& expected, int opCode)
    {
        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        std::unique_ptr<Geometry> geom_expected = r.read(expected);
        std::unique_ptr<Geometry> geom_result = OverlayNGRobust::Overlay(geom_a.get(), geom_b.get(), opCode);
        // std::string wkt_result = w.write(geom_result.get());
        // std::cout << std::endl << wkt_result << std::endl;
        ensure_equals_geometry(geom_expected.get(), geom_result.get());
    }

    void
    checkOverlaySuccess(const std::string& a, const std::string& b, int opCode)
    {
        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        ensure_NO_THROW( OverlayNGRobust::Overlay(geom_a.get(), geom_b.get(), opCode) );
    }

    void
    checkOverlaySymmetricArea(const std::string& a, const std::string& b, int opCode, double expectedArea)
    {
        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        double areaAB = OverlayNGRobust::Overlay(geom_a.get(), geom_b.get(), opCode)->getArea();
        double areaBA = OverlayNGRobust::Overlay(geom_b.get(), geom_a.get(), opCode)->getArea();
        ensure_equals("overlay is not commutative", areaAB, areaBA, 1e-12);
        ensure_equals("unexpected overlay area", areaAB, expectedArea, 1e-12);
    }

    void
    checkOverlayArea(const std::string& a, const std::string& b, int opCode, double expectedArea, double tolerance)
    {
        std::unique_ptr<Geometry> geom_a = r.read(a);
        std::unique_ptr<Geometry> geom_b = r.read(b);
        ensure_equals("area A op B", OverlayNGRobust::Overlay(geom_a.get(), geom_b.get(), opCode)->getArea(), expectedArea, tolerance);
    }

    std::unique_ptr<Geometry>
    double2geom(const std::vector<double>& x, const std::vector<double>& y)
    {
        auto coords = geos::detail::make_unique<CoordinateSequence>();
        for (std::size_t i = 0; i < x.size(); i++)
            coords->add(CoordinateXY{x[i], y[i]});
        std::unique_ptr<Geometry> geom = factory->createPolygon(factory->createLinearRing(std::move(coords)));
        return geom;
    }

};

typedef test_group<test_overlayngrobust_data> group;
typedef group::object object;

group test_overlayngrobust_data("geos::operation::overlayng::OverlayNGRobust");

//
// Test Cases
//

// 2020-09-17, GDAL exposed error in result clipping routine
template<>
template<>
void object::test<1> ()
{
    std::string a = "LINESTRING(832864.275023695 0,835092.849076364 0)";
    std::string b = "MULTIPOLYGON (((832864.275023695 0.0,833978.556808034 -0.000110682755987,833978.556808034 0.0,833978.556808034 0.000110682755987,832864.275023695 0.0,832864.275023695 0.0)),((835092.849076364 0.0,833978.557030887 -0.000110682755987,833978.557030887 0.0,833978.557030887 0.000110682755987,835092.849076364 0.0,835092.849076364 0.0)))";
    std::string exp = "MULTILINESTRING ((832864.275023695 0.0,833978.556808034 0.0),(833978.557030887 0.0,835092.849076364 0.0))";
    testOverlay(a, b, exp, OverlayNG::INTERSECTION);
}

/**
 * Tests correct ordering of {@link SegmentNode#compareTo(Object)}.
 *
 * See https://trac.osgeo.org/geos/ticket/1051
 *
 * JTS equivalent: testSegmentNodeOrderingIntersection()
 */
template<>
template<>
void object::test<2> ()
{
    std::string a = "POLYGON ((654948.3853299792 1794977.105854025, 655016.3812220972 1794939.918901604, 655016.2022581929 1794940.1099794197, 655014.9264068712 1794941.4254068714, 655014.7408834674 1794941.6101225375, 654948.3853299792 1794977.105854025))";
	std::string b = "POLYGON ((655103.6628454948 1794805.456674405, 655016.20226 1794940.10998, 655014.8317182435 1794941.5196832407, 655014.8295602322 1794941.5218318563, 655014.740883467 1794941.610122538, 655016.6029214273 1794938.7590508445, 655103.6628454948 1794805.456674405))";
    checkOverlaySuccess(a, b, OverlayNG::INTERSECTION);
}

// 2026-08-05 Intersection of polygons isn't commutative (https://github.com/libgeos/geos/issues/1405)
template<>
template<>
void object::test<3> ()
{
    set_test_name("Intersection of triangles with an extremely similar edge");
    const std::string a = "POLYGON ((1 1, 0 0.5, 0 0, 1 1))";
    const std::string b = "POLYGON ((1 1, 0 0.49999999999999994, 0 1, 1 1))";
    checkOverlaySymmetricArea(a, b, OverlayNG::INTERSECTION, 0.0);
}

template<>
template<>
void object::test<4> ()
{
    set_test_name("Union of triangles with an extremely similar edge");
    const std::string a = "POLYGON ((1 1, 0 0.5, 0 0, 1 1))";
    const std::string b = "POLYGON ((1 1, 0 0.49999999999999994, 0 1, 1 1))";
    checkOverlaySymmetricArea(a, b, OverlayNG::UNION, 0.5);
}

// https://github.com/libgeos/geos/issues/965
template<>
template<>
void object::test<5> ()
{
    set_test_name("Polygon disappears because of a sliver crossing its edge (GH-965)");
    const std::string a = "MULTIPOLYGON (((32716.64690000005 6953061.072500002, 32728.48959999997 6953063.269299999, 32734.278900000267 6953064.8935, 32739.656799999997 6953067.180199999, 32745.473699999973 6953068.993099999, 32751.428299999796 6953069.585000001, 32762.094200000167 6953067.693599999, 32767.982300000265 6953069.298500001, 32774.26150000002 6953068.6219, 32780.27089999989 6953066.671799999, 32786.03369999956 6953064.4527, 32792.24100000039 6953062.574700002, 32798.685700000264 6953060.865899999, 32818.3320000004 6953056.606199998, 32824.6584999999 6953054.8178, 32830.520100000314 6953052.579399999, 32835.6333999997 6953049.333799999, 32838.19000000041 6953043.719300002, 32837.36629999988 6953037.051100001, 32835.28870000038 6953030.862300001, 32832.65309999976 6953025.0579, 32829.450000000186 6953019.537999999, 32825.71710000001 6953014.4903, 32822.153599999845 6953009.316100001, 32819.80709999986 6953003.3739, 32820.83899999969 6952996.955400001, 32824.83980000019 6952992.2531, 32829.79609999992 6952988.619399998, 32834.11930000037 6952984.783, 32837.27190000005 6952979.082699999, 32838.52109999955 6952972.835200001, 32837.626299999654 6952966.375, 32831.765200000256 6952963.549400002, 32827.18130000029 6952959.738899998, 32820.92449999973 6952958.389899999, 32815.08430000022 6952958.592700001, 32808.56010000035 6952960.4197, 32802.83899999969 6952962.222100001, 32799.65859999973 6952967.7337, 32794.04260000028 6952970.230999999, 32788.35570000019 6952973.046999998, 32781.352099999785 6952973.620099999, 32775.8236999996 6952978.2434, 32769.22369999997 6952980.983600002, 32762.215300000273 6952982.261799999, 32755.95079999976 6952983.742400002, 32749.51080000028 6952984.746100001, 32743.37000000011 6952987.121199999, 32738.137600000016 6952990.277399998, 32731.69830000028 6952992.690400001, 32726.76379999984 6953000.872499999, 32721.422299999744 6953003.938099999, 32714.61730000004 6953004.4826, 32704.637900000438 6953006.179000001, 32699.86110000033 6953009.6853, 32693.908900000155 6953012.0326999985, 32691.319099999964 6953016.643599998, 32692.87770000007 6953019.860599998, 32692.272800000384 6953032.9037999995, 32690.786299999803 6953038.9822, 32690.82899999991 6953045.048799999, 32695.238099999726 6953049.791700002, 32700.498499999754 6953053.4081999995, 32705.67399999965 6953056.438700002, 32710.909500000067 6953059.141399998, 32716.64690000005 6953061.072500002)), ((33652.10162677833 6953082, 33651 6953080.403199323, 33651.95034120033 6953081.780712563, 33652.10162677833 6953082)))";
    const std::string b = "POLYGON ((33668.7616367347 6953106.1488961745, 33668.762000000104 6953106.149099998, 33649.952600000426 6953078.885000002, 33649.952621165845 6953078.885322602, 33649.936599999666 6953078.862100001, 33650.19849999994 6953082.8554, 33652.10510000028 6953089.261399999, 33654.99129999988 6953094.7304, 33659.10290000029 6953099.521200001, 33664.003800000064 6953103.493299998, 33668.77730000019 6953106.171599999, 33668.7616367347 6953106.1488961745))";
    const double areaA = 11018.745976624155;
    const double areaB = 104.93500423395483;
    checkOverlayArea(a, b, OverlayNG::UNION, areaA + areaB, 1e-3);
    checkOverlayArea(a, b, OverlayNG::INTERSECTION, 0, 1e-3);
    checkOverlayArea(a, b, OverlayNG::DIFFERENCE, areaA, 1e-3);
    checkOverlayArea(b, a, OverlayNG::DIFFERENCE, areaB, 1e-3);
    checkOverlayArea(a, b, OverlayNG::SYMDIFFERENCE, areaA + areaB, 1e-3);
}

// https://github.com/libgeos/geos/issues/1620
template<>
template<>
void object::test<6> ()
{
    set_test_name("Inverted result with a distant element (GH-1620)");
    const std::string a = "POLYGON ((-81.62488 25.802483, -81.571785 25.802865, -81.84737 25.79962, -81.62488 25.802483))";
    const std::string b = "MULTIPOLYGON (((-81.613723 25.80256327072229, -81.587162 25.80275436785008, -81.571785 25.802865, -81.613723 25.80256327072229)), ((-81.56957 25.890643, -81.56957 26.0032, -81.750313 26.0032, -81.750313 25.890643, -81.56957 25.890643)))";
    const double areaA = 3.3509902499733245e-05;
    checkOverlayArea(a, b, OverlayNG::INTERSECTION, 0, 1e-10);
    checkOverlayArea(b, a, OverlayNG::INTERSECTION, 0, 1e-10);
    checkOverlayArea(a, b, OverlayNG::DIFFERENCE, areaA, 1e-10);
}

template<>
template<>
void object::test<7> ()
{
    set_test_name("Zero-length line does not cause a point to be lost");
    testOverlay(
        "POINT (5 5)",
        "MULTILINESTRING ((0 0, 1 1), (100 100, 100 100))",
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 1 1), POINT (5 5))",
        OverlayNG::UNION);
}

template<>
template<>
void object::test<8> ()
{
    set_test_name("Non-finite point does not cause another point to be lost");
    std::unique_ptr<Geometry> a = r.read("POINT (inf inf)");
    std::unique_ptr<Geometry> b = r.read("POINT (1 1)");
    std::unique_ptr<Geometry> result = OverlayNGRobust::Overlay(a.get(), b.get(), OverlayNG::UNION);
    ensure_equals(result->getNumGeometries(), 2u);
}

#if 0
/**
 * https://github.com/locationtech/jts/pull/821
 * https://github.com/locationtech/jts/issues/820
 *
 * ENABLE WHEN FIXES ARE IN
 */
template<>
template<>
void object::test<3> ()
{
    std::vector<double> x3 = {-13.621824029083443, -16.14144162383529, -16.15907384118054, -13.639456293556348, -13.621824029083443};
    std::vector<double> y3 = {0.15008489786842003, 0.10149068267229658, 1.0157206673651493, 1.0643148816523527, 0.15008489786842003};

    std::vector<double> x5 = {-12.707594043193543, -13.621824029083443, -13.639456293556348, -12.725226307666448, -12.707594043193543};
    std::vector<double> y5 = {0.1677170531469111, 0.15008489786842005, 1.0643148816523527, 1.0819470369308437, 0.1677170531469111};

    std::unique_ptr<Geometry> p3 = double2geom(x3, y3);
    std::unique_ptr<Geometry> p5 = double2geom(x5, y5);

    std::cout << *p3 << std::endl;

    std::cout << *p5 << std::endl;

    std::unique_ptr<Geometry> pUnion = OverlayNGRobust::Overlay(p3.get(), p5.get(), OverlayNG::UNION);

    std::cout << *pUnion << std::endl;

    std::cout << "p3->getArea(): " << p3->getArea() << std::endl;
    std::cout << "p5->getArea(): " << p5->getArea() << std::endl;
    double areaSum = p3->getArea() + p5->getArea();
    std::cout << "areaSum: " << areaSum << std::endl;
    double areaUnion = pUnion->getArea();
    std::cout << "areaUnion: " << areaUnion << std::endl;

    double areaDelta = std::fabs(areaUnion - areaSum);
    std::cout << "areaDelta: " << areaDelta << std::endl;
    double deltaFrac = areaDelta / std::max(areaUnion, areaSum);
    std::cout << "deltaFrac: " << deltaFrac << std::endl;
    ensure(deltaFrac < 0.1);
}

#endif

} // namespace tut
