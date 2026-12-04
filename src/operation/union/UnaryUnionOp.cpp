/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2011 Sandro Santilli <strk@kbt.io
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************
 *
 * Last port: operation/union/UnaryUnionOp.java r320 (JTS-1.12)
 *
 **********************************************************************/

#include <memory> // for unique_ptr
#include <cassert> // for assert
#include <algorithm> // for copy

#include <geos/operation/union/UnaryUnionOp.h>
#include <geos/operation/union/CascadedPolygonUnion.h>
#include <geos/operation/union/PointGeometryUnion.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/Point.h>
#include <geos/geom/MultiPoint.h>
#include <geos/geom/MultiLineString.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/GeometryCollection.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/LineString.h>
#include <geos/geom/Location.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/util/GeometryCombiner.h>
#include <geos/algorithm/PointLocator.h>
#include <geos/util.h>

using geos::geom::util::GeometryExtracter;

namespace geos {
namespace operation { // geos::operation
namespace geounion {  // geos::operation::geounion

/*private*/
std::unique_ptr<geom::Geometry>
UnaryUnionOp::unionWithNull(std::unique_ptr<geom::Geometry> g0,
                            std::unique_ptr<geom::Geometry> g1)
{
    std::unique_ptr<geom::Geometry> ret;
    if((! g0.get()) && (! g1.get())) {
        return ret;
    }

    if(! g0.get()) {
        return g1;
    }
    if(! g1.get()) {
        return g0;
    }

    ret = g0->Union(g1.get());
    return ret;
}

void
UnaryUnionOp::extract(const geom::Geometry& geom)
{
    if(! geomFact) {
        geomFact = geom.getFactory();
    }

    const auto firstNewLine = static_cast<std::ptrdiff_t>(lines.size());

    GeometryExtracter::extract<geom::Surface>(geom, polygons);
    GeometryExtracter::extract<geom::Curve>(geom, lines);
    GeometryExtracter::extract<geom::Point>(geom, points);

    // A zero-length LineString has the point-set of its coordinate.
    // OverlayNG drops it as a collapsed edge, so union it as a Point.
    auto kept = lines.begin() + firstNewLine;
    for (auto it = kept; it != lines.end(); ++it) {
        const auto* line = dynamic_cast<const geom::LineString*>(*it);
        if (line && !line->isEmpty() && line->getLength() == 0) {
            geom::CoordinateXYZM coord;
            line->getCoordinatesRO()->getAt(0, coord);
            collapsedLines.emplace_back(geomFact->createPoint(coord));
            points.push_back(collapsedLines.back().get());
        }
        else {
            *kept++ = *it;
        }
    }
    lines.erase(kept, lines.end());
}

/*public*/
std::unique_ptr<geom::Geometry>
UnaryUnionOp::Union(geos::util::ProgressFunction* progressFunction)
{
    typedef std::unique_ptr<geom::Geometry> GeomPtr;

    GeomPtr ret;
    if(! geomFact) {
        return ret;
    }

    /*
     * For points and lines, only a single union operation is
     * required, since the OGC model allows self-intersecting
     * MultiPoint and MultiLineStrings.
     * This is not the case for polygons, so Cascaded Union is required.
     */

    GeomPtr unionPoints;
    if(!points.empty()) {
        GeomPtr ptGeom = geomFact->buildGeometry(points.begin(),
                         points.end());
        unionPoints = unionNoOpt(*ptGeom);
    }

    GeomPtr unionLines;
    if(!lines.empty()) {
        auto combinedLines = geomFact->buildGeometry(lines.begin(), lines.end());
        unionLines = unionNoOpt(*combinedLines);
    }

    GeomPtr unionPolygons;
    if(!polygons.empty()) {
        unionPolygons = CascadedPolygonUnion::Union(polygons.begin(), polygons.end(), unionFunction, progressFunction);
    }

    /*
     * Performing two unions is somewhat inefficient,
     * but is mitigated by unioning lines and polygons first
     * (since point union can be done efficiently
     * against a collection of lines and polygons)
     */

    GeomPtr unionLA = unionWithNull(std::move(unionLines), std::move(unionPolygons));


    if(! unionPoints.get()) {
        ret = std::move(unionLA);
    }
    else if(! unionLA.get()) {
        ret = std::move(unionPoints);
    }
    else {
        ret = PointGeometryUnion::Union(*unionPoints, *unionLA);
    }

    if(! ret.get()) {
        ret = geomFact->createGeometryCollection();
    }

    if (polygons.empty() && progressFunction) {
        (*progressFunction)(1.0, "");
    }

    return ret;

}

} // namespace geos::operation::union
} // namespace geos::operation
} // namespace geos
