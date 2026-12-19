#include <tut/tut.hpp>
#include <tut/tut_macros.hpp>

#include <geos/geom/Geometry.h>
#include <geos/noding/GeometryNoder.h>
#include <geos/util/IllegalArgumentException.h>

#include <cmath>
#include <iomanip>
#include <sstream>

#include "utility.h"

using geos::geom::Geometry;
using geos::noding::GeometryNoder;

namespace tut {

struct test_geometrynoder_data {
    geos::io::WKTReader reader_;
};

typedef test_group<test_geometrynoder_data> group;
typedef group::object object;

group test_geometrynoder_group("geos::noding::GeometryNoder");

template<>
template<>
void object::test<1>()
{
    set_test_name("single input") ;

    auto input = reader_.read("MULTILINESTRING ((0 0, 10 10, 10 0, 0 10))");

    auto result = GeometryNoder::node(*input);
    ensure(result != nullptr);

    auto expected = reader_.read("MULTILINESTRING ((0 0, 5 5), (5 5, 10 10, 10 0, 5 5), (5 5, 0 10))");

    ensure_equals_exact_geometry_xyzm( result.get(), expected.get(), 0);
}

template<>
template<>
void object::test<2>()
{
    set_test_name("two inputs, output all edges") ;

    auto input1 = reader_.read("LINESTRING (0 0, 10 10)");
    auto input2 = reader_.read("LINESTRING (0 10, 10 0)");

    auto result = GeometryNoder::node(*input1, *input2);
    ensure(result != nullptr);

    auto expected = reader_.read("MULTILINESTRING ((0 0, 5 5), (5 5, 10 10), (0 10, 5 5), (5 5, 10 0))");

    ensure_equals_exact_geometry_xyzm(result.get(), expected.get(), 0);
}

template<>
template<>
void object::test<3>()
{
    set_test_name("two inputs, only output edges from first") ;

    auto input1 = reader_.read("LINESTRING (0 0, 10 10)");
    auto input2 = reader_.read("LINESTRING (0 10, 10 0)");

    GeometryNoder noder(*input1, *input2);
    noder.setOnlyFirstGeomEdges(true);

    auto result = noder.getNoded();
    ensure(result != nullptr);

    auto expected = reader_.read("MULTILINESTRING ((0 0, 5 5), (5 5, 10 10))");

    ensure_equals_exact_geometry_xyzm(result.get(), expected.get(), 0);
}

template<>
template<>
void object::test<4>()
{
    set_test_name("collection: crossing lines keep per-member identity");

    auto input = reader_.read("GEOMETRYCOLLECTION (LINESTRING (0 0, 10 10), LINESTRING (0 10, 10 0))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 5 5), (5 5, 10 10))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(), reader_.read("MULTILINESTRING ((0 10, 5 5), (5 5, 10 0))").get(), 0);
}

template<>
template<>
void object::test<5>()
{
    set_test_name("collection: shared linework retained in both members");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (5 0, 10 0, 10 10))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(), reader_.read("MULTILINESTRING ((5 0, 10 0), (10 0, 10 10))").get(), 0);
}

template<>
template<>
void object::test<6>()
{
    set_test_name("collection: non-linear member yields empty slot");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 10 10), POINT (5 5), LINESTRING (0 10, 10 0))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 3u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 5 5), (5 5, 10 10))").get(), 0);
    ensure("point slot empty", result[1]->isEmpty());
    ensure_equals("point slot type", result[1]->getGeometryTypeId(), geos::geom::GEOS_MULTILINESTRING);
    ensure_equals_exact_geometry_xyzm(
        result[2].get(), reader_.read("MULTILINESTRING ((0 10, 5 5), (5 5, 10 0))").get(), 0);
}

template<>
template<>
void object::test<7>()
{
    set_test_name("collection: gridSize snap-rounding nodes near-coincident input");

    auto input = reader_.read("GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (5 0.4, 5 10))");
    auto result = GeometryNoder::nodeCollection(*input, 1.0);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(), reader_.read("MULTILINESTRING ((5 0, 5 10))").get(), 0);
}

template<>
template<>
void object::test<8>()
{
    set_test_name("collection: curved member, CompoundCurve, and CurvePolygon");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 -1, 0 2), CIRCULARSTRING (-1 0, 0 1, 1 0))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals("line slot type", result[0]->getGeometryTypeId(), geos::geom::GEOS_MULTILINESTRING);
    ensure_equals("line split count", result[0]->getNumGeometries(), 2u);
    ensure_equals("arc slot type", result[1]->getGeometryTypeId(), geos::geom::GEOS_MULTICURVE);
    ensure_equals("arc split count", result[1]->getNumGeometries(), 2u);
    ensure_equals("first arc piece is a CircularString",
        result[1]->getGeometryN(0)->getGeometryTypeId(), geos::geom::GEOS_CIRCULARSTRING);
    ensure_equals("second arc piece is a CircularString",
        result[1]->getGeometryN(1)->getGeometryTypeId(), geos::geom::GEOS_CIRCULARSTRING);

    auto ccInput = reader_.read(
        "GEOMETRYCOLLECTION ("
        "COMPOUNDCURVE ((-2 0, 0 0), CIRCULARSTRING (0 0, 1 1, 2 0)), "
        "LINESTRING (1 -1, 1 2))");
    auto ccResult = GeometryNoder::nodeCollection(*ccInput);
    ensure_equals("CompoundCurve 1:1 mapping", ccResult.size(), 2u);
    ensure_equals("CompoundCurve slot type", ccResult[0]->getGeometryTypeId(), geos::geom::GEOS_MULTICURVE);
    ensure_equals("CompoundCurve pieces", ccResult[0]->getNumGeometries(), 3u);
    ensure_equals_exact_geometry_xyzm(
        ccResult[1].get(), reader_.read("MULTILINESTRING ((1 -1, 1 1), (1 1, 1 2))").get(), 1e-12);

    auto cpInput = reader_.read(
        "GEOMETRYCOLLECTION ("
        "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (0 0, 2 2, 4 0), (4 0, 0 0))), "
        "LINESTRING (2 -1, 2 3))");
    auto cpResult = GeometryNoder::nodeCollection(*cpInput);
    ensure_equals("CurvePolygon 1:1 mapping", cpResult.size(), 2u);
    ensure_equals("CurvePolygon slot type", cpResult[0]->getGeometryTypeId(), geos::geom::GEOS_MULTICURVE);
    ensure_equals("CurvePolygon boundary pieces", cpResult[0]->getNumGeometries(), 4u);
    ensure_equals_exact_geometry_xyzm(
        cpResult[1].get(), reader_.read("MULTILINESTRING ((2 -1, 2 0), (2 0, 2 2), (2 2, 2 3))").get(), 1e-12);
}

template<>
template<>
void object::test<9>()
{
    set_test_name("collection: mixed types — polygon boundary noded, point slot empty");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "LINESTRING (-5 5, 15 5), "
        "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0)), "
        "POINT (3 3))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 3u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(),
        reader_.read("MULTILINESTRING ((-5 5, 0 5), (0 5, 10 5), (10 5, 15 5))").get(), 0);
    ensure_equals_geometry_xyzm(
        result[1].get(),
        reader_.read("MULTILINESTRING ((0 0, 10 0, 10 5), (10 5, 10 10, 0 10, 0 5), (0 5, 0 0))").get(),
        0);
    ensure("point slot empty", result[2]->isEmpty());
    ensure_equals("point slot type", result[2]->getGeometryTypeId(), geos::geom::GEOS_MULTILINESTRING);
}

template<>
template<>
void object::test<10>()
{
    set_test_name("collection: positive gridSize rejects curved input");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 -1, 0 2), CIRCULARSTRING (-1 0, 0 1, 1 0))");
    ensure_THROW(GeometryNoder::nodeCollection(*input, 1.0),
        geos::util::IllegalArgumentException);
}

template<>
template<>
void object::test<11>()
{
    set_test_name("collection: multi-part member stays in one slot (MultiLineString)");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (MULTILINESTRING ((0 0, 10 0), (0 5, 10 5)), LINESTRING (5 -1, 5 6))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(),
        reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0), (0 5, 5 5), (5 5, 10 5))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(),
        reader_.read("MULTILINESTRING ((5 -1, 5 0), (5 0, 5 5), (5 5, 5 6))").get(), 0);
}

template<>
template<>
void object::test<12>()
{
    set_test_name("collection: multi-part member stays in one slot (MultiPolygon)");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "MULTIPOLYGON (((0 0, 4 0, 4 4, 0 4, 0 0)), ((6 0, 10 0, 10 4, 6 4, 6 0))), "
        "LINESTRING (-1 2, 11 2))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals("polygon slot type", result[0]->getGeometryTypeId(), geos::geom::GEOS_MULTILINESTRING);
    ensure_equals("polygon slot parts", result[0]->getNumGeometries(), 6u);
    ensure_equals("line slot parts", result[1]->getNumGeometries(), 5u);
}

template<>
template<>
void object::test<13>()
{
    set_test_name("collection: identical members are preserved independently per slot");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "LINESTRING (0 0, 10 0), LINESTRING (0 0, 10 0), LINESTRING (5 -5, 5 5))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 3u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(), reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[2].get(), reader_.read("MULTILINESTRING ((5 -5, 5 0), (5 0, 5 5))").get(), 0);
}

template<>
template<>
void object::test<14>()
{
    set_test_name("collection: polygon with hole — exterior and interior rings both noded");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0), (3 3, 7 3, 7 7, 3 7, 3 3)), "
        "LINESTRING (-1 5, 11 5))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals("polygon slot type", result[0]->getGeometryTypeId(), geos::geom::GEOS_MULTILINESTRING);
    ensure_equals("polygon slot parts", result[0]->getNumGeometries(), 6u);
    ensure_equals("line slot parts", result[1]->getNumGeometries(), 5u);
}

template<>
template<>
void object::test<15>()
{
    set_test_name("collection: Z and M preserved and interpolated at new nodes");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "LINESTRING ZM (0 0 0 0, 10 10 10 100), "
        "LINESTRING ZM (0 10 50 0, 10 0 50 0))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(),
        reader_.read("MULTILINESTRING ZM ((0 0 0 0, 5 5 5 50), (5 5 5 50, 10 10 10 100))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(),
        reader_.read("MULTILINESTRING ZM ((0 10 50 0, 5 5 50 0), (5 5 50 0, 10 0 50 0))").get(), 0);

    // Scalar node() still averages the two interpolated values.
    auto scalar = GeometryNoder::node(*input);
    ensure_equals_geometry_xyzm(
        scalar.get(),
        reader_.read(
            "MULTILINESTRING ZM ((0 0 0 0, 5 5 27.5 25), (5 5 27.5 25, 10 10 10 100), "
            "(0 10 50 0, 5 5 27.5 25), (5 5 27.5 25, 10 0 50 0))").get(),
        0);
}

template<>
template<>
void object::test<16>()
{
    set_test_name("collection: Z and M interpolated independently on curved members");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ("
        "LINESTRING Z (0 -1 5, 0 2 5), "
        "CIRCULARSTRING Z (-1 0 0, 0 1 10, 1 0 20))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(),
        reader_.read("MULTILINESTRING Z ((0 -1 5, 0 1 5), (0 1 5, 0 2 5))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(),
        reader_.read(
            "MULTICURVE Z ("
            "CIRCULARSTRING Z (-1 0 0, -0.7071067811865475 0.7071067811865476 5, 0 1 10), "
            "CIRCULARSTRING Z (0 1 10, 0.7071067811865476 0.7071067811865475 15, 1 0 20))").get(),
        1e-12);

    // Off-control-point crossing interpolates M along each route independently.
    auto inputM = reader_.read(
        "GEOMETRYCOLLECTION ("
        "LINESTRING M (0 0 0, 2 2 200), "
        "CIRCULARSTRING M (-1 0 0, 0 1 10, 1 0 20))");
    auto resultM = GeometryNoder::nodeCollection(*inputM);
    ensure_equals("M 1:1 mapping", resultM.size(), 2u);
    const double s = std::sqrt(0.5);
    std::ostringstream os;
    os << std::setprecision(17);
    os << "MULTILINESTRING M ((0 0 0, " << s << " " << s << " " << (100.0 * s) << "), ("
       << s << " " << s << " " << (100.0 * s) << ", 2 2 200))";
    ensure_equals_exact_geometry_xyzm(resultM[0].get(), reader_.read(os.str()).get(), 1e-12);

    os.str("");
    os << "MULTICURVE M ("
       << "CIRCULARSTRING M (-1 0 0, -0.3826834323650898 0.9238795325112867 7.5, "
       << s << " " << s << " 15), "
       << "CIRCULARSTRING M (" << s << " " << s
       << " 15, 0.9238795325112867 0.3826834323650898 17.5, 1 0 20))";
    ensure_equals_exact_geometry_xyzm(resultM[1].get(), reader_.read(os.str()).get(), 1e-12);
}

template<>
template<>
void object::test<17>()
{
    set_test_name("collection: negative gridSize requests no additional snap rounding");

    auto input = reader_.read("GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (5 0.4, 5 10))");
    auto result = GeometryNoder::nodeCollection(*input, -1.0);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(), reader_.read("MULTILINESTRING ((0 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(), reader_.read("MULTILINESTRING ((5 0.4, 5 10))").get(), 0);
}

template<>
template<>
void object::test<18>()
{
    set_test_name("collection: repeated MultiLineString member edges are preserved");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION (MULTILINESTRING ((0 0, 10 0), (0 0, 10 0)), LINESTRING (5 -5, 5 5))");
    auto result = GeometryNoder::nodeCollection(*input);

    ensure_equals("1:1 mapping", result.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        result[0].get(),
        reader_.read("MULTILINESTRING ((0 0, 5 0), (5 0, 10 0), (0 0, 5 0), (5 0, 10 0))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        result[1].get(),
        reader_.read("MULTILINESTRING ((5 -5, 5 0), (5 0, 5 5))").get(), 0);
}

template<>
template<>
void object::test<19>()
{
    set_test_name("collection: self-crossing line preserves original traversal order");

    auto input = reader_.read("LINESTRING (10 0, 0 10, 10 10, 0 0)");
    auto result = GeometryNoder::nodeCollection(*input);
    auto expected = reader_.read(
        "MULTILINESTRING ((10 0, 5 5), (5 5, 0 10, 10 10, 5 5), (5 5, 0 0))");
    ensure_equals(result.size(), 1u);
    ensure_equals_exact_geometry_xyzm(result.front().get(), expected.get(), 0);
}

template<>
template<>
void object::test<20>()
{
    set_test_name("collection: double-back path keeps distinct Z/M on each visit");

    auto input = reader_.read(
        "GEOMETRYCOLLECTION ZM (LINESTRING ZM (0 0 0 4, 10 0 10 14, 0 0 20 24), "
        "LINESTRING ZM (5 -5 100 101, 5 5 150 109))");
    auto exp0 = reader_.read(
        "MULTILINESTRING ZM ((0 0 0 4, 5 0 5 9), (5 0 5 9, 10 0 10 14), "
        "(10 0 10 14, 5 0 15 19), (5 0 15 19, 0 0 20 24))");
    auto exp1 = reader_.read(
        "MULTILINESTRING ZM ((5 -5 100 101, 5 0 125 105), (5 0 125 105, 5 5 150 109))");

    for (double gridSize : {0.0, 1.0}) {
        auto result = GeometryNoder::nodeCollection(*input, gridSize);
        ensure_equals(result.size(), 2u);
        ensure_equals_exact_geometry_xyzm(result[0].get(), exp0.get(), 0);
        ensure_equals_exact_geometry_xyzm(result[1].get(), exp1.get(), 0);
    }
}

template<>
template<>
void object::test<21>()
{
    set_test_name("collection: snap-rounding interpolates along unrounded segment and NaN ordinates");

    auto snapped = reader_.read(
        "GEOMETRYCOLLECTION M (LINESTRING M (0 0 10, 10 0 20), LINESTRING M (5 0.4 70, 5 2 72))");
    auto snappedRes = GeometryNoder::nodeCollection(*snapped, 1.0);
    ensure_equals(snappedRes.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        snappedRes[0].get(),
        reader_.read("MULTILINESTRING M ((0 0 10, 5 0 15), (5 0 15, 10 0 20))").get(), 0);
    ensure_equals_exact_geometry_xyzm(
        snappedRes[1].get(),
        reader_.read("MULTILINESTRING M ((5 0 70, 5 2 72))").get(), 0);

    auto nanInput = reader_.read(
        "GEOMETRYCOLLECTION ZM (LINESTRING ZM (0 0 NaN 3, 10 0 10 NaN), "
        "LINESTRING ZM (5 -5 100 NaN, 5 5 150 NaN))");
    auto nanExp0 = reader_.read(
        "MULTILINESTRING ZM ((0 0 NaN 3, 5 0 10 3), (5 0 10 3, 10 0 10 NaN))");
    auto nanExp1 = reader_.read(
        "MULTILINESTRING ZM ((5 -5 100 NaN, 5 0 125 NaN), (5 0 125 NaN, 5 5 150 NaN))");
    for (double gridSize : {0.0, 1.0}) {
        auto nanRes = GeometryNoder::nodeCollection(*nanInput, gridSize);
        ensure_equals(nanRes.size(), 2u);
        ensure_equals_exact_geometry_xyzm(nanRes[0].get(), nanExp0.get(), 0);
        ensure_equals_exact_geometry_xyzm(nanRes[1].get(), nanExp1.get(), 0);
    }

    // Snapping places the junction 4.75 units along the unrounded route.
    auto unrounded = reader_.read(
        "GEOMETRYCOLLECTION ZM (LINESTRING ZM (0.25 0.25 0 0, 10.25 0.25 10 100), "
        "LINESTRING ZM (5 0.4 200 220, 5 2 202 240))");
    auto unroundedRes = GeometryNoder::nodeCollection(*unrounded, 1.0);
    ensure_equals(unroundedRes.size(), 2u);
    ensure_equals_exact_geometry_xyzm(
        unroundedRes[0].get(),
        reader_.read(
            "MULTILINESTRING ZM ((0 0 0 0, 5 0 4.75 47.5), (5 0 4.75 47.5, 10 0 10 100))").get(),
        0);
    ensure_equals_exact_geometry_xyzm(
        unroundedRes[1].get(),
        reader_.read("MULTILINESTRING ZM ((5 0 200 220, 5 2 202 240))").get(), 0);
}

template<>
template<>
void object::test<22>()
{
    set_test_name("collection: snap-rounding keeps outgoing M across duplicate XY vertices");

    auto fwd = reader_.read(
        "GEOMETRYCOLLECTION M (LINESTRING M (0 0 0, 0 0 100, 10 0 110), "
        "LINESTRING M (5 0.4 70, 5 2 72))");
    auto fwdClean = reader_.read(
        "GEOMETRYCOLLECTION M (LINESTRING M (0 0 100, 10 0 110), "
        "LINESTRING M (5 0.4 70, 5 2 72))");
    auto fwdRes = GeometryNoder::nodeCollection(*fwd, 1.0);
    auto fwdCleanRes = GeometryNoder::nodeCollection(*fwdClean, 1.0);
    ensure_equals_exact_geometry_xyzm(fwdRes[0].get(), fwdCleanRes[0].get(), 0);
    ensure_equals_exact_geometry_xyzm(
        fwdRes[0].get(),
        reader_.read("MULTILINESTRING M ((0 0 100, 5 0 105), (5 0 105, 10 0 110))").get(), 0);

    auto rev = reader_.read(
        "GEOMETRYCOLLECTION M (LINESTRING M (10 0 110, 0 0 100, 0 0 0), "
        "LINESTRING M (5 0.4 70, 5 2 72))");
    auto revClean = reader_.read(
        "GEOMETRYCOLLECTION M (LINESTRING M (10 0 110, 0 0 100), "
        "LINESTRING M (5 0.4 70, 5 2 72))");
    auto revRes = GeometryNoder::nodeCollection(*rev, 1.0);
    auto revCleanRes = GeometryNoder::nodeCollection(*revClean, 1.0);
    ensure_equals_exact_geometry_xyzm(revRes[0].get(), revCleanRes[0].get(), 0);
    ensure_equals_exact_geometry_xyzm(
        revRes[0].get(),
        reader_.read("MULTILINESTRING M ((10 0 110, 5 0 105), (5 0 105, 0 0 100))").get(), 0);
}

template<>
template<>
void object::test<23>()
{
    set_test_name("collection: distant or empty arc does not break collinear linear splits");

    auto linearOnly = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (2 0, 8 0))");
    auto withArc = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (2 0, 8 0), "
        "CIRCULARSTRING (20 0, 21 1, 22 0))");
    auto withEmptyArc = reader_.read(
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 10 0), LINESTRING (2 0, 8 0), "
        "CIRCULARSTRING EMPTY)");

    auto rLinear = GeometryNoder::nodeCollection(*linearOnly);
    auto rArc = GeometryNoder::nodeCollection(*withArc);
    auto rEmpty = GeometryNoder::nodeCollection(*withEmptyArc);

    auto exp0 = reader_.read("MULTILINESTRING ((0 0, 2 0), (2 0, 8 0), (8 0, 10 0))");
    auto exp1 = reader_.read("MULTILINESTRING ((2 0, 8 0))");

    ensure_equals_exact_geometry_xyzm(rLinear[0].get(), exp0.get(), 0);
    ensure_equals_exact_geometry_xyzm(rArc[0].get(), exp0.get(), 0);
    ensure_equals_exact_geometry_xyzm(rEmpty[0].get(), exp0.get(), 0);
    ensure_equals_exact_geometry_xyzm(rLinear[1].get(), exp1.get(), 0);
    ensure_equals_exact_geometry_xyzm(rArc[1].get(), exp1.get(), 0);
    ensure_equals_exact_geometry_xyzm(rEmpty[1].get(), exp1.get(), 0);
}

} // namespace tut
