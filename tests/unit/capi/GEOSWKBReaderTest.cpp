#include <tut/tut.hpp>
// geos
#include <geos_c.h>
// std
#include <cctype>
#include <cstring>
#include <string>
#include <utility>

#include "capi_test_utils.h"

namespace tut {
//
// Test Group
//

struct test_geoswkbreader_data : public capitest::utility {

    test_geoswkbreader_data() :
        wkbreader_(GEOSWKBReader_create()),
        wkbwriter_(GEOSWKBWriter_create())
    {}

    ~test_geoswkbreader_data() {
        GEOSWKBReader_destroy(wkbreader_);
        GEOSWKBWriter_destroy(wkbwriter_);
    }

    GEOSWKBReader* wkbreader_;
    GEOSWKBWriter* wkbwriter_;
};

typedef test_group<test_geoswkbreader_data> group;
typedef group::object object;

group test_geoswkbreader("capi::GEOSWKBReader");

// Test readHEX
template<>
template<>
void object::test<1>()
{
    std::string wkb = "01010000a0917d0000000000000000084000000000000020400000000000000000";

    geom1_ = GEOSWKBReader_readHEX(wkbreader_, (unsigned char*) wkb.c_str(), wkb.size());

    ensure_equals(GEOSGeomTypeId(geom1_), GEOS_POINT);
    ensure_equals(GEOSGetSRID(geom1_), 32145);

    double x = -1;
    double y = -1;
    double z = -1;

    GEOSGeomGetX(geom1_, &x);
    GEOSGeomGetY(geom1_, &y);
    GEOSGeomGetZ(geom1_, &z);

    ensure_equals(x, 3);
    ensure_equals(y, 8);
    ensure_equals(z, 0);
}

// Test fixStructure
template<>
template<>
void object::test<2>()
{
    // WKB corresponding to POLYGON ((0 0, 1 0, 1 1, 0 1)) <-- not closed
    std::string wkb = "0103000000010000000400000000000000000000000000000000000000000000000000f03f0000000000000000000000000000f03f000000000000f03f0000000000000000000000000000f03f";

    geom1_ = GEOSWKBReader_readHEX(wkbreader_, (unsigned char*) wkb.c_str(), wkb.size());
    ensure(geom1_ == nullptr);

    GEOSWKBReader_setFixStructure(wkbreader_, 1);
    geom1_ = GEOSWKBReader_readHEX(wkbreader_, (unsigned char*) wkb.c_str(), wkb.size());

    expected_ = fromWKT("POLYGON ((0 0, 1 0, 1 1, 0 1, 0 0))");
    ensure_geometry_equals(geom1_, expected_);
}

// readHEX and GEOSGeomFromHEX_buf accept upper, lower and mixed case
template<>
template<>
void object::test<3>()
{
    expected_ = fromWKT("POINT (0.1 -2.75)");

    std::vector<std::string> hexes = {
        "01010000009A9999999999B93F00000000000006C0", // upper case
        "01010000009a9999999999b93f00000000000006c0", // lower case
        "01010000009a9999999999B93f00000000000006C0", // mixed case
    };

    for(const auto& hex : hexes) {
        const unsigned char* buf = reinterpret_cast<const unsigned char*>(hex.data());

        geom1_ = GEOSWKBReader_readHEX(wkbreader_, buf, hex.size());
        geom2_ = GEOSGeomFromHEX_buf(buf, hex.size());

        ensure_geometry_equals_identical(geom1_, expected_);
        ensure_geometry_equals_identical(geom2_, expected_);
        GEOSGeom_destroy(geom1_);
        GEOSGeom_destroy(geom2_);

        geom1_ = geom2_ = nullptr;
    }
}

// readHEX and GEOSGeomFromHEX_buf error messages
template<>
template<>
void object::test<4>()
{
    set_test_name("error cases");

    GEOSContextHandle_t context = GEOS_init_r();
    std::string errorMsg;
    GEOSContext_setErrorMessageHandler_r(context, [](const char* message, void* userdata) {
        *static_cast<std::string*>(userdata) = message;
    }, &errorMsg);
    GEOSWKBReader* reader = GEOSWKBReader_create_r(context);

    const std::pair<std::string, std::string> cases[] = {
        {"", "ParseException: Unexpected EOF parsing WKB"},
        {"0101000000", "ParseException: Input buffer is smaller than requested object size"},
        {"0", "ParseException: Premature end of HEX string"},
        {"01010000009A9999999999B93F00000000000006C", "ParseException: Premature end of HEX string"},
        {"01G", "ParseException: Premature end of HEX string"},
        {"0G1", "ParseException: Invalid HEX char"},
        {"0101000000 9A9999999999B93F00000000000006C0", "ParseException: Invalid HEX char"},
        {std::string("01\0" "1", 4), "ParseException: Invalid HEX char"},
        {"\xC3\xA9", "ParseException: Invalid HEX char"}
    };

    for(const auto& [wkb, expectedError] : cases) {
        const unsigned char* buf = reinterpret_cast<const unsigned char*>(wkb.data());

        errorMsg.clear();
        ensure(GEOSWKBReader_readHEX_r(context, reader, buf, wkb.size()) == nullptr);
        ensure_equals(errorMsg, expectedError);

        errorMsg.clear();
        ensure(GEOSGeomFromHEX_buf_r(context, buf, wkb.size()) == nullptr);
        ensure_equals(errorMsg, expectedError);
    }

    GEOSWKBReader_destroy_r(context, reader);
    GEOS_finish_r(context);
}

// Hex round trip of a large geometry in both byte orders
template<>
template<>
void object::test<5>() {
    for (const unsigned nPts : {255u, 256u, 1000u}) {
        GEOSCoordSequence* seq = GEOSCoordSeq_create(nPts, 2);
        for(unsigned i = 0; i < nPts; ++i) {
            GEOSCoordSeq_setXY(seq, i, 0.125 * i, (nPts - i) * 0.5);
        }
        GEOSGeometry* input = GEOSGeom_createLineString(seq);

        for(int byteOrder : {GEOS_WKB_XDR, GEOS_WKB_NDR}) {
            GEOSWKBWriter_setByteOrder(wkbwriter_, byteOrder);

            std::size_t hexSize = 0;
            unsigned char* hex = GEOSWKBWriter_writeHEX(wkbwriter_, input, &hexSize);
            GEOSGeometry* result = GEOSWKBReader_readHEX(wkbreader_, hex, hexSize);

            ensure_geometry_equals_identical(result, input);
            GEOSGeom_destroy(result);
            GEOSFree(hex);
        }

        GEOSGeom_destroy(input);
    }
}

} // namespace tut

