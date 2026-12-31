/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2022 Paul Ramsey <pramsey@cleverelephant.ca>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <geos/algorithm/hull/ConcaveHullOfPolygons.h>
#include <geos/algorithm/hull/OuterShellsExtracter.h>
#include <geos/constants.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequenceFilter.h>
#include <geos/geom/Envelope.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryCollection.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/util/PolygonExtracter.h>
#include <geos/noding/NodedSegmentString.h>
#include <geos/operation/overlayng/CoverageUnion.h>
#include <geos/triangulate/polygon/ConstrainedDelaunayTriangulator.h>
#include <geos/triangulate/polygon/PolygonNoder.h>
#include <geos/triangulate/tri/Tri.h>
#include <geos/util/IllegalArgumentException.h>
#include <algorithm>
#include <map>
#include <set>
#include <unordered_map>
#include <utility>
#include <vector>

#include "geos/util.h"


using geos::geom::Coordinate;
using geos::geom::Geometry;
using geos::geom::Envelope;
using geos::geom::GeometryCollection;
using geos::geom::GeometryFactory;
using geos::geom::LinearRing;
using geos::geom::MultiPolygon;
using geos::geom::Polygon;
using geos::operation::overlayng::CoverageUnion;
using geos::triangulate::polygon::ConstrainedDelaunayTriangulator;
using geos::triangulate::tri::Tri;


namespace geos {
namespace algorithm { // geos.algorithm
namespace hull {      // geos.algorithm.hulll

namespace {

// Tri stores XYZ. Each fill vertex comes from an input shell, so a
// unique measure at that XY can be restored before unioning with the input polygons.
class FillMeasures : public geom::CoordinateSequenceFilter {
    std::unordered_map<geom::CoordinateXY, double, geom::CoordinateXY::HashCode> values;

public:
    bool empty() const { return values.empty(); }

    void
    filter_ro(const geom::CoordinateSequence& seq, std::size_t i) override
    {
        if (!seq.hasM()) {
            return;
        }
        const double m = seq.getM(i);
        auto [it, inserted] = values.try_emplace(seq.getAt<geom::CoordinateXY>(i), m);
        if (!inserted && it->second != m) {
            // Touching shells may disagree. Do not choose by input order.
            it->second = DoubleNotANumber;
        }
    }

    void
    filter_rw(geom::CoordinateSequence& seq, std::size_t i) override
    {
        if (i == 0) {
            seq.setZM(seq.hasZ(), true);
        }
        auto it = values.find(seq.getAt<geom::CoordinateXY>(i));
        if (it != values.end()) {
            seq.setM(i, it->second);
        }
    }

    bool isDone() const override { return false; }
    bool isGeometryChanged() const override { return true; }
};

} // anonymous namespace

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveHullByLength(const Geometry* polygons, double maxLength)
{
    return concaveHullByLength(polygons, maxLength, false, false);
}

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveHullByLength(
    const Geometry* polygons, double maxLength,
    bool isTight, bool isHolesAllowed)
{
    ConcaveHullOfPolygons hull(polygons);
    hull.setMaximumEdgeLength(maxLength);
    hull.setHolesAllowed(isHolesAllowed);
    hull.setTight(isTight);
    return hull.getHull();
}

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveHullByLengthRatio(const Geometry* polygons, double lengthRatio)
{
    return concaveHullByLengthRatio(polygons, lengthRatio, false, false);
}

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveHullByLengthRatio(
    const Geometry* polygons, double lengthRatio,
    bool isTight, bool isHolesAllowed)
{
    ConcaveHullOfPolygons hull(polygons);
    hull.setMaximumEdgeLengthRatio(lengthRatio);
    hull.setHolesAllowed(isHolesAllowed);
    hull.setTight(isTight);
    return hull.getHull();
}

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveFillByLength(const Geometry* polygons, double maxLength)
{
    ConcaveHullOfPolygons hull(polygons);
    hull.setMaximumEdgeLength(maxLength);
    return hull.getFill();
}

/* public static */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::concaveFillByLengthRatio(const Geometry* polygons, double lengthRatio)
{
    ConcaveHullOfPolygons hull(polygons);
    hull.setMaximumEdgeLengthRatio(lengthRatio);
    return hull.getFill();
}

/* public */
ConcaveHullOfPolygons::ConcaveHullOfPolygons(const Geometry* geom)
    : inputPolygons(geom)
    , geomFactory(geom->getFactory())
    , maxEdgeLength(-1.0)
    , maxEdgeLengthRatio(-1.0)
    , isHolesAllowed(false)
    , isTight(false)
{
    util::ensureNoCurvedTypes(geom);
    if (! geom->isPolygonal()) {
        throw util::IllegalArgumentException("Input must be polygonal");
    }
}

/* public */
void
ConcaveHullOfPolygons::setMaximumEdgeLength(double edgeLength)
{
    if (edgeLength < 0)
        throw util::IllegalArgumentException("Edge length must be non-negative");
    maxEdgeLength = edgeLength;
    maxEdgeLengthRatio = -1;
}

/* public */
void
ConcaveHullOfPolygons::setMaximumEdgeLengthRatio(double edgeLengthRatio)
{
    if (edgeLengthRatio < 0 || edgeLengthRatio > 1)
        throw util::IllegalArgumentException("Edge length ratio must be in range [0,1]");
    maxEdgeLengthRatio = edgeLengthRatio;
}

/* public */
void
ConcaveHullOfPolygons::setHolesAllowed(bool p_isHolesAllowed)
{
    isHolesAllowed = p_isHolesAllowed;
}

/* public */
void
ConcaveHullOfPolygons::setTight(bool p_isTight)
{
    isTight = p_isTight;
}

/* public */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::getHull()
{
    if (inputPolygons->isEmpty() || inputPolygons->getArea() == 0) {
        return createEmptyHull();
    }
    buildHullTris();
    return createHullGeometry(true);
}

/* public */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::getFill()
{
    isTight = true;
    if (inputPolygons->isEmpty() || inputPolygons->getArea() == 0) {
        return createEmptyHull();
    }
    buildHullTris();
    return createHullGeometry(false);
}

/* private */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::createEmptyHull()
{
    return geomFactory->createPolygon();
}

/* private */
void
ConcaveHullOfPolygons::buildHullTris()
{
    hasNodedEdges = false;
    hullTris.clear();
    borderEdgeMap.clear();
    polygonRings.clear();
    triList = TriList<Tri>();
    triIndices.clear();
    triNeighbors.clear();
    polygonTriangles.clear();
    active.clear();
    visitEpoch.clear();
    visitQueue.clear();
    connectivityEpoch = 0;

    OuterShellsExtracter::extractShells(inputPolygons, polygonRings);
    if (polygonRings.empty()) {
        return;
    }

    const bool trackConnectivity = polygonRings.size() > 1 || isHolesAllowed;
    bool connected = false;
    for (int factor : {FRAME_EXPAND_FACTOR, 64, 1024, 16384}) {
        triList = TriList<Tri>();
        hullTris.clear();
        borderEdgeMap.clear();
        std::unique_ptr<Polygon> frame = createFrame(inputPolygons->getEnvelopeInternal(), factor);
        ConstrainedDelaunayTriangulator::triangulatePolygon(frame.get(), triList);

        const CoordinateSequence* framePts = frame->getExteriorRing()->getCoordinatesRO();
        if (maxEdgeLengthRatio >= 0) {
            maxEdgeLength = computeTargetEdgeLength(triList, framePts, maxEdgeLengthRatio);
        }

        removeFrameCornerTris(triList, framePts);
        if (trackConnectivity) {
            indexTriangles(frame->getExteriorRing());
        }
        if (polygonRings.size() <= 1 || areOuterPolygonsConnected()) {
            connected = true;
            break;
        }
    }

    if (!connected) {
        triangulateConvexHullGap();
    }

    if (isHolesAllowed) {
        // Process hole seeds and exposed edges in the same order regardless
        // of the threshold. Eroding the border first can close a hole at a
        // lower threshold and increase the area of the hull.
        for (Tri* tri : hullTris) {
            if (tri->numAdjacent() != 3) {
                continue;
            }
            double length = std::max({tri->getLength(0), tri->getLength(1), tri->getLength(2)});
            if (length > maxEdgeLength) {
                borderEdgeMap.emplace(length, BorderCandidate{tri, -1});
            }
        }
    }
    removeBorderTris();
}

/* private */
void
ConcaveHullOfPolygons::indexTriangles(const LinearRing* frameShell, bool queueConvexHullBorder)
{
    hasNodedEdges = false;
    triIndices.clear();
    triNeighbors.clear();
    polygonTriangles.clear();
    active.clear();
    visitEpoch.clear();
    visitQueue.clear();
    connectivityEpoch = 0;

    // CDT splits a shell edge wherever another shell touches its interior.
    // Index those same segments, never chords between two shell vertices.
    std::vector<std::shared_ptr<const geom::CoordinateSequence>> rings;
    rings.reserve(polygonRings.size());
    for (const LinearRing* ring : polygonRings) {
        rings.push_back(ring->getSharedCoordinates());
    }
    triangulate::polygon::PolygonNoder noder(frameShell->getSharedCoordinates(), rings);
    noder.node();
    using EdgeKey = std::pair<geom::CoordinateXY, geom::CoordinateXY>;
    std::map<EdgeKey, std::size_t> boundaryEdges;
    for (std::size_t i = 0; i < rings.size(); ++i) {
        if (noder.isHoleNoded(i)) {
            rings[i] = noder.getNodedHole(i);
            hasNodedEdges = true;
        }
        const auto& pts = *rings[i];
        for (std::size_t j = 1; j < pts.size(); ++j) {
            const auto& a = pts.getAt<geom::CoordinateXY>(j - 1);
            const auto& b = pts.getAt<geom::CoordinateXY>(j);
            boundaryEdges.emplace(std::minmax(a, b), i);
        }
    }

    for (Tri* tri : hullTris) {
        triIndices.emplace(tri, triIndices.size());
    }
    const std::size_t numTris = hullTris.size();
    const std::size_t numNodes = numTris + polygonRings.size();
    triNeighbors.resize(numTris);
    polygonTriangles.resize(polygonRings.size());
    active.assign(numNodes, true);
    visitEpoch.assign(numNodes, 0);
    for (const auto& entry : triIndices) {
        Tri* tri = entry.first;
        auto& neighbors = triNeighbors[entry.second];
        neighbors.fill(numNodes);
        for (TriIndex edge = 0; edge < 3; ++edge) {
            if (Tri* adj = tri->getAdjacent(edge)) {
                neighbors[static_cast<std::size_t>(edge)] = triIndices.at(adj);
                continue;
            }
            auto it = boundaryEdges.find(std::minmax(tri->getEdgeStart(edge), tri->getEdgeEnd(edge)));
            if (it != boundaryEdges.end()) {
                neighbors[static_cast<std::size_t>(edge)] = numTris + it->second;
                polygonTriangles[it->second].push_back(entry.second);
            }
            else if (queueConvexHullBorder) {
                borderEdgeMap.emplace(tri->getLength(edge), BorderCandidate{tri, edge});
            }
        }
    }
}

/* private */
bool
ConcaveHullOfPolygons::areOuterPolygonsConnected()
{
    if (polygonRings.size() <= 1) {
        return true;
    }
    const std::size_t numTris = triNeighbors.size();
    if (++connectivityEpoch == 0) {
        std::fill(visitEpoch.begin(), visitEpoch.end(), 0);
        connectivityEpoch = 1;
    }
    visitQueue.clear();
    auto visit = [&](std::size_t node) {
        if (node < active.size() && active[node] && visitEpoch[node] != connectivityEpoch) {
            visitEpoch[node] = connectivityEpoch;
            visitQueue.push_back(node);
        }
    };
    visit(numTris);
    for (std::size_t i = 0; i < visitQueue.size(); ++i) {
        const std::size_t current = visitQueue[i];
        if (current < numTris) {
            for (auto next : triNeighbors[current]) {
                visit(next);
            }
        }
        else {
            for (auto next : polygonTriangles[current - numTris]) {
                visit(next);
            }
        }
    }
    for (std::size_t p = 1; p < polygonRings.size(); ++p) {
        if (visitEpoch[numTris + p] != connectivityEpoch) {
            return false;
        }
    }
    return true;
}

/* private */
void
ConcaveHullOfPolygons::triangulateConvexHullGap()
{
    // If extreme aspect ratios still lose bridge triangles to frame corners,
    // triangulate ConvexHull(outerShells) \ outerShells directly.
    std::vector<std::unique_ptr<Polygon>> outerPolys;
    outerPolys.reserve(polygonRings.size());
    for (const LinearRing* lr : polygonRings) {
        outerPolys.push_back(geomFactory->createPolygon(lr->clone()));
    }
    auto outerGeom = geomFactory->createMultiPolygon(std::move(outerPolys));
    auto ch = outerGeom->convexHull();
    auto gap = ch->difference(outerGeom.get());

    triList = TriList<Tri>();
    hullTris.clear();
    borderEdgeMap.clear();

    std::vector<const Polygon*> gapPolys;
    geom::util::PolygonExtracter::getPolygons(*gap, gapPolys);
    for (const Polygon* gp : gapPolys) {
        if (!gp->isEmpty()) {
            ConstrainedDelaunayTriangulator::triangulatePolygon(gp, triList);
        }
    }
    if (maxEdgeLengthRatio >= 0) {
        maxEdgeLength = computeTargetEdgeLength(triList, nullptr, maxEdgeLengthRatio);
    }
    for (Tri* tri : triList.getTris()) {
        hullTris.insert(tri);
    }
    if (const auto* chPoly = dynamic_cast<const Polygon*>(ch.get())) {
        indexTriangles(chPoly->getExteriorRing(), true);
    }
}

/* private static */
std::unique_ptr<Polygon>
ConcaveHullOfPolygons::createFrame(const Envelope* polygonsEnv, int expandFactor)
{
    double diam = polygonsEnv->getDiameter();
    Envelope envFrame = *polygonsEnv;
    envFrame.expandBy(expandFactor * diam);
    std::unique_ptr<Geometry> frameGeom = geomFactory->toGeometry(&envFrame);
    Polygon* framePoly = dynamic_cast<Polygon*>(frameGeom.get());
    if (!framePoly) return nullptr;
    const LinearRing* frameShell = framePoly->getExteriorRing();
    std::unique_ptr<LinearRing> shell = frameShell->clone();
    std::vector<std::unique_ptr<LinearRing>> holes;
    for (const LinearRing* lr : polygonRings) {
        holes.emplace_back(lr->clone().release());
    }
    return geomFactory->createPolygon(std::move(shell), std::move(holes));
}


/* private static */
double
ConcaveHullOfPolygons::computeTargetEdgeLength(
    TriList<Tri>& tris,
    const CoordinateSequence* frameCorners,
    double edgeLengthRatio) const
{
    if (edgeLengthRatio == 0) return 0.0;
    double maxEdgeLen = -1;
    double minEdgeLen = -1;
    for (Tri* tri : tris.getTris()) {
        //-- don't include frame triangles
        if (isFrameTri(tri, frameCorners))
            continue;

        for (TriIndex i = 0; i < 3; i++) {
            //-- constraint edges are not used to determine ratio
            if (! tri->hasAdjacent(i))
                continue;

            double len = tri->getLength(i);
            if (len > maxEdgeLen)
                maxEdgeLen = len;
            if (minEdgeLen < 0 || len < minEdgeLen)
                minEdgeLen = len;
        }
    }
    //-- if ratio = 1 ensure all edges are included
    if (edgeLengthRatio == 1)
        return 2 * maxEdgeLen;

    return edgeLengthRatio * (maxEdgeLen - minEdgeLen) + minEdgeLen;
}

/* private static */
bool
ConcaveHullOfPolygons::isFrameTri(
    const Tri* tri,
    const CoordinateSequence* frameCorners) const
{
    if (!frameCorners) {
        return false;
    }
    TriIndex index = vertexIndex(tri, frameCorners);
    bool bIsFrameTri = (index >= 0);
    return bIsFrameTri;
}

/* private */
void
ConcaveHullOfPolygons::removeFrameCornerTris(
    TriList<Tri>& tris,
    const CoordinateSequence* frameCorners)
{
    hullTris.clear();
    borderEdgeMap.clear();
    for (Tri* tri : tris.getTris()) {
        TriIndex index = vertexIndex(tri, frameCorners);
        bool bIsFrameTri = (index >= 0);
        if (bIsFrameTri) {
            /**
             * Frame tris are adjacent to at most one border tri,
             * which is opposite the frame corner vertex.
             * Or, the opposite tri may be another frame tri,
             * which is not added as a border tri.
             */
            TriIndex oppIndex = Tri::oppEdge(index);
            Tri* oppTri = tri->getAdjacent(oppIndex);
            bool bBorderTri = oppTri != nullptr && ! isFrameTri(oppTri, frameCorners);
            if (bBorderTri) {
                addBorderTri(tri, oppIndex);
            }
            tri->remove();
        }
        else {
            hullTris.insert(tri);
        }
    }
    return;
}

/* private static */
TriIndex
ConcaveHullOfPolygons::vertexIndex(
    const Tri* tri,
    const CoordinateSequence* pts) const
{
    for (std::size_t i = 0; i < pts->size(); ++i) {
        const Coordinate& p = pts->getAt(i);
        TriIndex index = tri->getIndex(p);
        if (index >= 0)
            return index;
    }
    return -1;
}

/* private */
void
ConcaveHullOfPolygons::removeBorderTris()
{
    while (!borderEdgeMap.empty()) {
        auto it = borderEdgeMap.begin();
        double length = it->first;
        Tri* tri = it->second.tri;
        TriIndex edge = it->second.edge;
        borderEdgeMap.erase(it);
        if (hullTris.find(tri) == hullTris.end()) {
            continue;
        }
        if (edge < 0) {
            // Hole seeds must still be completely interior when popped.
            if (tri->numAdjacent() != 3) {
                continue;
            }
            if (length > maxEdgeLength && !isConnecting(tri)) {
                addBorderTris(tri);
                removeBorderTri(tri);
            }
        }
        else {
            if (tri->hasAdjacent(edge)) {
                continue;
            }
            if ((length > maxEdgeLength || (isTight && isTouchingSinglePolygon(tri))) && !isConnecting(tri)) {
                addBorderTris(tri);
                removeBorderTri(tri);
            }
        }
    }
}

/* private */
bool
ConcaveHullOfPolygons::isConnecting(Tri* tri)
{
    if (active.empty()) {
        return false;
    }

    // Removal must leave all active neighbors connected, including fill
    // triangles which would otherwise become islands during hole erosion.
    const std::size_t candidate = triIndices.at(tri);
    const auto& neighbors = triNeighbors[candidate];
    std::array<std::size_t, 3> targets{};
    std::size_t numTargets = 0;
    for (auto node : neighbors) {
        if (node < active.size() && active[node]) {
            bool seen = false;
            for (std::size_t k = 0; k < numTargets; ++k) {
                if (targets[k] == node) {
                    seen = true;
                    break;
                }
            }
            if (!seen) {
                targets[numTargets++] = node;
            }
        }
    }
    if (numTargets < 2) {
        return false;
    }

    // Prefer a degree-3 triangle node over a high-degree polygon hub as BFS seed.
    const std::size_t numTris = triNeighbors.size();
    for (std::size_t k = 1; k < numTargets; ++k) {
        if (targets[0] >= numTris && targets[k] < numTris) {
            std::swap(targets[0], targets[k]);
            break;
        }
    }

    if (numTargets == 2 && targets[0] < numTris) {
        for (auto adj : triNeighbors[targets[0]]) {
            if (adj == targets[1]) {
                return false;
            }
        }
    }

    if (++connectivityEpoch == 0) {
        std::fill(visitEpoch.begin(), visitEpoch.end(), 0);
        connectivityEpoch = 1;
    }
    visitQueue.clear();
    visitEpoch[candidate] = connectivityEpoch;
    visitEpoch[targets[0]] = connectivityEpoch;
    visitQueue.push_back(targets[0]);

    std::size_t remaining = numTargets - 1;
    auto visit = [&](std::size_t node) -> bool {
        if (node < active.size() && active[node] && visitEpoch[node] != connectivityEpoch) {
            visitEpoch[node] = connectivityEpoch;
            for (std::size_t k = 1; k < numTargets; ++k) {
                if (node == targets[k] && --remaining == 0) {
                    return true;
                }
            }
            visitQueue.push_back(node);
        }
        return false;
    };

    for (std::size_t i = 0; i < visitQueue.size(); ++i) {
        const std::size_t current = visitQueue[i];
        if (current < numTris) {
            for (auto next : triNeighbors[current]) {
                if (visit(next)) {
                    return false;
                }
            }
        }
        else {
            for (auto next : polygonTriangles[current - numTris]) {
                if (visit(next)) {
                    return false;
                }
            }
        }
    }
    return true;
}

/* private */
bool
ConcaveHullOfPolygons::isTouchingSinglePolygon(const Tri* tri) const
{
    Envelope envTri;
    envelope(tri, envTri);
    for (const LinearRing* ring : polygonRings) {
        //-- optimization heuristic: a touching tri must be in ring envelope
        if (ring->getEnvelopeInternal()->intersects(envTri)) {
            if (hasAllVertices(ring, tri))
                return true;
        }
    }
    return false;
}

/* private */
void
ConcaveHullOfPolygons::addBorderTris(Tri* tri)
{
    addBorderTri(tri, 0);
    addBorderTri(tri, 1);
    addBorderTri(tri, 2);
}

/* private */
void
ConcaveHullOfPolygons::addBorderTri(Tri* tri, TriIndex index)
{
    Tri* adj = tri->getAdjacent(index);
    if (!adj)
        return;
    borderEdgeMap.emplace(tri->getLength(index), BorderCandidate{adj, adj->getIndex(tri)});
}

/* private */
void
ConcaveHullOfPolygons::removeBorderTri(Tri* tri)
{
    tri->remove();
    if (!active.empty()) {
        active[triIndices.at(tri)] = false;
    }
    hullTris.erase(tri);
}

/* private */
bool
ConcaveHullOfPolygons::hasAllVertices(const LinearRing* ring, const Tri* tri) const
{
    for (TriIndex i = 0; i < 3; i++) {
        const Coordinate& v = tri->getCoordinate(i);
        if (! hasVertex(ring, v)) {
            return false;
        }
    }
    return true;
}

/* private */
bool
ConcaveHullOfPolygons::hasVertex(const LinearRing* ring, const Coordinate& v) const
{
    for(std::size_t i = 1; i < ring->getNumPoints(); i++) {
        if (v.equals2D(ring->getCoordinateN(i))) {
            return true;
        }
    }
    return false;
}

/* private */
void
ConcaveHullOfPolygons::envelope(const Tri* tri, Envelope& env) const
{
    env.init(tri->getCoordinate(0), tri->getCoordinate(1));
    env.expandToInclude(tri->getCoordinate(2));
    return;
}

/* private */
std::unique_ptr<Geometry>
ConcaveHullOfPolygons::createHullGeometry(bool isIncludeInput)
{
    if (! isIncludeInput && hullTris.empty())
        return createEmptyHull();

    //-- union triangulation
    std::unique_ptr<Geometry> triCoverage = Tri::toGeometry(hullTris, geomFactory);
    //System.out.println(triCoverage);
    std::unique_ptr<Geometry> fillGeometry = CoverageUnion::geomunion(triCoverage.get());

    if (inputPolygons->hasM() && !fillGeometry->isEmpty()) {
        FillMeasures measures;
        for (const LinearRing* ring : polygonRings) {
            ring->apply_ro(measures);
        }
        if (!measures.empty()) {
            fillGeometry->apply_rw(measures);
        }
    }

    if (! isIncludeInput) {
        return fillGeometry;
    }
    if (fillGeometry->isEmpty()) {
        return inputPolygons->clone();
    }
    if (hasNodedEdges) {
        // CoverageUnion requires identical segmentation on both sides.
        return inputPolygons->Union(fillGeometry.get());
    }
    //-- union with input polygons
    std::vector<std::unique_ptr<Geometry>> geoms;
    geoms.emplace_back(fillGeometry.release());
    geoms.emplace_back(inputPolygons->clone().release());

    std::unique_ptr<GeometryCollection> geomColl = geomFactory->createGeometryCollection(std::move(geoms));
    std::unique_ptr<Geometry> hull = CoverageUnion::geomunion(geomColl.get());
    return hull;
}



} // namespace geos.algorithm.hull
} // namespace geos.algorithm
} // namespace geos
