//
// Test Suite for geos::operation::geounion::UnaryUnionOp class.

// tut
#include <tut/tut.hpp>
// geos
#include <geos/operation/union/UnaryUnionOp.h>
#include <geos/operation/overlayng/UnaryUnionNG.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/PrecisionModel.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/Point.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKTWriter.h>
// std
#include <memory>
#include <string>
#include <vector>
#include <iostream>

namespace tut {
//
// Test Group
//

// Common data used by tests
struct test_unaryuniontest_data {
    typedef geos::geom::GeometryFactory GeometryFactory;
    GeometryFactory::Ptr gf;
    geos::io::WKTReader wktreader;
    geos::io::WKTWriter wktwriter;

    typedef geos::geom::Geometry::Ptr GeomPtr;
    typedef geos::geom::Geometry Geom;
    typedef geos::operation::geounion::UnaryUnionOp UnaryUnionOp;

    test_unaryuniontest_data()
        : gf(GeometryFactory::create()),
          wktreader(gf.get())
    {
    }

    void
    delAll(std::vector<Geom*>& geoms)
    {
        for(std::size_t i = 0; i < geoms.size(); ++i) {
            delete geoms[i];
        }
    }

    GeomPtr
    readWKT(const std::string& inputWKT)
    {
        return GeomPtr(wktreader.read(inputWKT));
    }

    void
    readWKT(const char* const* inputWKT, std::vector<Geom*>& geoms)
    {
        for(const char* const* ptr = inputWKT; *ptr; ++ptr) {
            geoms.push_back(readWKT(*ptr).release());
        }
    }

    static GeomPtr
    normalize(const Geom& g)
    {
        GeomPtr g2(g.clone());
        g2->normalize();
        return g2;
    }

    bool
    isEqual(const Geom& a, const Geom& b)
    {
        using std::cout;
        using std::endl;
        GeomPtr a2 = normalize(a);
        GeomPtr b2 = normalize(b);
        bool eq = a2->equalsIdentical(b2.get());
        if(! eq) {
            cout << "EXPECTED: " << wktwriter.write(a2.get()) << endl;
            cout << "OBTAINED: " << wktwriter.write(b2.get()) << endl;
        }
        return eq;
    }

    void
    doTest(const char* const* inputWKT, const std::string& expectedWKT)
    {
        std::vector<Geom*> geoms;
        readWKT(inputWKT, geoms);

        GeomPtr result;
        if(geoms.empty()) {
            result = UnaryUnionOp::Union(geoms, *gf);
        }
        else {
            result = UnaryUnionOp::Union(geoms);
        }

        bool ok = isEqual(*readWKT(expectedWKT), *result);
        delAll(geoms);

        ensure(ok);
    }

};

typedef test_group<test_unaryuniontest_data> group;
typedef group::object object;

group test_unaryuniontest_group("geos::operation::geounion::UnaryUnionOp");

template<>
template<>
void object::test<1>
()
{
    static char const* const geoms[] = { nullptr };
    doTest(geoms, "GEOMETRYCOLLECTION EMPTY");
}

template<>
template<>
void object::test<2>
()
{
    static char const* const geoms[] = {
        "POINT (1 1)", "POINT (2 2)",
        nullptr
    };
    doTest(geoms, "MULTIPOINT ((1 1), (2 2))");
}

template<>
template<>
void object::test<3>
()
{
    static char const* const geoms[] = {
        "GEOMETRYCOLLECTION (POLYGON ((0 0, 0 90, 90 90, 90 0, 0 0)),   POLYGON ((120 0, 120 90, 210 90, 210 0, 120 0)),  LINESTRING (40 50, 40 140),  LINESTRING (160 50, 160 140),  POINT (60 50),  POINT (60 140),  POINT (40 140))",
        nullptr
    };
    doTest(geoms,
           "GEOMETRYCOLLECTION (POINT (60 140),   LINESTRING (40 90, 40 140), LINESTRING (160 90, 160 140), POLYGON ((0 0, 0 90, 40 90, 90 90, 90 0, 0 0)), POLYGON ((120 0, 120 90, 160 90, 210 90, 210 0, 120 0)))");
}

template<>
template<>
void object::test<4>
()
{
    static char const* const geoms[] = {
        "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0))",
        "MULTIPOLYGON (((20 0, 20 10, 40 10, 40 0, 20 0)),((5 5, 5 8, 8 8, 8 5, 5 5)))",
        "POINT (5 5)",
        "POINT (-5 5)",
        "LINESTRING (-10 -10, -10 0, -10 20)",
        "LINESTRING (-10 2, 10 2)",
        nullptr
    };
    doTest(geoms,
           "GEOMETRYCOLLECTION (POLYGON ((0 0, 0 2, 0 10, 10 10, 10 2, 10 0, 0 0)), POLYGON ((20 0, 20 10, 40 10, 40 0, 20 0)), LINESTRING (-10 -10, -10 0, -10 2), LINESTRING (-10 2, 0 2), LINESTRING (-10 2, -10 20), POINT (-5 5))");

}

template<>
template<>
void object::test<5>
()
{
    static char const* const geoms[] = {
        "LINESTRING (40 60, 120 110)",
        "POINT (120 110)",
        "POINT (40 60)",
        "POINT (100 70)",
        "POINT (80 50)",
        nullptr
    };
    doTest(geoms, "GEOMETRYCOLLECTION (POINT (80 50), POINT (100 70), LINESTRING (40 60, 120 110))");
}

template<>
template<>
void object::test<6>
()
{
    set_test_name("non-simple LineString");

    static char const* const geoms[] = {
        "LINESTRING (0 0, 10 0, 5 -5, 5 5)",
        nullptr
    };
    doTest(geoms, "MULTILINESTRING ((0 0, 5 0), (5 0, 10 0, 5 -5, 5 0), (5 0, 5 5))");
}

template<>
template<>
void object::test<7>
()
{
    static char const* const geoms[] = {
        "LINESTRING EMPTY",
        nullptr
    };
    doTest(geoms, "LINESTRING EMPTY");
}

template<>
template<>
void object::test<8>() {
    static char const* const geoms[] = {
        "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0))",
        "POINT M (12 13 14)",
        "POINT Z (12 13 8)",
        "POINT M (12 13 16)",
        nullptr
    };

    doTest(geoms, "GEOMETRYCOLLECTION (POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0)), POINT M (12 13 14))");
}

template<>
template<>
void object::test<9>()
{
    set_test_name("zero-length LineString is retained as a point");

    static char const* const geoms[] = {
        "GEOMETRYCOLLECTION (POLYGON EMPTY, POINT EMPTY, LINESTRING (10 10, 10 10), POINT (1 1))",
        nullptr
    };
    doTest(geoms, "MULTIPOINT ((1 1), (10 10))");
}

template<>
template<>
void object::test<10>()
{
    set_test_name("zero-length LineString on another line is absorbed");

    static char const* const geoms[] = {
        "MULTILINESTRING ((0 0, 0 0), (0 0, 2 0))",
        nullptr
    };
    doTest(geoms, "LINESTRING (0 0, 2 0)");
}

template<>
template<>
void object::test<11>()
{
    set_test_name("zero-length CircularString ZM preserves Z and M");

    static char const* const geoms[] = {
        "GEOMETRYCOLLECTION (CIRCULARSTRING ZM (10 10 7 9, 10 10 7 9, 10 10 7 9), POINT ZM (1 1 2 3))",
        nullptr
    };
    doTest(geoms, "MULTIPOINT ZM ((1 1 2 3), (10 10 7 9))");
}

template<>
template<>
void object::test<12>()
{
    set_test_name("zero-length CompoundCurve is retained as a point");

    static char const* const geoms[] = {
        "GEOMETRYCOLLECTION (COMPOUNDCURVE ((10 10, 10 10), CIRCULARSTRING (10 10, 10 10, 10 10)), POINT (1 1))",
        nullptr
    };
    doTest(geoms, "MULTIPOINT ((1 1), (10 10))");
}

template<>
template<>
void object::test<13>()
{
    set_test_name("empty line sibling dropped when zero-length line yields a point");

    static char const* const geoms[] = {
        "MULTILINESTRING (EMPTY, (10 10, 10 10))",
        nullptr
    };
    doTest(geoms, "POINT (10 10)");
}

template<>
template<>
void object::test<14>()
{
    set_test_name("zero-length line with non-collinear CircularString");

    static char const* const retained[] = {
        "GEOMETRYCOLLECTION (CIRCULARSTRING (0 0, 1 1, 2 0), LINESTRING (10 10, 10 10))",
        nullptr
    };
    doTest(retained, "GEOMETRYCOLLECTION (POINT (10 10), CIRCULARSTRING (0 0, 1 1, 2 0))");

    static char const* const absorbed[] = {
        "GEOMETRYCOLLECTION (CIRCULARSTRING (0 0, 1 1, 2 0), LINESTRING (1 1, 1 1))",
        nullptr
    };
    doTest(absorbed, "CIRCULARSTRING (0 0, 1 1, 2 0)");
}

template<>
template<>
void object::test<15>()
{
    set_test_name("standalone zero-length LineString returns Point preserving Z and M");

    static char const* const xy[] = {
        "LINESTRING (10 10, 10 10)",
        nullptr
    };
    doTest(xy, "POINT (10 10)");

    static char const* const zm[] = {
        "LINESTRING ZM (10 10 7 9, 10 10 7 9)",
        nullptr
    };
    doTest(zm, "POINT ZM (10 10 7 9)");
}

template<>
template<>
void object::test<16>()
{
    set_test_name("a collapsed curve does not replace a coincident point's Z and M");

    static char const* const geoms[] = {
        "MULTILINESTRING ((1 1, 1 1), (0 0, 2 0))",
        "POINT ZM (1 1 7 9)",
        nullptr
    };
    doTest(geoms, "GEOMETRYCOLLECTION (POINT ZM (1 1 7 9), LINESTRING (0 0, 2 0))");

    static char const* const measured[] = {
        "POINT M (1 1 9)",
        "LINESTRING Z (1 1 7, 1 1 7)",
        nullptr
    };
    doTest(measured, "POINT M (1 1 9)");

    // 17+ coincident coordinates would trigger unstable std::sort in OverlayMixedPoints
    std::vector<std::string> manyWkts(16, "LINESTRING ZM (1 1 2 3, 1 1 2 3)");
    manyWkts.push_back("POINT ZM (1 1 7 9)");
    std::vector<Geom*> manyGeoms;
    for (const auto& w : manyWkts) {
        manyGeoms.push_back(readWKT(w).release());
    }
    GeomPtr manyResult = UnaryUnionOp::Union(manyGeoms);
    bool manyOk = isEqual(*readWKT("POINT ZM (1 1 7 9)"), *manyResult);
    delAll(manyGeoms);
    ensure(manyOk);

    // Fixed-grid collision: explicit point still wins over collapsed curve
    GeomPtr fixedGeom = readWKT(
        "GEOMETRYCOLLECTION (LINESTRING ZM (1.01 1.01 2 3, 1.01 1.01 2 3), POINT ZM (1 1 7 9))");
    geos::geom::PrecisionModel fixedPM(1.0);
    GeomPtr fixedResult = geos::operation::overlayng::UnaryUnionNG::Union(fixedGeom.get(), fixedPM);
    ensure(isEqual(*readWKT("POINT ZM (1 1 7 9)"), *fixedResult));
}

template<>
template<>
void object::test<17>()
{
    set_test_name("zero-length line with MultiCurve and CurvePolygon");

    static char const* const multiCurve[] = {
        "MULTICURVE (CIRCULARSTRING (-5 0, 0 5, 5 0), (0 0, 5 5), (10 10, 10 10), (0 5, 0 5))",
        nullptr
    };
    doTest(multiCurve,
        "GEOMETRYCOLLECTION (POINT (10 10), "
        "CIRCULARSTRING (3.5355339059327378 3.5355339059327378, 4.619397662556434 1.913417161825449, 5 0), "
        "CIRCULARSTRING (-5 0, -1.9134171618254485 4.619397662556434, 3.5355339059327378 3.5355339059327378), "
        "LINESTRING (3.5355339059327378 3.5355339059327378, 5 5), "
        "LINESTRING (0 0, 3.5355339059327378 3.5355339059327378))");

    static char const* const curvePoly[] = {
        "GEOMETRYCOLLECTION (CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (0 0, 2 2, 4 0), (4 0, 0 0))), "
        "LINESTRING (10 10, 10 10), LINESTRING (2 1, 2 1))",
        nullptr
    };
    doTest(curvePoly,
        "GEOMETRYCOLLECTION (POINT (10 10), "
        "CURVEPOLYGON (COMPOUNDCURVE (CIRCULARSTRING (0 0, 2 2, 4 0), (4 0, 0 0))))");

    static char const* const emptySibling[] = {
        "GEOMETRYCOLLECTION (POINT (1 1), LINESTRING EMPTY)",
        nullptr
    };
    doTest(emptySibling, "GEOMETRYCOLLECTION (POINT (1 1), LINESTRING EMPTY)");
}

} // namespace tut

