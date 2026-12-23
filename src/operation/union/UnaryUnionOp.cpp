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
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/Curve.h>
#include <geos/geom/Point.h>
#include <geos/geom/MultiPoint.h>
#include <geos/geom/MultiLineString.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/GeometryCollection.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryFilter.h>
#include <geos/geom/Location.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/SimpleCurve.h>
#include <geos/geom/Surface.h>
#include <geos/geom/util/GeometryCombiner.h>
#include <geos/algorithm/PointLocator.h>
#include <geos/util.h>

namespace {

bool
isZeroLength(const geos::geom::Curve& curve)
{
    if (curve.isEmpty()) {
        return false;
    }

    const geos::geom::CoordinateXY& first = curve.getStartCoordinate();
    if (!first.isValid()) {
        return false;
    }

    for (std::size_t i = 0, nCurves = curve.getNumCurves(); i < nCurves; ++i) {
        const geos::geom::CoordinateSequence* seq = curve.getCurveN(i)->getCoordinatesRO();
        for (std::size_t j = 0, nPts = seq->size(); j < nPts; ++j) {
            if (!seq->getAt<geos::geom::CoordinateXY>(j).equals2D(first)) {
                return false;
            }
        }
    }
    return true;
}

} // anonymous namespace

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

    struct Extracter : public geom::GeometryFilter {
        UnaryUnionOp& op;

        explicit Extracter(UnaryUnionOp& p_op) : op(p_op) {}

        void
        filter_ro(const geom::Geometry* g) override
        {
            switch (g->getGeometryTypeId()) {
                case geom::GEOS_POLYGON:
                case geom::GEOS_CURVEPOLYGON:
                    op.polygons.push_back(static_cast<const geom::Surface*>(g));
                    break;
                case geom::GEOS_LINESTRING:
                case geom::GEOS_LINEARRING:
                case geom::GEOS_CIRCULARSTRING:
                case geom::GEOS_COMPOUNDCURVE: {
                    const auto* c = static_cast<const geom::Curve*>(g);
                    if (isZeroLength(*c)) {
                        // A zero-length curve has the point-set of its single
                        // coordinate. OverlayNG drops collapsed edges, so union
                        // it as a Point instead.
                        op.collapsedLines.push_back(c);
                    }
                    else {
                        op.lines.push_back(c);
                    }
                    break;
                }
                case geom::GEOS_POINT:
                    op.points.push_back(static_cast<const geom::Point*>(g));
                    break;
                default:
                    break;
            }
        }
    };

    Extracter extracter(*this);
    geom.apply_ro(&extracter);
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
    if (!collapsedLines.empty()) {
        // OverlayPoints keeps the first point at each XY. Give explicit
        // points priority so a collapsed curve can't replace their Z or M.
        std::vector<std::unique_ptr<geom::Point>> allPoints;
        allPoints.reserve(points.size() + collapsedLines.size());
        for (const auto* point : points) {
            allPoints.push_back(point->clone());
        }
        for (const auto* curve : collapsedLines) {
            allPoints.push_back(curve->getStartPoint());
        }
        auto ptGeom = geomFact->buildGeometry(std::move(allPoints));
        unionPoints = unionNoOpt(*ptGeom);
    }
    else if (!points.empty()) {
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
    else if (!unionLA.get() || (!collapsedLines.empty() && unionLA->isEmpty() && !unionPoints->isEmpty())) {
        // Do not combine an empty lineal/areal result with non-empty points
        // produced from collapsed lines.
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
