/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2018-2025 ISciences, LLC
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <numeric>

#include <geos/algorithm/Length.h>
#include <geos/algorithm/locate/PointOnGeometryLocator.h>
#include <geos/operation/grid/Cell.h>
#include <geos/operation/grid/Crossing.h>
#include <geos/operation/grid/TraversalAreas.h>
#include <geos/operation/polygonize/Polygonizer.h>

#include <geos/util.h>

#define DEBUG_CELL 0
#include <iomanip>

#include "geos/geom/GeometryFactory.h"

using geos::geom::CoordinateXY;
using geos::geom::Geometry;
using geos::geom::GeometryFactory;

namespace geos::operation::grid {

// Report where we leave an Envelope e when moving from c1 to c2
static Crossing
crossing(const geom::Envelope& e, const CoordinateXY& c1, const CoordinateXY& c2)
{
    // vertical line
    if (c1.x == c2.x) {
        if (c2.y >= e.getMaxY()) {
            return Crossing{ Side::TOP, c1.x, e.getMaxY() };
        } else if (c2.y <= e.getMinY()) {
            return Crossing{ Side::BOTTOM, c1.x, e.getMinY() };
        //} else if (c2.x == e.getMinX()) {
        //    return Crossing{ Side::LEFT, c2.x, c2.y };
        //} else if (c2.x == e.getMaxX()) {
        //    return Crossing{ Side::RIGHT, c2.x, c2.y };
        } else {
            throw std::runtime_error("Never get here.");
        }
    }

    // horizontal line
    if (c1.y == c2.y) {
        if (c2.x >= e.getMaxX()) {
            return Crossing{ Side::RIGHT, e.getMaxX(), c1.y };
        } else if (c2.x <= e.getMinX()) {
            return Crossing{ Side::LEFT, e.getMinX(), c1.y };
        //} else if (c2.y == e.getMinY()) {
        //    return Crossing{ Side::BOTTOM, c2.x, c2.y };
        //} else if (c2.y == e.getMaxY()) {
        //    return Crossing{ Side::TOP, c2.x, c2.y };
        } else {
            throw std::runtime_error("Never get here");
        }
    }

    // Interpolate with the fraction of the segment's extent in x or y rather than with its slope, which
    // underflows to zero or overflows to infinity when the segment is nearly horizontal or vertical.
    const double dx = std::abs(c2.x - c1.x);
    const double dy = std::abs(c2.y - c1.y);

    const bool up = c2.y > c1.y;
    const bool right = c2.x > c1.x;

    if (up) {

        if (right) {
            // 1st quadrant
            const double y2 = c1.y + dy * ((e.getMaxX() - c1.x) / dx);

            if (y2 < e.getMaxY()) {
                return Crossing{ Side::RIGHT, e.getMaxX(), std::clamp(y2, e.getMinY(), e.getMaxY()) };
            } else {
                double x2 = c1.x + dx * ((e.getMaxY() - c1.y) / dy);
                return Crossing{ Side::TOP, std::clamp(x2, e.getMinX(), e.getMaxX()), e.getMaxY() };
            }
        } else {
            // 2nd quadrant
            const double y2 = c1.y + dy * ((c1.x - e.getMinX()) / dx);

            if (y2 < e.getMaxY()) {
                return Crossing{ Side::LEFT, e.getMinX(), std::clamp(y2, e.getMinY(), e.getMaxY()) };
            } else {
                double x2 = c1.x - dx * ((e.getMaxY() - c1.y) / dy);
                return Crossing{ Side::TOP, std::clamp(x2, e.getMinX(), e.getMaxX()), e.getMaxY() };
            }
        }
    } else {
        // For downward segments, we calculate constructed coordinates relative to c2, not c1. This is so the
        // same coordinate will be calculated regardless of the segment orientation. This is important for maintaining
        // valid polygon coverages (the same segment will be processed with opposite orientation along shared
        // boundaries)

        if (right) {
            // 4th quadrant
            const double y2 = c2.y + dy * ((c2.x - e.getMaxX()) / dx);

            if (y2 > e.getMinY()) {
                return Crossing{ Side::RIGHT, e.getMaxX(), std::clamp(y2, e.getMinY(), e.getMaxY()) };
            } else {
                double x2 = c2.x - dx * ((e.getMinY() - c2.y) / dy);
                return Crossing{ Side::BOTTOM, std::clamp(x2, e.getMinX(), e.getMaxX()), e.getMinY() };
            }
        } else {
            // 3rd quadrant
            const double y2 = c2.y + dy * ((e.getMinX() - c2.x) / dx);

            if (y2 > e.getMinY()) {
                return Crossing{ Side::LEFT, e.getMinX(), std::clamp(y2, e.getMinY(), e.getMaxY()) };
            } else {
                double x2 = c2.x + dx * ((e.getMinY() - c2.y) / dy);
                return Crossing{ Side::BOTTOM, std::clamp(x2, e.getMinX(), e.getMaxX()), e.getMinY() };
            }
        }
    }
}


double
Cell::getHeight() const
{
    return m_box.getHeight();
}

double
Cell::getWidth() const
{
    return m_box.getWidth();
}

double
Cell::getArea() const
{
    return m_box.getArea();
}

Side
Cell::getSide(const CoordinateXY& c) const
{
    if (c.x == m_box.getMinX()) {
        return Side::LEFT;
    } else if (c.x == m_box.getMaxX()) {
        return Side::RIGHT;
    } else if (c.y == m_box.getMinY()) {
        return Side::BOTTOM;
    } else if (c.y == m_box.getMaxY()) {
        return Side::TOP;
    }

    return Side::NONE;
}

void
Cell::forceExit()
{
    if (getLastTraversal().isExited()) {
        return;
    }

    const CoordinateXY& last = getLastTraversal().getLastCoordinate();

    if (getLocation(last) == Location::BOUNDARY) {
        getLastTraversal().forceExit(getSide(last));
    }
}

Cell::Location
Cell::getLocation(const CoordinateXY& c) const
{
    if (m_box.containsProperly(c)) {
        return Cell::Location::INSIDE;
    }

    if (m_box.contains(c)) {
        return Cell::Location::BOUNDARY;
    }

    return Cell::Location::OUTSIDE;
}

Traversal&
Cell::traversal_in_progress()
{
    if (m_traversals.empty() || m_traversals.back().isExited() || m_traversals.back().isClosedRing()) {
        m_traversals.emplace_back();
    }

    return m_traversals[m_traversals.size() - 1];
}

Traversal&
Cell::getLastTraversal()
{
    return m_traversals.at(m_traversals.size() - 1);
}

bool
Cell::take(const CoordinateXY& c, const CoordinateXY* prev_original, bool exitOnBoundary, const void* parentage)
{
    Traversal& t = traversal_in_progress();

    if (t.isEmpty()) {
#if DEBUG_CELL
        std::cout << std::setprecision(17);
        std::cout << "Entering " << m_box << " from " << getSide(c) << " at " << c << std::endl;
#endif

        t.enter(c, getSide(c), parentage);
        return true;
    }

    const auto loc = getLocation(c);
    const bool canTakeCoordinate = exitOnBoundary ? (loc == Location::INSIDE) : (loc != Location::OUTSIDE);

    if (canTakeCoordinate) {
#if DEBUG_CELL
        std::cout << "Still in " << m_box << " with " << c << std::endl;
#endif

        t.add(c);

        if (t.isClosedRing()) {
            t.forceExit(Side::NONE);
        }

        return true;
    } else if (loc == Location::BOUNDARY) {
        if (c.x == m_box.getMaxX()) {
            t.exit(c, Side::RIGHT);
        } else if (c.y == m_box.getMaxY()) {
            t.exit(c, Side::TOP);
        } else if (c.x == m_box.getMinX()) {
            t.exit(c, Side::LEFT);
        } else {
            t.exit(c, Side::BOTTOM);
        }
        return false;
    }

    // We need to calculate the coordinate of the cell exit point using only uninterpolated coordinates.
    // (The previous point in the traversal may be an interpolated coordinate.) If an interpolated coordinate
    // is used, it can cause an error in the relative position two traversals, inverting the fraction of
    // the cell that is considered covered. (See robustness regression test #7).
    Crossing x = prev_original ? crossing(m_box, *prev_original, c) : crossing(m_box, t.getLastCoordinate(), c);
    t.exit(x.getCoord(), x.getSide());

#if DEBUG_CELL
    std::cout << "Leaving " << m_box << " from " << x.getSide() << " at " << x.getCoord();
    std::cout << " on the way to " << c << std::endl;
#endif

    return false;
}

double
Cell::getTraversalLength() const
{
    return std::accumulate(m_traversals.begin(), m_traversals.end(), 0.0, [](double tot, const Traversal& t) {
        return tot + algorithm::Length::ofLine(t.getCoordinates());
    });
}

bool
Cell::isDetermined() const
{
    for (const auto& t : m_traversals) {
        if (t.isClosedRing()) {
            if (!t.isClosedRingWithArea()) {
                continue;
            }
        } else if (!t.isTraversed()) {
            continue;
        }

        if (t.hasMultipleUniqueCoordinates()) {
            return true;
        }
    }

    return false;
}

std::vector<const Traversal*>
Cell::getTraversals() const
{
    std::vector<const Traversal*> traversals;
    traversals.reserve(m_traversals.size());

    for (const auto& t : m_traversals) {
        if (t.isTraversed() || t.isClosedRingWithArea()) {
            traversals.push_back(&t);
        }
    }

    return traversals;
}

bool
Cell::isInsidePolygon(const geom::Envelope& env, algorithm::locate::PointOnGeometryLocator& locator)
{
    const int nx = 100;
    const int ny = 100;
    const double dx = env.getWidth() / nx;
    const double dy = env.getHeight() / ny;
    const double x0 = env.getMinX() + 0.5*dx;
    const double y0 = env.getMinY() + 0.5*dy;

    for (int i = 0; i < ny; i++) {
        for (int j = 0; j < nx; j++) {
            const CoordinateXY testPt{x0 + j*dx, y0 + i*dy};
            const auto loc = locator.locate(&testPt);
            if (loc == geom::Location::INTERIOR) {
                return true;
            }
            if (loc == geom::Location::EXTERIOR) {
                return false;
            }
        }
    }

    throw util::GEOSException("Could not determine if cell is inside polygon.");
}

double
Cell::getCoveredFraction(algorithm::locate::PointOnGeometryLocator& loc) const {
    auto coord_lists = getTraversals();
    try {
        return TraversalAreas::getLeftHandArea(m_box, coord_lists) / getArea();
    } catch (const util::GEOSException&) {
        return isInsidePolygon(getEnvelope(), loc) ? 1.0 : 0.0;
    }
}

std::unique_ptr<Geometry>
Cell::getCoveredPolygons(const GeometryFactory& gfact, algorithm::locate::PointOnGeometryLocator& loc) const
{
    auto coord_lists = getTraversals();
    try {
        return TraversalAreas::getLeftHandRings(gfact, m_box, coord_lists);
    } catch (const util::GEOSException&) {
        if (!isInsidePolygon(getEnvelope(), loc)) {
            return gfact.createPolygon();
        }

        std::vector<std::unique_ptr<Geometry>> geoms;
        auto envPoly = gfact.toGeometry(&getEnvelope());
        geoms.push_back(detail::down_cast<const geom::Polygon*>(envPoly.get())->getExteriorRing()->clone());

        for (const auto& traversal : coord_lists) {
            auto seq = std::make_shared<geom::CoordinateSequence>();
            seq->setPoints(traversal->getCoordinates());
            if (seq->size() > 1) {
                geoms.push_back(gfact.createLineString(std::move(seq)));
            }
        }

        auto coll = gfact.createMultiLineString(std::move(geoms));
        auto noded = coll->Union();

        polygonize::Polygonizer polygonizer;
        polygonizer.add(noded.get());

        auto polys = polygonizer.getPolygons();
        if (polys.size() == 1) {
            return std::move(polys.front());
        }

        return gfact.createMultiPolygon(std::move(polys));
    }
}

void Cell::getEdgePoints(Side s, std::vector<CoordinateXY> &edgePoints) const
{
    for (const Traversal& t : m_traversals) {
        const auto& coords = t.getCoordinates();

        for (const auto& c : coords) {
            if ((s == Side::LEFT && c.x == m_box.getMinX()) ||
                (s == Side::RIGHT && c.x == m_box.getMaxX()) ||
                (s == Side::BOTTOM && c.y == m_box.getMinY()) ||
                (s == Side::TOP && c.y == m_box.getMaxY())) {
                edgePoints.push_back(c);
            }
        }
    }
}

}
