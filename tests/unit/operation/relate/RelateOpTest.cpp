/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2022 Martin Davis
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

// Test Suite for geos::operation::relate::RelateOp class

#include <tut/tut.hpp>
// geos
#include <geos/algorithm/BoundaryNodeRule.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/IntersectionMatrix.h>
#include <geos/io/WKBReader.h>
#include <geos/io/WKTReader.h>
#include <geos/operation/relate/RelateOp.h>
// std
#include <memory>
#include <sstream>
#include <string>
#include <thread>

using namespace geos::geom;
using namespace geos::operation::relate;

namespace tut {
//----------------------------------------------
// Test Group
//----------------------------------------------

struct test_relateop_data {
    geos::io::WKTReader wktreader;

    test_relateop_data()
    {}

    void checkRelate(const std::string& wkta, const std::string& wktb, const std::string& imExpected)
    {
        auto ga = wktreader.read(wkta);
        auto gb = wktreader.read(wktb);

        std::unique_ptr<IntersectionMatrix> im(ga->relate( gb.get() ));
        auto imActual = im->toString();
        ensure_equals(imExpected, imActual);
    }

    void checkRelateOpOrders(const Geometry* a, const Geometry* b, const std::string& expected)
    {
        IntersectionMatrix im(expected);
        im.transpose();
        std::string transposed = im.toString();

        auto aRev = a->reverse();
        auto bRev = b->reverse();
        const Geometry* aVars[] = { a, aRev.get() };
        const Geometry* bVars[] = { b, bRev.get() };
        for (const Geometry* x : aVars) {
            for (const Geometry* y : bVars) {
                ensure_equals(RelateOp::relate(x, y)->toString(), expected);
                ensure_equals(RelateOp::relate(y, x)->toString(), transposed);
            }
        }
    }
};

typedef test_group<test_relateop_data> group;
typedef group::object object;

group test_relateop_group("geos::operation::relate::RelateOp");

//----------------------------------------------
// Test Cases
//----------------------------------------------

// 1 - test intersection of lines very close to a boundary endpoint
// See https://lists.osgeo.org/pipermail/postgis-users/2022-February/045266.html
//      https://github.com/locationtech/jts/pull/839
template<>
template<>
void object::test<1> ()
{
    checkRelate(
"LINESTRING (-29796.696826656284 138522.76848210802, -29804.3911369969 138519.3504205817)",
"LINESTRING (-29802.795222153436 138520.05937757515, -29802.23305474065 138518.7938969792)",
    "F01FF0102"    );
}

// 2 - test intersection of lines very close to a boundary endpoint
// See https://lists.osgeo.org/pipermail/postgis-users/2022-February/045277.html
//      https://github.com/locationtech/jts/pull/839
template<>
template<>
void object::test<2> ()
{
    checkRelate(
"LINESTRING (-57.2681216 49.4063466, -57.267725199999994 49.406617499999996, -57.26747895046037 49.406750916517765)",
"LINESTRING (-57.267475399999995 49.4067465, -57.2675701 49.406864299999995, -57.267989 49.407135399999994)",
    "FF10F0102"    );
}

// Test use of Geometry::relate in multiple threads
// https://trac.osgeo.org/geos/ticket/855
template<>
template<>
void object::test<3>()
{
    constexpr std::size_t numPolys = 128;
    constexpr std::size_t numThreads = 16;

    auto geom = wktreader.read("POLYGON ((0 0, 0 1, 1 1, 0 0))");

    // Clone lots of identical triangles
    std::vector<std::unique_ptr<Geometry>> geoms;
    for (std::size_t i = 0; i < numPolys; i++) {
        geoms.push_back(geom->clone());
    }

    auto runRelate = [](const Geometry* p_g, const std::vector<std::unique_ptr<Geometry>> & p_geoms) {
        for (const auto& gz : p_geoms) {
            p_g->relate(gz.get());
        }
    };

    // Launch some threads to check relationships between polygons
    std::vector<std::thread> threads;
    for (std::size_t i = 0; i < numThreads; i++) {
        threads.emplace_back(runRelate, geoms[i].get(), std::ref(geoms));
    }

    // Wait for threads to complete
    for (auto& t : threads) {
        t.join();
    }
}

// see https://github.com/locationtech/jts/issues/396
// testContainsNoding
template<>
template<>
void object::test<4> ()
{
    checkRelate(
        "LINESTRING (1 0, 0 2, 0 0, 2 2)",
        "LINESTRING (0 0, 2 2)",
        "101F00FF2"    );
}

// see https://github.com/libgeos/geos/issues/933
// testContainsNoding
template<>
template<>
void object::test<5> ()
{
    checkRelate(
        "MULTILINESTRING ((0 0, 1 1), (0.5 0.5, 1 0.1, -1 0.1))",
        "LINESTRING (0 0, 1 1)",
        "1F1000FF2"    );
}

// https://github.com/libgeos/geos/issues/1540
// https://github.com/locationtech/jts/issues/1237
template<>
template<>
void object::test<6> ()
{
    geos::io::WKBReader reader;
    std::istringstream sa(
        "0102000020A2100000030000005163B45884333540352259FDE66A5140"
        "6043FEC3BA333540C0BFF081E66A5140831D215B88333540107B41F4E66A5140");
    std::istringstream sb(
        "0102000020A210000002000000685E205B88333540B7363CF4E66A5140"
        "831D215B88333540107B41F4E66A5140");
    auto a = reader.readHEX(sa);
    auto b = reader.readHEX(sb);

    checkRelateOpOrders(a.get(), b.get(), "0F1F00102");

    auto extra = wktreader.read("LINESTRING (-2 -2, -1 -1)");
    std::vector<std::unique_ptr<Geometry>> parts;
    parts.push_back(a->clone());
    parts.push_back(std::move(extra));
    auto multi = a->getFactory()->createMultiLineString(std::move(parts));
    checkRelateOpOrders(multi.get(), b.get(), "0F1F00102");

    ensure_equals(RelateOp::relate(a.get(), b.get(),
        geos::algorithm::BoundaryNodeRule::getBoundaryEndPoint())->toString(), "0F1F00102");
    ensure_equals(RelateOp::relate(a.get(), b.get(),
        geos::algorithm::BoundaryNodeRule::getBoundaryMonovalentEndPoint())->toString(), "0F1F00102");
    ensure_equals(RelateOp::relate(a.get(), b.get(),
        geos::algorithm::BoundaryNodeRule::getBoundaryMultivalentEndPoint())->toString(), "0F1FFF1F2");
}

template<>
template<>
void object::test<7> ()
{
    auto a = wktreader.read("LINESTRING (0.5 0.5000000000000001, 1.25 1.25, 1 1)");
    auto b = wktreader.read("LINESTRING (1 2, 1 1)");
    checkRelateOpOrders(a.get(), b.get(), "0F1F00102");
}

template<>
template<>
void object::test<8> ()
{
    auto a = wktreader.read("MULTILINESTRING ((-1 0, 1 0), (0 0, 1 1))");
    auto b = wktreader.read("MULTILINESTRING ((0 -1, 0 1), (0 0, -1 -1))");
    checkRelateOpOrders(a.get(), b.get(), "FF1F00102");
}

template<>
template<>
void object::test<9> ()
{
    auto a = wktreader.read("LINESTRING (0 0, -10 0.0000000000000012)");
    auto b = wktreader.read("LINESTRING (-9.999143275740073 -0.1308959557133398, -10 0.0000000000001054)");
    checkRelateOpOrders(a.get(), b.get(), "FF10F0102");
}

template<>
template<>
void object::test<10> ()
{
    auto a = wktreader.read("LINESTRING (0 0, 1 1, 2 0)");
    auto b = wktreader.read("LINESTRING (2 0, 3 1)");
    checkRelateOpOrders(a.get(), b.get(), "FF1F00102");
}

} // namespace tut
