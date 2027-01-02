/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (c) 2024 Martin Davis
 * Copyright (C) 2024 Paul Ramsey <pramsey@cleverelephant.ca>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <geos/algorithm/BoundaryNodeRule.h>
#include <geos/algorithm/LineIntersector.h>
#include <geos/algorithm/PointLocation.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/LineString.h>
#include <geos/operation/relateng/LinearBoundary.h>
#include <geos/constants.h>

#include <map>
#include <set>

using geos::algorithm::BoundaryNodeRule;
using geos::algorithm::LineIntersector;
using geos::algorithm::PointLocation;
using geos::geom::CoordinateXY;
using geos::geom::CoordinateSequence;
using geos::geom::LineString;


namespace geos {      // geos
namespace operation { // geos.operation
namespace relateng {  // geos.operation.relateng


LinearBoundary::LinearBoundary(std::vector<const LineString*>& lines, const BoundaryNodeRule& bnRule)
    : m_boundaryNodeRule(bnRule)
{
    //assert: dim(geom) == 1
    computeBoundaryPoints(lines, m_vertexDegree);
    m_hasBoundary = checkBoundary(m_vertexDegree);
}

/* private */
bool
LinearBoundary::checkBoundary(Coordinate::ConstIntMap& vertexDegree) const
{
    // Iterate over the map and test the values
    for (const auto& pair : vertexDegree) {
        int degree = pair.second;
        if (m_boundaryNodeRule.isInBoundary(degree)) {
            return true;
        }
    }
    return false;
}

/* public */
bool
LinearBoundary::hasBoundary() const
{
    return m_hasBoundary;
}

/* public */
bool
LinearBoundary::isCrossingOnBoundary(const LineIntersector& li) const
{
    if (!m_hasBoundary) {
        return false;
    }
    const CoordinateXY* a0 = li.getEndpoint(0, 0);
    const CoordinateXY* a1 = li.getEndpoint(0, 1);
    const CoordinateXY* b0 = li.getEndpoint(1, 0);
    const CoordinateXY* b1 = li.getEndpoint(1, 1);
    for (const auto& pair : m_vertexDegree) {
        if (!m_boundaryNodeRule.isInBoundary(pair.second)) {
            continue;
        }
        const CoordinateXY* p = pair.first;
        // Exact orientation/segment test identifies whether the true crossing
        // coincides with this boundary vertex, even if rounded coordinates differ.
        if (PointLocation::isOnSegment(*p, *a0, *a1) &&
            PointLocation::isOnSegment(*p, *b0, *b1)) {
            return true;
        }
    }
    return false;
}

/* public */
bool
LinearBoundary::isBoundary(const CoordinateXY* pt) const
{
    auto it = m_vertexDegree.find(pt);
    if (it == m_vertexDegree.end())
        return false;

    int degree = it->second;
    return m_boundaryNodeRule.isInBoundary(degree);
}

/* private static */
void
LinearBoundary::computeBoundaryPoints(std::vector<const LineString*>& lines, Coordinate::ConstIntMap& vertexDegree)
{
    for (const LineString* line : lines) {
        if (line->isEmpty())
            continue;
        const CoordinateSequence* cs = line->getCoordinatesRO();
        const Coordinate& cs0 = cs->getAt(0);
        const Coordinate& csn = cs->getAt(line->getNumPoints() - 1);
        addEndpoint(&cs0, vertexDegree);
        addEndpoint(&csn, vertexDegree);
    }
}

/* private static */
void
LinearBoundary::addEndpoint(const CoordinateXY *p, Coordinate::ConstIntMap& vertexDegree)
{
    int dim = 0;
    auto it = vertexDegree.find(p);

    if (it != vertexDegree.end()) {
        dim = it->second;
    }
    vertexDegree[p] = dim + 1;
}



} // namespace geos.operation.overlayng
} // namespace geos.operation
} // namespace geos




