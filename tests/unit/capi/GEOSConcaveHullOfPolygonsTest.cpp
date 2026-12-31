
#include <tut/tut.hpp>
// geos
#include <geos_c.h>
// std

#include "capi_test_utils.h"

namespace tut {
//
// Test Group
//

// Common data used in test cases.
struct test_capigeoshullofpolygons_data : public capitest::utility {
};

typedef test_group<test_capigeoshullofpolygons_data> group;
typedef group::object object;

group test_capigeoshullofpolygons_group("capi::GEOSConcaveHullOfPolygons");

//
// Test Cases
//


template<>
template<>
void object::test<1>()
{
    input_ = fromWKT("POLYGON EMPTY");
    geom1_ = GEOSConcaveHullOfPolygons(input_, 0.7, false, false);
    ensure(nullptr != geom1_);
    expected_ = fromWKT("POLYGON EMPTY");
    ensure_geometry_equals(geom1_, expected_);
}

template<>
template<>
void object::test<2>()
{
    input_ = fromWKT("MULTIPOLYGON(((0 0, 0 1, 1 1, 1 0, 0 0)))");
    geom1_ = GEOSConcaveHullOfPolygons(input_, 0.7, false, false);
    ensure(nullptr != geom1_);
    expected_ = fromWKT("MULTIPOLYGON(((0 0, 0 1, 1 1, 1 0, 0 0)))");
    ensure_geometry_equals(geom1_, expected_);
}

template<>
template<>
void object::test<3>()
{
    set_test_name("curved inputs");
    useContext();

    input_ = fromWKT("MULTISURFACE ("
        "CURVEPOLYGON (CIRCULARSTRING (0 0, 1 1, 2 0, 1 -1, 0 0)),"
        "CURVEPOLYGON (CIRCULARSTRING (4 0, 5 1, 6 0, 5 -1, 4 0)),"
        "CURVEPOLYGON (CIRCULARSTRING (2 2, 3 3, 4 2, 3 1, 2 2))"
    ")");
    ensure(input_ != nullptr);

    printf("%s", toWKT(input_).c_str());

    result_ = GEOSConcaveHullOfPolygons_r(ctxt_, input_, 0.7, false, false);
    ensure("curved geometry not supported", result_ == nullptr);

    useCurveConversion();

    result_ = GEOSConcaveHullOfPolygons_r(ctxt_, input_, 0.3, false, false);
    ensure(result_);

    ensure_equals(GEOSGeomTypeId_r(ctxt_, result_), GEOS_POLYGON);
}
  
template<>
template<>
void object::test<4>()
{
    input_ = fromWKT("POLYGON((0 0, 0 0, 0 0))");
    result_ = GEOSConcaveHullOfPolygons(input_, 0.7, false, false);
    ensure(GEOSisEmpty(result_));
}

template<>
template<>
void object::test<5>()
{
    set_test_name("concave hull stays connected at every ratio");

    input_ = fromWKT(
        "MULTIPOLYGON (((0 0, 1 0, 2 1, 1 1, 0 0)), "
        "((8 2, 8 4, 10 4, 10 2, 8 2)), "
        "((4 9, 5 9, 5 8, 4 8, 4 9)))");
    for (double ratio : {0.47, 0.25, 0.0}) {
        result_ = GEOSConcaveHullOfPolygons(input_, ratio, false, false);
        ensure(result_ != nullptr);
        ensure_equals(GEOSGeomTypeId(result_), GEOS_POLYGON);
        ensure_equals(GEOSisValid(result_), 1);
        ensure_equals(GEOSCovers(result_, input_), 1);
        GEOSGeom_destroy(result_);
        result_ = nullptr;
    }
}

} // namespace tut

