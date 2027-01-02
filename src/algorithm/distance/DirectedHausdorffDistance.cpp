/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2026 Martin Davis
 * Copyright (C) 2026 Jeroen Bloemscheer
 * Copyright (C) 2026 ISciences LLC
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************
 *
 * Last port: algorithm/distance/DirectedHausdorffDistance.java (aff11591)
 *
 **********************************************************************/

#include <geos/algorithm/distance/DirectedHausdorffDistance.h>

#include <geos/algorithm/construct/IndexedPointInPolygonsLocator.h>
#include <geos/algorithm/construct/LargestEmptyCircle.h>
#include <geos/geom/CircularArc.h>
#include <geos/geom/CircularString.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/CompoundCurve.h>
#include <geos/geom/Dimension.h>
#include <geos/geom/Envelope.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryComponentFilter.h>
#include <geos/geom/LineString.h>
#include <geos/geom/Location.h>
#include <geos/geom/Point.h>
#include <geos/operation/distance/IndexedFacetDistance.h>
#include <geos/util/IllegalArgumentException.h>

#include <cmath>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

using geos::algorithm::construct::IndexedPointInPolygonsLocator;
using geos::algorithm::construct::LargestEmptyCircle;
using geos::geom::CircularArc;
using geos::geom::CircularString;
using geos::geom::CompoundCurve;
using geos::geom::CoordinateSequence;
using geos::geom::CoordinateXY;
using geos::geom::Dimension;
using geos::geom::Envelope;
using geos::geom::Geometry;
using geos::geom::GeometryComponentFilter;
using geos::geom::LineString;
using geos::geom::Location;
using geos::geom::Point;
using geos::geom::SimpleCurve;
using geos::operation::distance::IndexedFacetDistance;

namespace geos {
namespace algorithm {
namespace distance {

namespace {

constexpr double EMPTY_DISTANCE = std::numeric_limits<double>::quiet_NaN();
constexpr double AUTO_TOLERANCE_FACTOR = 1.0e4;
constexpr double AREA_INTERIOR_TOLERANCE_FACTOR = 20;
constexpr double FULLY_WITHIN_TOLERANCE_FACTOR = 10 * AUTO_TOLERANCE_FACTOR;

} // namespace

class DirectedHausdorffDistance::TargetDistance {
public:
    explicit TargetDistance(const Geometry& geom)
        : distanceToFacets(&geom)
        , isArea(geom.getDimension() >= Dimension::A)
    {
        if (isArea) {
            util::ensureNoCurvedComponents(geom);
            ptInArea = std::make_unique<IndexedPointInPolygonsLocator>(geom);
        }
    }

    CoordinateXY nearestFacetPoint(const CoordinateXY& p) const
    {
        CoordinateXY np = distanceToFacets.nearestPoint(p);
        return np;
    }

    CoordinateXY nearestPoint(const CoordinateXY& p) const
    {
        if (ptInArea) {
            if (ptInArea->locate(&p) != Location::EXTERIOR) {
                return p;
            }
        }
        return distanceToFacets.nearestPoint(p);
    }

    bool isPointInterior(const CoordinateXY& p) const
    {
        if (!isArea) {
            return false;
        }
        return ptInArea->locate(&p) == Location::INTERIOR;
    }

    bool isSegmentInterior(const CoordinateXY& p0, const CoordinateXY& p1) const
    {
        if (!isArea) {
            return false;
        }
        double segDist = distanceToFacets.distanceSegment(p0, p1);
        if (segDist == 0.0) {
            return false;
        }
        return isPointInterior(p0);
    }

    bool isArcInterior(const CoordinateXY& p0, const CoordinateXY& p1, const CoordinateXY& p2) const
    {
        if (!isArea) {
            return false;
        }
        double arcDist = distanceToFacets.distanceArc(p0, p1, p2);
        if (arcDist == 0.0) {
            return false;
        }
        return isPointInterior(p0);
    }

    /// JTS isSameOrCollinear: both endpoints project onto the same target segment.
    bool isSameOrCollinear(const CoordinateXY& p0, const CoordinateXY& p1) const
    {
        const auto f0 = distanceToFacets.nearestLocation(p0);
        const auto f1 = distanceToFacets.nearestLocation(p1);
        return f0.isSameSegment(f1);
    }

private:
    IndexedFacetDistance distanceToFacets;
    bool isArea;
    std::unique_ptr<IndexedPointInPolygonsLocator> ptInArea;
};

DirectedHausdorffDistance::DHDSegment
DirectedHausdorffDistance::DHDSegment::create(const CircularArc& arc, TargetDistance& dist)
{
    DHDSegment seg(arc);
    seg.init(dist);
    return seg;
}

DirectedHausdorffDistance::DHDSegment
DirectedHausdorffDistance::DHDSegment::create(const CoordinateXY& p0, const CoordinateXY& p1, TargetDistance& dist)
{
    DHDSegment seg(p0, p1);
    seg.init(dist);
    return seg;
}

DirectedHausdorffDistance::DHDSegment
DirectedHausdorffDistance::DHDSegment::create(const DHDSegment& prevSeg, const CoordinateXY& p1, TargetDistance& dist)
{
    DHDSegment seg(prevSeg.p1(), p1);
    seg.init(prevSeg.nearPt1, dist);
    return seg;
}

DirectedHausdorffDistance::PointPair
DirectedHausdorffDistance::DHDSegment::getMaxDistPts() const
{
    double dist0 = p0().distance(nearPt0);
    double dist1 = p1().distance(nearPt1);
    if (dist0 > dist1) {
        return DirectedHausdorffDistance::PointPair{p0(), nearPt0};
    }
    return DirectedHausdorffDistance::PointPair{p1(), nearPt1};
}

std::array<DirectedHausdorffDistance::DHDSegment, 2>
DirectedHausdorffDistance::DHDSegment::bisect(DirectedHausdorffDistance::TargetDistance& dist) const
{
    if (isCurved()) {

        const auto splitArcs = getArc().splitAtPoint(getArc().p1());

        const CoordinateXY& mid = splitArcs.first.p2();
        CoordinateXY nearPtMid = dist.nearestPoint(mid);

        return {
            DHDSegment(splitArcs.first, nearPt0, nearPtMid),
            DHDSegment(splitArcs.second, nearPtMid, nearPt1)
        };
    }

    CoordinateXY mid((p0().x + p1().x) / 2.0, (p0().y + p1().y) / 2.0);
    CoordinateXY nearPtMid = dist.nearestPoint(mid);

    return {
        DHDSegment(p0(), nearPt0, mid, nearPtMid),
        DHDSegment(mid, nearPtMid, p1(), nearPt1)
    };
}

DirectedHausdorffDistance::DHDSegment::DHDSegment(const CoordinateXY& p0_, const CoordinateXY& p1_)
    : m_pts{std::array<CoordinateXY, 2>{p0_, p1_}}
    , maxDistanceBound(-std::numeric_limits<double>::infinity())
    , maxDistance(0.0)
{}

DirectedHausdorffDistance::DHDSegment::DHDSegment(const CoordinateXY& p0_, const CoordinateXY& nearPt0_,
           const CoordinateXY& p1_, const CoordinateXY& nearPt1_)
    : m_pts{std::array<CoordinateXY, 2>{p0_, p1_}}
    , nearPt0(nearPt0_)
    , nearPt1(nearPt1_)
    , maxDistanceBound(-std::numeric_limits<double>::infinity())
    , maxDistance(0.0)
{
    computeMaxDistances();
}

DirectedHausdorffDistance::DHDSegment::DHDSegment(const CircularArc& arc)
    : m_pts{arc}
    , maxDistanceBound(-std::numeric_limits<double>::infinity())
    , maxDistance(0.0)
{}

DirectedHausdorffDistance::DHDSegment::DHDSegment(const CircularArc& arc, const CoordinateXY& nearPt0_, const CoordinateXY& nearPt1_)
    : m_pts{arc}
    , nearPt0(nearPt0_)
    , nearPt1(nearPt1_)
    , maxDistanceBound(-std::numeric_limits<double>::infinity())
    , maxDistance(0.0)
{
    computeMaxDistances();
}

void
DirectedHausdorffDistance::DHDSegment::init(const TargetDistance& dist)
{
    nearPt0 = dist.nearestPoint(p0());
    nearPt1 = dist.nearestPoint(p1());
    computeMaxDistances();
}

void
DirectedHausdorffDistance::DHDSegment::init(const CoordinateXY& nearest0, const TargetDistance& dist)
{
    nearPt0 = nearest0;
    nearPt1 = dist.nearestPoint(p1());
    computeMaxDistances();
}

void
DirectedHausdorffDistance::DHDSegment::computeMaxDistances()
{
    double dist0 = p0().distance(nearPt0);
    double dist1 = p1().distance(nearPt1);
    maxDistance = std::max(dist0, dist1);
    maxDistanceBound = maxDistance + getLength() / 2.0; // TODO tighten this for arcs?
}

/* static */
double
DirectedHausdorffDistance::pairDistance(const std::optional<PointPair>& pts)
{
    if (!pts) {
        return EMPTY_DISTANCE;
    }
    return (*pts)[0].distance((*pts)[1]);
}

/* static */
DirectedHausdorffDistance::PointPair
DirectedHausdorffDistance::pair(const CoordinateXY& p0, const CoordinateXY& p1)
{
    return PointPair{p0, p1};
}

/* static */
double
DirectedHausdorffDistance::computeTolerance(const Geometry& geom)
{
    return geom.getEnvelopeInternal()->getDiameter() / AUTO_TOLERANCE_FACTOR;
}

/* static */
bool
DirectedHausdorffDistance::isBeyond(
    const Envelope& envA, const Envelope& envB, double maxDistance)
{
    if (envA.isNull() || envB.isNull()) {
        return false;
    }
    return envA.getMinX() < envB.getMinX() - maxDistance
        || envA.getMinY() < envB.getMinY() - maxDistance
        || envA.getMaxX() > envB.getMaxX() + maxDistance
        || envA.getMaxY() > envB.getMaxY() + maxDistance;
}

bool
DirectedHausdorffDistance::isInterior(const DHDSegment& seg) const
{
    if (seg.getMaxDistance() > 0.0) {
        return false;
    }

    if (seg.isCurved()) {
        const auto& arc = seg.getArc();
        return targetDistance->isArcInterior(arc.p0(), arc.p1(), arc.p2());
    }

    return targetDistance->isSegmentInterior(seg.getEndpoint(0), seg.getEndpoint(1));
}

/* static */
bool
DirectedHausdorffDistance::isValidLimit(double limit)
{
    return limit >= 0.0;
}

/* static */
bool
DirectedHausdorffDistance::isBeyondLimit(double maxDist, double maxDistanceLimit)
{
    return maxDistanceLimit >= 0 && maxDist > maxDistanceLimit;
}

/* static */
bool
DirectedHausdorffDistance::isWithinLimit(double maxDist, double maxDistanceLimit)
{
    return maxDistanceLimit >= 0 && maxDist <= maxDistanceLimit;
}

/* static */
double
DirectedHausdorffDistance::distance(const Geometry& a, const Geometry& b)
{
    DirectedHausdorffDistance hd(b);
    return pairDistance(hd.farthestPoints(a));
}

/* static */
double
DirectedHausdorffDistance::distance(const Geometry& a, const Geometry& b, double tolerance)
{
    DirectedHausdorffDistance hd(b);
    return pairDistance(hd.farthestPoints(a, tolerance));
}

/* static */
std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::distancePoints(const Geometry& a, const Geometry& b)
{
    DirectedHausdorffDistance dhd(b);
    return dhd.farthestPoints(a);
}

/* static */
std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::distancePoints(
    const Geometry& a, const Geometry& b, double tolerance)
{
    DirectedHausdorffDistance dhd(b);
    return dhd.farthestPoints(a, tolerance);
}

/* static */
std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::hausdorffDistancePoints(const Geometry& a, const Geometry& b)
{
    DirectedHausdorffDistance hdAB(b);
    auto ptsAB = hdAB.farthestPoints(a);
    DirectedHausdorffDistance hdBA(a);
    auto ptsBA = hdBA.farthestPoints(b);

    if (!ptsAB) {
        return ptsBA ? std::optional<PointPair>(pair((*ptsBA)[1], (*ptsBA)[0])) : std::nullopt;
    }
    if (!ptsBA) {
        return ptsAB;
    }
    if (pairDistance(ptsBA) > pairDistance(ptsAB)) {
        return pair((*ptsBA)[1], (*ptsBA)[0]);
    }
    return ptsAB;
}

/* static */
double
DirectedHausdorffDistance::hausdorffDistance(const Geometry& a, const Geometry& b)
{
    return pairDistance(hausdorffDistancePoints(a, b));
}

/* static */
bool
DirectedHausdorffDistance::isFullyWithinDistance(
    const Geometry& a, const Geometry& b, double maxDistance)
{
    DirectedHausdorffDistance hd(b);
    return hd.isFullyWithinDistance(a, maxDistance);
}

/* static */
bool
DirectedHausdorffDistance::isFullyWithinDistance(
    const Geometry& a, const Geometry& b, double maxDistance, double tolerance)
{
    DirectedHausdorffDistance hd(b);
    return hd.isFullyWithinDistance(a, maxDistance, tolerance);
}

DirectedHausdorffDistance::DirectedHausdorffDistance(const Geometry& geom)
    : target(geom)
    , targetDistance(std::make_unique<TargetDistance>(geom))
{}

DirectedHausdorffDistance::~DirectedHausdorffDistance() = default;

bool
DirectedHausdorffDistance::isFullyWithinDistance(
    const Geometry& geom, double maxDistance) const
{
    double tolerance = maxDistance / FULLY_WITHIN_TOLERANCE_FACTOR;
    return isFullyWithinDistance(geom, maxDistance, tolerance);
}

bool
DirectedHausdorffDistance::isFullyWithinDistance(
    const Geometry& geom, double maxDistance, double tolerance) const
{
    if (geom.isEmpty() || target.isEmpty()) {
        return false;
    }
    if (isBeyond(*geom.getEnvelopeInternal(), *target.getEnvelopeInternal(), maxDistance)) {
        return false;
    }
    auto maxDistCoords = computeDistancePoints(geom, tolerance, maxDistance);
    if (!maxDistCoords) {
        return false;
    }
    return pairDistance(maxDistCoords) <= maxDistance;
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::farthestPoints(const Geometry& geom) const
{
    return farthestPoints(geom, computeTolerance(geom));
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::farthestPoints(const Geometry& geom, double tolerance) const
{
    return computeDistancePoints(geom, tolerance, -1.0);
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::computeDistancePoints(
    const Geometry& geom, double tolerance, double maxDistanceLimit) const
{
    if (tolerance < 0.0) {
        throw util::IllegalArgumentException("Tolerance must be non-negative");
    }
    if (geom.isEmpty() || target.isEmpty()) {
        return std::nullopt;
    }
    if (geom.getDimension() == Dimension::P) {
        return computeForPoints(geom, maxDistanceLimit);
    }
    if (geom.getDimension() == Dimension::A) {
        util::ensureNoCurvedComponents(geom);
    }

    // Distance to a convex set is convex, so its maximum over a straight
    // edge or polygon is attained at a vertex. Zero tolerance checks the
    // original edges without subdividing them.
    const auto type = target.getGeometryTypeId();
    const bool knownConvex = type == geom::GEOS_POINT
        || (type == geom::GEOS_LINESTRING && target.getNumPoints() == 2)
        // A retraced ring can pass isRectangle() with zero area.
        || (target.isRectangle() && target.getArea() > 0.0);
    if (knownConvex && !geom.hasCurvedTypes()
        && geom.isDimensionStrict(geom.getDimension())) {
        return computeForEdges(geom, 0.0, maxDistanceLimit);
    }

    auto maxDistPtsEdge = computeForEdges(geom, tolerance, maxDistanceLimit);
    if (isBeyondLimit(pairDistance(maxDistPtsEdge), maxDistanceLimit)) {
        return maxDistPtsEdge;
    }
    if (geom.getDimension() == Dimension::A) {
        auto maxDistPtsInterior = computeForAreaInterior(geom, tolerance);
        if (maxDistPtsInterior
            && pairDistance(maxDistPtsInterior) > pairDistance(maxDistPtsEdge)) {
            return maxDistPtsInterior;
        }
    }
    return maxDistPtsEdge;
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::computeForPoints(
    const Geometry& geom, double maxDistanceLimit) const
{
    double maxDist = -1.0;
    std::optional<PointPair> maxDistPtsAB;

    struct PointFilter : public GeometryComponentFilter {
        PointFilter(TargetDistance& td, double& md, std::optional<PointPair>& pts,
                    double limit)
            : targetDistance(td), maxDist(md), maxDistPtsAB(pts), maxDistanceLimit(limit), done(false)
        {}

        bool isDone() override {
            return done;
        }

        void filter_ro(const Geometry* geomElem) override
        {
            if (geomElem->getGeometryTypeId() != geom::GEOS_POINT) {
                return;
            }

            const CoordinateXY* pA = geomElem->getCoordinate();
            CoordinateXY pB = targetDistance.nearestPoint(*pA);
            double dist = pA->distance(pB);
            bool interior = dist > 0 && targetDistance.isPointInterior(*pA);
            if (interior) {
                dist = 0;
                pB = *pA;
            }
            if (dist > maxDist) {
                maxDist = dist;
                maxDistPtsAB = DirectedHausdorffDistance::pair(*pA, pB);
            }
            if (DirectedHausdorffDistance::isValidLimit(maxDistanceLimit)
                && DirectedHausdorffDistance::isBeyondLimit(maxDist, maxDistanceLimit)) {
                done = true;
            }
        }

        TargetDistance& targetDistance;
        double& maxDist;
        std::optional<PointPair>& maxDistPtsAB;
        double maxDistanceLimit;
        bool done;
    };

    PointFilter filter(*targetDistance, maxDist, maxDistPtsAB, maxDistanceLimit);
    geom.apply_ro(&filter);
    return maxDistPtsAB;
}

void
DirectedHausdorffDistance::addArcs(const std::vector<CircularArc>& arcs, std::priority_queue<DHDSegment>& segQueue) const
{
    std::optional<DHDSegment> segMaxDist;
    //std::optional<DHDSegment> prevSeg;

    // TODO: add prevSeg optimization to avoid repeated distance calculation
    for (const auto& arc : arcs) {
        DHDSegment seg = DHDSegment::create(arc, *targetDistance);
        //prevSeg = seg;

        //-- don't add segment if it can't be further away then current max
        if (!segMaxDist || seg.getMaxDistanceBound() > segMaxDist->getMaxDistance()) {
            // Don't add interior segments, since their distance must be zero.
            addNonInterior(seg, segQueue);
        }

        if (!segMaxDist || seg.getMaxDistance() > segMaxDist->getMaxDistance()) {
            segMaxDist = seg;
        }
    }
}

void
DirectedHausdorffDistance::addSegments(const geom::CoordinateSequence& pts, std::priority_queue<DHDSegment>& segQueue) const
{
    std::optional<DHDSegment> segMaxDist;
    std::optional<DHDSegment> prevSeg;
    for (std::size_t i = 0; i < pts.getSize() - 1; i++) {
        DHDSegment seg = (i == 0) ? DHDSegment::create(pts[i], pts[i + 1], *targetDistance) :DHDSegment::create(*prevSeg, pts[i + 1], *targetDistance);
        prevSeg = seg;

        //-- don't add segment if it can't be further away then current max
        if (!segMaxDist || seg.getMaxDistanceBound() > segMaxDist->getMaxDistance()) {
            // Don't add interior segments, since their distance must be zero.
            addNonInterior(seg, segQueue);
        }

        if (!segMaxDist || seg.getMaxDistance() > segMaxDist->getMaxDistance()) {
            segMaxDist = seg;
        }
    }
}

void
DirectedHausdorffDistance::addNonInterior(const DHDSegment& segment, std::priority_queue<DHDSegment>& segQueue) const
{
    // discard segment if it is interior to a polygon
    if (isInterior(segment)) {
        return;
    }

    segQueue.push(segment);
}

std::priority_queue<DirectedHausdorffDistance::DHDSegment>
DirectedHausdorffDistance::createSegQueue(const Geometry& geom) const
{
    std::priority_queue<DHDSegment> priq;

    struct LineFilter : public GeometryComponentFilter {
        explicit LineFilter(const DirectedHausdorffDistance& dist, std::priority_queue<DHDSegment>& q)
            : dhd(dist), segQueue(q)
        {}

        void filter_ro(const Geometry* g) override {
            if (g->isEmpty()) {
                return;
            }

            if (const auto* sc = dynamic_cast<const SimpleCurve*>(g)) {
                const auto* pts = sc->getCoordinatesRO();

                if (sc->isCurved()) {
                    const auto* cs = detail::down_cast<const CircularString*>(sc);
                    dhd.addArcs(cs->getArcs(), segQueue);
                } else {
                    dhd.addSegments(*pts, segQueue);
                }
            } else if (g->getGeometryTypeId() == geom::GEOS_COMPOUNDCURVE) {
                const auto* cc = detail::down_cast<const CompoundCurve*>(g);

                for (std::size_t i = 0; i < cc->getNumCurves(); ++i) {
                    filter_ro(cc->getCurveN(i));
                }
            }
        }

    private:
        const DirectedHausdorffDistance& dhd;
        std::priority_queue<DHDSegment>& segQueue;
    };

    LineFilter filter(*this, priq);
    geom.apply_ro(&filter);

    return priq;
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::computeForEdges(
    const Geometry& geom, double tolerance, double maxDistanceLimit) const
{
    std::priority_queue<DHDSegment> segQueue = createSegQueue(geom);

    std::optional<DHDSegment> segMaxDist;
    while (!segQueue.empty()) {
        DHDSegment segMaxBound = segQueue.top();
        segQueue.pop();

        // Save if segment point is farther than current farthest
        if (!segMaxDist || segMaxBound.getMaxDistance() > segMaxDist->getMaxDistance()) {
            segMaxDist = segMaxBound;
        }

        // Stop searching if remaining items in queue must all be closer
        // than the current maximum distance.
        if (segMaxBound.getMaxDistanceBound() <= segMaxDist->getMaxDistance()) {
            break;
        }

        // If maxDistanceLimit is specified, can stop searching if:
        // - if segment distance bound is less than distance limit, no other segment can be farther
        // - if a point of segment is farther than limit, isFullyWithin must be false
        if (isValidLimit(maxDistanceLimit)) {
            if (isWithinLimit(segMaxBound.getMaxDistanceBound(), maxDistanceLimit)
                || isBeyondLimit(segMaxBound.getMaxDistance(), maxDistanceLimit)) {
                break;
            }
        }

        // Check for equal or collinear segments.
        // If so, don't bisect the segment further.
        // This greatly improves performance when the inputs
        // have identical or collinear segments
        // (in particular, the case when the inputs are identical).
        if (segMaxBound.getMaxDistance() == 0.0
            && !segMaxBound.isCurved()
            && targetDistance->isSameOrCollinear(
                segMaxBound.getEndpoint(0), segMaxBound.getEndpoint(1))) {
            continue;
        }

        // If segment is longer than tolerance
        // it might provide a better max distance point,
        // so bisect and keep searching.
        if (tolerance > 0 && segMaxBound.getLength() > tolerance) {
            auto bisects = segMaxBound.bisect(*targetDistance);
            addNonInterior(bisects[0], segQueue);
            addNonInterior(bisects[1], segQueue);
        }
    }

    // A segment at maximum distance was found.
    // Return the farthest point pair
    if (segMaxDist) {
        return segMaxDist->getMaxDistPts();
    }

    // No DHD segment was found.
    // This must be because all were inside the target.
    // In this case distance is zero.
    // Return a single coordinate of the input as a representative point
    const CoordinateXY *maxPt = geom.getCoordinate();
    if (!maxPt) {
        return std::nullopt;
    }
    return pair(*maxPt, *maxPt);
}

std::optional<DirectedHausdorffDistance::PointPair>
DirectedHausdorffDistance::computeForAreaInterior(
    const Geometry& geom, double tolerance) const
{
    if (tolerance <= 0.0) {
        return std::nullopt;
    }
    const Geometry& polygonal = geom;
    if (polygonal.getEnvelopeInternal()->disjoint(target.getEnvelopeInternal())) {
        return std::nullopt;
    }

    LargestEmptyCircle lec(&target, &polygonal, tolerance * AREA_INTERIOR_TOLERANCE_FACTOR);
    auto centerPt = lec.getCenter();
    const CoordinateXY* ptA = centerPt->getCoordinate();
    if (!ptA) {
        return std::nullopt;
    }
    if (targetDistance->isPointInterior(*ptA)) {
        return std::nullopt;
    }
    CoordinateXY ptB = targetDistance->nearestFacetPoint(*ptA);
    return pair(*ptA, ptB);
}

} // namespace distance
} // namespace algorithm
} // namespace geos
