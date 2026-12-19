//
// Test Suite for C-API GEOSNodeCollection

#include <tut/tut.hpp>
// geos
#include <geos_c.h>

#include "capi_test_utils.h"

#include <cfloat>
#include <limits>

namespace tut {

struct test_capigeosnodecollection_data : public capitest::utility {};

typedef test_group<test_capigeosnodecollection_data> group;
typedef group::object object;

group test_capigeosnodecollection_group("capi::GEOSNodeCollection");

template<>
template<>
void object::test<1>()
{
    set_test_name("smoke test preserves 1:1 member slots and mixed types");

    input_ = fromWKT(
        "GEOMETRYCOLLECTION ("
        "LINESTRING (-5 5, 15 5), "
        "POLYGON ((0 0, 10 0, 10 10, 0 10, 0 0)), "
        "POINT (3 3))");
    result_ = GEOSNodeCollection(input_, 0.0);
    ensure(result_ != nullptr);

    expected_ = fromWKT(
        "GEOMETRYCOLLECTION ("
        "MULTILINESTRING ((-5 5, 0 5), (0 5, 10 5), (10 5, 15 5)), "
        "MULTILINESTRING ((0 0, 10 0, 10 5), (10 5, 10 10, 0 10, 0 5), (0 5, 0 0)), "
        "MULTILINESTRING EMPTY)");
    ensure_geometry_equals_identical(result_, expected_);
}

template<>
template<>
void object::test<2>()
{
    set_test_name("GEOSNodeCollection_r preserves SRID, direction, and snap rounding");

    useContext();
    input_ = fromWKT(
        "GEOMETRYCOLLECTION (LINESTRING (1 2, 1.1 2), "
        "LINESTRING (10 0, 0 0, 10 0), LINESTRING (5 0.4, 5 1))");
    GEOSSetSRID_r(ctxt_, input_, 3857);
    result_ = GEOSNodeCollection_r(ctxt_, input_, 1.0);
    ensure(result_ != nullptr);
    ensure_equals(GEOSGetSRID_r(ctxt_, result_), 3857);

    expected_ = fromWKT(
        "GEOMETRYCOLLECTION (MULTILINESTRING EMPTY, "
        "MULTILINESTRING ((10 0, 5 0), (5 0, 0 0), (0 0, 5 0), (5 0, 10 0)), "
        "MULTILINESTRING ((5 0, 5 1)))");
    ensure_geometry_equals_identical(result_, expected_);
}

template<>
template<>
void object::test<3>()
{
    set_test_name("empty collection and single atomic inputs");

    input_ = fromWKT("GEOMETRYCOLLECTION EMPTY");
    result_ = GEOSNodeCollection(input_, 0.0);
    ensure(result_ != nullptr);
    ensure_equals(GEOSGetNumGeometries(result_), 0);
    GEOSGeom_destroy(result_);
    result_ = nullptr;
    GEOSGeom_destroy(input_);

    input_ = fromWKT("LINESTRING (10 0, 0 10, 10 10, 0 0)");
    result_ = GEOSNodeCollection(input_, 0.0);
    expected_ = fromWKT(
        "GEOMETRYCOLLECTION (MULTILINESTRING ((10 0, 5 5), (5 5, 0 10, 10 10, 5 5), (5 5, 0 0)))");
    ensure(result_ != nullptr);
    ensure_geometry_equals_identical(result_, expected_);
}

template<>
template<>
void object::test<4>()
{
    set_test_name("invalid gridSize or curved snap rounding returns NULL");

    input_ = fromWKT("LINESTRING (0 0, 20 0)");
    ensure(GEOSNodeCollection(input_, std::numeric_limits<double>::quiet_NaN()) == nullptr);
    ensure(GEOSNodeCollection(input_, std::numeric_limits<double>::infinity()) == nullptr);
    ensure(GEOSNodeCollection(input_, std::numeric_limits<double>::denorm_min()) == nullptr);
    ensure(GEOSNodeCollection(input_, 1e-307) == nullptr);
    ensure(GEOSNodeCollection(input_, DBL_MAX) == nullptr);
    GEOSGeom_destroy(input_);

    input_ = fromWKT(
        "GEOMETRYCOLLECTION (LINESTRING (0 -1, 0 2), CIRCULARSTRING (-1 0, 0 1, 1 0))");
    ensure(GEOSNodeCollection(input_, 1.0) == nullptr);
}

} // namespace tut
