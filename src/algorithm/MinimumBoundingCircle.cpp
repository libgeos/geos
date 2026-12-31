/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2013 Sandro Santilli <strk@kbt.io>
 * Copyright (C) 2005-2006 Refractions Research Inc.
 * Copyright (C) 2001-2002 Vivid Solutions Inc.
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************
 *
 * Last port: algorithm/MinimumBoundingCircle.java 2019-01-24
 *
 **********************************************************************/

#include <geos/algorithm/Angle.h>
#include <geos/algorithm/MinimumBoundingCircle.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/Envelope.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryCollection.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/LineString.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/Triangle.h>
#include <geos/util/GEOSException.h>
#include <geos/util.h>

#include <algorithm>
#include <cmath>  // sqrt
#include <memory> // for unique_ptr
#include <typeinfo>
#include <vector>

using namespace geos::geom;

namespace geos {
namespace algorithm { // geos.algorithm

/*public*/
std::unique_ptr<Geometry>
MinimumBoundingCircle::getCircle()
{
    //TODO: ensure the output circle contains the extremal points.
    //TODO: or maybe even ensure that the returned geometry contains ALL the input points?

    compute();
    if(centre.isNull()) {
        return std::unique_ptr<Geometry>(input->getFactory()->createPolygon());
    }
    std::unique_ptr<Geometry> centrePoint(input->getFactory()->createPoint(centre));
    if(radius == 0.0) {
        return centrePoint;
    }
    return centrePoint->buffer(radius);
}

static std::vector<CoordinateXY>
hullVertices(const Geometry& convexHull)
{
    std::vector<CoordinateXY> pts;
    convexHull.getCoordinates()->toVector(pts);
    if (pts.size() > 1 && pts.front().equals2D(pts.back())) {
        pts.pop_back();
    }
    return pts;
}

/*public*/
std::unique_ptr<Geometry>
MinimumBoundingCircle::getMaximumDiameter()
{
    // Both diameter methods have the same result for empty or single-point inputs.
    if (input->getNumPoints() <= 1) {
        return getDiameter();
    }

    // A farthest pair lies on the convex hull, but an endpoint can be
    // strictly inside the circle and absent from its defining points.
    const auto* factory = input->getFactory();
    const auto pts = hullVertices(*input->convexHull());
    if (pts.empty()) {
        return factory->createLineString();
    }
    if (pts.size() == 1) {
        return std::unique_ptr<Geometry>(factory->createPoint(pts.front()));
    }

    const auto pair = farthestPoints(pts);
    auto cs = detail::make_unique<CoordinateSequence>(2, input->hasZ(), input->hasM(), false);
    cs->setAt(pair.front(), 0);
    cs->setAt(pair.back(), 1);
    return factory->createLineString(std::move(cs));
}

/* private */
std::vector<CoordinateXY>
MinimumBoundingCircle::farthestPoints(const std::vector<CoordinateXY>& pts)
{
    const std::size_t n = pts.size();
    if (n == 2) {
        return pts;
    }

    double maxDistance = -1;
    std::vector<CoordinateXY> pair(2);
    auto consider = [&](const CoordinateXY& a, const CoordinateXY& b) {
        const double distance = std::hypot(a.x - b.x, a.y - b.y);
        if (distance > maxDistance) {
            pair[0] = a;
            pair[1] = b;
            maxDistance = distance;
        }
    };

    // Check small hulls directly (at most 120 pairs) to avoid the
    // overhead of comparing edge directions.
    if (n <= 16) {
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t k = i + 1; k < n; ++k) {
                consider(pts[i], pts[k]);
            }
        }
        return pair;
    }

    // Scale each direction before taking a cross product so that the
    // magnitude of an edge does not affect the comparison.
    auto direction = [&](std::size_t i) {
        const auto& a = pts[i % n];
        const auto& b = pts[(i + 1) % n];
        const double dx = b.x - a.x;
        const double dy = b.y - a.y;
        const double scale = std::max(std::abs(dx), std::abs(dy));
        return CoordinateXY(dx / scale, dy / scale);
    };

    // Rotating calipers. As an edge advances around the clockwise hull,
    // the opposite vertex advances in the same direction.
    std::size_t j = 1;
    for (std::size_t i = 0; i < n; ++i) {
        const auto edge = direction(i);
        auto turn = [&](std::size_t k) {
            const auto other = direction(k);
            return edge.x * other.y - edge.y * other.x;
        };

        while (true) {
            consider(pts[i], pts[j % n]);
            consider(pts[(i + 1) % n], pts[j % n]);
            // Include both opposite vertices when the edges are parallel.
            if (j + 1 == i + n || turn(j) > 0) {
                break;
            }
            ++j;
        }
    }
    return pair;
}

/*public*/
std::unique_ptr<Geometry>
MinimumBoundingCircle::getDiameter()
{
    compute();
    switch(extremalPts.size()) {
    case 0:
        return input->getFactory()->createLineString();
    case 1:
        return std::unique_ptr<Geometry>(input->getFactory()->createPoint(centre));
    }
    std::size_t len = 2;
    auto cs = detail::make_unique<CoordinateSequence>(len, input->hasZ(), input->hasM(), false);
    // TODO: handle case of 3 extremal points, by computing a line from one of
    // them through the centre point with len = 2*radius
    cs->setAt(extremalPts[0], 0);
    cs->setAt(extremalPts[1], 1);
    return input->getFactory()->createLineString(std::move(cs));
}


/*public*/
std::vector<CoordinateXY>
MinimumBoundingCircle::getExtremalPoints()
{
    compute();
    return extremalPts;
}

/*public*/
CoordinateXY
MinimumBoundingCircle::getCentre()
{
    compute();
    return centre;
}

/*public*/
double
MinimumBoundingCircle::getRadius()
{
    compute();
    return radius;
}

/*private*/
void
MinimumBoundingCircle::computeCentre()
{
    switch(extremalPts.size()) {
    case 0: {
        centre.setNull();
        break;
    }
    case 1: {
        centre = extremalPts[0];
        break;
    }
    case 2: {
        double xAvg = (extremalPts[0].x + extremalPts[1].x) / 2.0;
        double yAvg = (extremalPts[0].y + extremalPts[1].y) / 2.0;
        Coordinate c(xAvg, yAvg);
        centre = c;
        break;
    }
    case 3: {
        centre = Triangle::circumcentre(extremalPts[0], extremalPts[1], extremalPts[2]);
        break;
    }
    default: {
        throw util::GEOSException("Logic failure in MinimumBoundingCircle algorithm!");
    }
    }
}

/*private*/
void
MinimumBoundingCircle::compute()
{
    if(!extremalPts.empty()) {
        return;
    }

    computeCirclePoints();
    computeCentre();
    if(!centre.isNull()) {
        radius = centre.distance(extremalPts[0]);
    }
}

/*private*/
void
MinimumBoundingCircle::computeCirclePoints()
{
    // handle degenerate or trivial cases
    if(input->isEmpty()) {
        return;
    }
    if(input->getNumPoints() == 1) {
        extremalPts.push_back(*(input->getCoordinate()));
        return;
    }

    /*
     * The problem is simplified by reducing to the convex hull.
     * Computing the convex hull also has the useful effect of eliminating duplicate points
     */
    std::unique_ptr<Geometry> convexHull(input->convexHull());

    auto pts = hullVertices(*convexHull);

    /*
     * Optimization for the trivial case where the CH has fewer than 3 points
     */
    if(pts.size() <= 2) {
        extremalPts = pts;
        return;
    }

    // find a point P with minimum Y ordinate
    CoordinateXY P = lowestPoint(pts);

    // find a point Q such that the angle that PQ makes with the x-axis is minimal
    CoordinateXY Q = pointWitMinAngleWithX(pts, P);

    /*
     * Iterate over the remaining points to find
     * a pair or triplet of points which determine the minimal circle.
     * By the design of the algorithm,
     * at most <tt>pts.length</tt> iterations are required to terminate
     * with a correct result.
     */
    std::size_t i = 0, n = pts.size();
    while(i++ < n) {
        CoordinateXY R = pointWithMinAngleWithSegment(pts, P, Q);

        // if PRQ is obtuse, then MBC is determined by P and Q
        if(algorithm::Angle::isObtuse(P, R, Q)) {
            extremalPts.push_back(P);
            extremalPts.push_back(Q);
            return;
        }
        // if RPQ is obtuse, update baseline and iterate
        if(algorithm::Angle::isObtuse(R, P, Q)) {
            P = R;
            continue;
        }
        // if RQP is obtuse, update baseline and iterate
        if(algorithm::Angle::isObtuse(R, Q, P)) {
            Q = R;
            continue;
        }
        // otherwise all angles are acute, and the MBC is determined by the triangle PQR
        extremalPts.push_back(P);
        extremalPts.push_back(Q);
        extremalPts.push_back(R);
        return;
    }
    // never get here
    throw util::GEOSException("Logic failure in MinimumBoundingCircle algorithm!");
}

/*private*/
CoordinateXY
MinimumBoundingCircle::lowestPoint(std::vector<CoordinateXY>& pts)
{
    const CoordinateXY* min = &(pts[0]);
    for(const auto& pt : pts) {
        if(pt.y < min->y) {
            min = &pt;
        }
    }
    return *min;
}


/*private*/
CoordinateXY
MinimumBoundingCircle::pointWitMinAngleWithX(std::vector<CoordinateXY>& pts, CoordinateXY& P)
{
    double minSin = DoubleInfinity;
    CoordinateXY minAngPt;
    minAngPt.setNull();
    for(const auto& p : pts) {

        if(p == P) {
            continue;
        }

        /*
         * The sin of the angle is a simpler proxy for the angle itself
         */
        double dx = p.x - P.x;
        double dy = p.y - P.y;
        if(dy < 0) {
            dy = -dy;
        }
        double len = std::sqrt(dx * dx + dy * dy);
        double sin = dy / len;

        if(sin < minSin) {
            minSin = sin;
            minAngPt = p;
        }
    }
    return minAngPt;
}


/*private*/
CoordinateXY
MinimumBoundingCircle::pointWithMinAngleWithSegment(std::vector<CoordinateXY>& pts, CoordinateXY& P, CoordinateXY& Q)
{
    assert(!pts.empty());
    double minAng = DoubleInfinity;
    const CoordinateXY* minAngPt = &pts[0];

    for(const auto& p : pts) {
        if(p == P) {
            continue;
        }
        if(p == Q) {
            continue;
        }

        double ang = Angle::angleBetween(P, p, Q);
        if(ang < minAng) {
            minAng = ang;
            minAngPt = &p;
        }
    }
    return *minAngPt;
}


} // namespace geos.algorithm
} // namespace geos
