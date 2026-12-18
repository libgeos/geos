#include <tut/tut.hpp>
// geos
#include <geos_c.h>

#include "capi_test_utils.h"

namespace tut {
//
// Test Group
//

struct test_geosdifference_data : public capitest::utility {};

typedef test_group<test_geosdifference_data> group;
typedef group::object object;

group test_geosdifference("capi::GEOSDifference");

template<>
template<>
void object::test<1>()
{
    geom1_ = fromWKT("LINESTRING (2 8, 10 8)");
    geom2_ = fromWKT("LINESTRING (4 8, 6 8)");

    GEOSSetSRID(geom1_, 4326);

    result_ = GEOSDifference(geom1_, geom2_);
    ensure(result_);

    ensure_geometry_equals(result_, "MULTILINESTRING ((6 8, 10 8), (2 8, 4 8))");
    ensure_equals(GEOSGetSRID(geom1_), GEOSGetSRID(result_));
}

/**
* Mixed GeometryCollection types permitted at a high-level
*/
template<>
template<>
void object::test<2>() {
    GEOSGeometry* a = GEOSGeomFromWKT("GEOMETRYCOLLECTION (POINT (51 -1), LINESTRING (52 -1, 49 2))");
    GEOSGeometry* b = GEOSGeomFromWKT("POINT (2 3)");

    ensure(a);
    ensure(b);

    GEOSGeometry* ab = GEOSDifference(a, b);
    GEOSGeometry* ba = GEOSDifference(b, a);

    ensure(ab);
    ensure(ba);

    ensure_geometry_equals(ab, a);
    ensure_geometry_equals(ba, b);

    GEOSGeom_destroy(a);
    GEOSGeom_destroy(b);
    GEOSGeom_destroy(ab);
    GEOSGeom_destroy(ba);
}

template<>
template<>
void object::test<3>()
{
    set_test_name("curved inputs");

    geom1_ = fromWKT("CIRCULARSTRING (0 0, 1 1, 2 0)");
    geom2_ = fromWKT("LINESTRING (1 0, 2 1)");

    GEOSSetSRID_r(ctxt_, geom1_, 4326);

    result_ = GEOSDifference(geom1_, geom2_);
    ensure(result_);

    expected_ = fromWKT("CIRCULARSTRING (0 0, 0.6173165676 0.9238795325, 1.7071067812 0.7071067812, 1.9238795325 0.3826834324, 2 0)");

    ensure_geometry_equals(result_, expected_, 1e-8);
}

template<>
template<>
void object::test<4>()
{
    set_test_name("progress reporting");
    // GEOSDifference does not actually implement progress reporting, but our callback will automatically be
    // called at 100% by the C API "DefaultProgress" handler.

    useContext();

    geom1_ = fromWKT("POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0))");
    geom2_ = fromWKT("POLYGON ((5 5, 5 7, 7 7, 7 5, 5 5))");

    std::vector<double> fracs;

    auto progress = [](double f, const char*, void* userData) {
        static_cast<std::vector<double>*>(userData)->push_back(f);
    };

    GEOSContext_setProgressCallback_r(ctxt_, progress, &fracs);
    result_ = GEOSDifference_r(ctxt_, geom1_, geom2_);

    ensure_equals(fracs.size(), 1u);
    ensure_equals(fracs[0], 1.0);
}

template<>
template<>
void object::test<5>()
{
    set_test_name("curved input is not linearized when CurveToLineParams registered with a context");
    useContext();

    geom1_ = fromWKT("CIRCULARSTRING (0 0, 1 1, 2 0)");
    geom2_ = fromWKT("POINT (2 0)");

    GEOSCurveToLineParams_setMaxStepDegrees_r(ctxt_, curveToLineParams_, 45);
    GEOSContext_setCurveToLineParams_r(ctxt_, curveToLineParams_);

    result_ = GEOSDifference_r(ctxt_, geom1_, geom2_);

    ensure_geometry_equals(result_, geom1_, 1e-8);
}

template<>
template<>
void object::test<6>()
{
    set_test_name("a line removes points from a mixed collection");
    geom1_ = fromWKT("GEOMETRYCOLLECTION (LINESTRING (0 4, 2 4), MULTIPOINT ((0 0), (1 0), (0 2)))");
    geom2_ = fromWKT("LINESTRING (0 0, 2 0)");
    expected_ = fromWKT("GEOMETRYCOLLECTION (LINESTRING (0 4, 2 4), POINT (0 2))");
    result_ = GEOSDifference(geom1_, geom2_);
    ensure_geometry_equals(result_, expected_);
}

template<>
template<>
void object::test<7>()
{
    set_test_name("a line in a mixed collection removes a point");
    geom1_ = fromWKT("POINT (1 0)");
    geom2_ = fromWKT("GEOMETRYCOLLECTION (LINESTRING (0 0, 2 0), POLYGON ((5 5, 6 5, 6 6, 5 5)))");
    expected_ = fromWKT("POINT EMPTY");
    result_ = GEOSDifference(geom1_, geom2_);
    ensure_geometry_equals(result_, expected_);
}

} // namespace tut

