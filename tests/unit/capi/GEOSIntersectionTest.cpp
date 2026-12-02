//
// Test Suite for C-API GEOSintersection

#include "capi_test_utils.h"


namespace tut {
//
// Test Group
//

// Common data used in test cases.
struct test_capigeosintersection_data : public capitest::utility
{
    test_capigeosintersection_data() {
    }
};

typedef test_group<test_capigeosintersection_data> group;
typedef group::object object;

group test_capigeosintersection_group("capi::GEOSIntersection");

//
// Test Cases
//

template<>
template<>
void object::test<1>
()
{
    geom1_ = GEOSGeomFromWKT("POLYGON EMPTY");
    geom2_ = GEOSGeomFromWKT("POLYGON EMPTY");

    ensure(nullptr != geom1_);
    ensure(nullptr != geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);
    ensure(nullptr != geom3_);
    ensure_geometry_equals(geom3_, "POLYGON EMPTY");
}

template<>
template<>
void object::test<2>
()
{
    geom1_ = GEOSGeomFromWKT("POLYGON((1 1,1 5,5 5,5 1,1 1))");
    geom2_ = GEOSGeomFromWKT("POINT(2 2)");

    ensure(nullptr != geom1_);
    ensure(nullptr != geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);
    ensure(nullptr != geom3_);
    ensure_geometry_equals(geom3_, "POINT (2 2)");
}

template<>
template<>
void object::test<3>
()
{
    geom1_ = GEOSGeomFromWKT("MULTIPOLYGON(((0 0,0 10,10 10,10 0,0 0)))");
    geom2_ = GEOSGeomFromWKT("POLYGON((-1 1,-1 2,2 2,2 1,-1 1))");
    expected_ = GEOSGeomFromWKT("POLYGON ((0 1, 0 2, 2 2, 2 1, 0 1))");

    ensure(nullptr != geom1_);
    ensure(nullptr != geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);

    ensure(nullptr != geom3_);
    ensure_geometry_equals(geom3_, expected_, 0.1);
}

/* See http://trac.osgeo.org/geos/ticket/719 */
template<>
template<>
void object::test<4>
()
{
    geom1_ = GEOSGeomFromWKT("MULTIPOLYGON(((0 0,5 10,10 0,0 0),(1 1,1 2,2 2,2 1,1 1),(100 100,100 102,102 102,102 100,100 100)))");
    geom2_ = GEOSGeomFromWKT("POLYGON((0 1,0 2,10 2,10 1,0 1))");

    ensure(nullptr != geom1_);
    ensure(nullptr != geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);
    GEOSNormalize(geom3_);

    ensure(nullptr != geom3_);

    expected_ = GEOSGeomFromWKT("GEOMETRYCOLLECTION (LINESTRING (1 2, 2 2), LINESTRING (2 1, 1 1), POLYGON ((0.5 1, 1 2, 1 1, 0.5 1)), POLYGON ((9 2, 9.5 1, 2 1, 2 2, 9 2)))");
    GEOSNormalize(expected_);
    ensure(GEOSEqualsExact(expected_, geom3_, 0.00001));
}

// https://trac.osgeo.org/geos/ticket/1134
template<>
template<>
void object::test<5>
()
{
    geom1_ = GEOSGeomFromWKT("LINESTRING (nan 0.0000000000000000, 0.0000000000000000 1.0000000000000000, 1.0000000000000000 1.0000000000000000, 1.0000000000000000 0.0000000000000000, nan 0.0000000000000000)");
    geom2_ = GEOSGeomFromWKT("POLYGON ((-86060443046427184.0000000000000000 20820223.5124294497072697, -86060443046427184.0000000000000000 -20820223.5124294497072697, -86060443004786720.0000000000000000 -20820223.5124294497072697, -86060443004786720.0000000000000000 20820223.5124294497072697, -86060443046427184.0000000000000000 20820223.5124294497072697))");

    ensure(geom1_);
    ensure(geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);
    // No memory leaked
}

// https://trac.osgeo.org/geos/ticket/1134
template<>
template<>
void object::test<6>
()
{
    geom1_ = GEOSGeomFromWKT("LINESTRING (nan 0.0000000000000000, 0.0000000000000000 nan)");
    geom2_ = GEOSGeomFromWKT("POLYGON ((-86060443046427184.0000000000000000 20820223.5124294497072697, -86060443046427184.0000000000000000 -20820223.5124294497072697, -86060443004786720.0000000000000000 -20820223.5124294497072697, -86060443004786720.0000000000000000 20820223.5124294497072697, -86060443046427184.0000000000000000 20820223.5124294497072697))");

    ensure(geom1_);
    ensure(geom2_);

    geom3_ = GEOSIntersection(geom1_, geom2_);
    // No memory leaked
}

// https://github.com/libgeos/geos/pull/790
template<>
template<>
void object::test<7>
()
{
    geom1_ = GEOSGeomFromWKT("POLYGON ((1 0, 1 1, 0 1, 0 0, 1 0))");
    geom2_ = GEOSGeomFromWKT("POLYGON ((1 2, 1 3, 0 3, 0 2, 1 2))");

    result_ = GEOSIntersection(geom1_, geom2_);

#ifdef FE_INVALID
    ensure(!std::fetestexcept(FE_INVALID));
#endif
}

template<>
template<>
void object::test<8>()
{
    set_test_name("curved input");

    geom1_ = fromWKT("CIRCULARSTRING (0 0, 1 1, 2 0)");
    geom2_ = fromWKT("LINESTRING (1 0, 2 1)");

    result_ = GEOSIntersection(geom1_, geom2_);
    ensure(result_);

    expected_ = fromWKT("POINT (1.7071067812 0.7071067812)");
    ensure_geometry_equals(result_, expected_, 1e-8);
}

// https://github.com/libgeos/geos/issues/1074
// Make sure no crash occurs when LineIntersector has mixed-dimensionality
// inputs and substitutes a segment endpoint for intersection point
template<>
template<>
void object::test<9>()
{
    geom1_ = fromWKT("GEOMETRYCOLLECTION(POINT(0 0 59.083333333333336), POINT(1 1 59.083333333333336), LINESTRING(2 4 111 1, 2 223 22 2), POLYGON((42 -2.222222223222222e+155 111 1, 2 3 1 1, 2 4 111 NaN, 42 -2.222222223222222e+155 111 NaN)), POLYGON((2.2222222212222224e+149 4 111 1, 42 -2.222222222222222e+149 22 2, 2 4 111 1, 22 2222222222222223 22 NaN, 2.2222222212222224e+149 4 111 NaN)))");
    geom2_ = fromWKT("LINESTRING (1.6409301755752343e+149 -5.298190649085575e+148, 1.6666666660752404e+149 -5.55555555396982e+148)");

    result_ = GEOSIntersection(geom1_, geom2_);
    ensure(result_ != nullptr);
    ensure("HasZ", GEOSHasZ(result_));
    ensure("HasM", GEOSHasM(result_));
}

template<>
template<>
void object::test<10>()
{
    set_test_name("curved input is not linearized when CurveToLineParams registered with a context");
    useContext();

    geom1_ = fromWKT("CIRCULARSTRING (0 0, 1 1, 2 0)");
    geom2_ = fromWKT("POLYGON ((0 0, 2 0, 2 2, 0 2, 0 0))");

    GEOSCurveToLineParams_setMaxStepDegrees_r(ctxt_, curveToLineParams_, 45);
    GEOSContext_setCurveToLineParams_r(ctxt_, curveToLineParams_);

    result_ = GEOSIntersection_r(ctxt_, geom1_, geom2_);

    ensure_geometry_equals(result_, geom1_, 1e-8);
}

// https://github.com/libgeos/geos/issues/1632
template<>
template<>
void object::test<11>()
{
    set_test_name("overlay ignores empty members of another dimension");

    struct Operation {
        decltype(&GEOSIntersection) floating;
        decltype(&GEOSIntersectionPrec) fixed;
        const char* expected;
    };
    const Operation operations[] = {
        {GEOSIntersection, GEOSIntersectionPrec, "POINT (0 0)"},
        {GEOSUnion, GEOSUnionPrec, "LINESTRING (0 0, 2 0)"},
        {GEOSSymDifference, GEOSSymDifferencePrec, "LINESTRING (0 0, 2 0)"},
        {GEOSDifference, GEOSDifferencePrec, "POINT EMPTY"},
    };
    const char* inputs[] = {
        "GEOMETRYCOLLECTION (MULTILINESTRING EMPTY, MULTIPOINT ((0 0)))",
        "GEOMETRYCOLLECTION (POLYGON EMPTY, POINT (0 0))",
        "GEOMETRYCOLLECTION (GEOMETRYCOLLECTION (MULTIPOLYGON EMPTY, POINT (0 0)), LINESTRING EMPTY)",
    };
    const char* line = "LINESTRING (0 0, 2 0)";
    geom2_ = fromWKT(line);
    auto verify = [this](GEOSGeometry* actual, const char* expected) {
        result_ = actual;
        ensure(result_ != nullptr);
        ensure_geometry_equals(result_, expected);
        GEOSGeom_destroy(result_);
        result_ = nullptr;
    };
    for (const auto* input : inputs) {
        geom1_ = fromWKT(input);
        for (const auto& operation : operations) {
            verify(operation.floating(geom1_, geom2_), operation.expected);
            verify(operation.fixed(geom1_, geom2_, 0.5), operation.expected);
        }
        verify(GEOSDifference(geom2_, geom1_), line);
        verify(GEOSDifferencePrec(geom2_, geom1_, 0.5), line);
        GEOSGeom_destroy(geom1_);
        geom1_ = nullptr;
    }
}

template<>
template<>
void object::test<12>()
{
    set_test_name("same-dimension empty collection members preserve Z and M");

    geom2_ = fromWKT("LINESTRING ZM (0 2 5 7, 2 2 5 9)");
    const char* inputs[] = {
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 3 0), LINESTRING ZM EMPTY)",
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 3 0), LINESTRING ZM EMPTY, POINT EMPTY)",
        "GEOMETRYCOLLECTION (LINESTRING (0 0, 3 0), GEOMETRYCOLLECTION (LINESTRING ZM EMPTY, POINT EMPTY))",
    };

    auto verify = [this](GEOSGeometry* actual) {
        result_ = actual;
        ensure(result_ != nullptr);
        ensure(GEOSisEmpty(result_) == 1);
        ensure(GEOSHasZ(result_) == 1);
        ensure(GEOSHasM(result_) == 1);
        GEOSGeom_destroy(result_);
        result_ = nullptr;
    };
    for (const auto* input : inputs) {
        geom1_ = fromWKT(input);
        verify(GEOSIntersection(geom1_, geom2_));
        verify(GEOSIntersectionPrec(geom1_, geom2_, 0.5));
        GEOSGeom_destroy(geom1_);
        geom1_ = nullptr;
    }
}

} // namespace tut

