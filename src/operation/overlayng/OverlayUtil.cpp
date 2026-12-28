/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2020 Paul Ramsey <pramsey@cleverelephant.ca>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <geos/operation/overlayng/OverlayUtil.h>

#include <geos/operation/overlayng/InputGeometry.h>
#include <geos/operation/overlayng/OverlayGraph.h>
#include <geos/geom/CircularString.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/Envelope.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/PrecisionModel.h>
#include <geos/operation/overlayng/OverlayNG.h>
#include <geos/operation/overlayng/RobustClipEnvelopeComputer.h>
#include <geos/util/Assert.h>

#include <algorithm>
#include <cmath>


namespace geos {      // geos
namespace operation { // geos.operation
namespace overlayng { // geos.operation.overlayng

using namespace geos::geom;

/*public static*/
bool
OverlayUtil::isFloating(const PrecisionModel* pm)
{
    if (pm == nullptr) return true;
    return pm->isFloating();
}

/*private static*/
double
OverlayUtil::safeExpandDistance(const Envelope* env, const PrecisionModel* pm)
{
    double envExpandDist;
    if (isFloating(pm)) {
        // if PM is FLOAT then there is no scale factor, so add 10%
        double minSize = std::min(env->getHeight(), env->getWidth());
        // heuristic to ensure zero-width envelopes don't cause total clipping
        if (minSize <= 0.0) {
            minSize = std::max(env->getHeight(), env->getWidth());
        }
        envExpandDist = SAFE_ENV_BUFFER_FACTOR * minSize;
    }
    else {
        // if PM is fixed, add a small multiple of the grid size
        double gridSize = 1.0 / pm->getScale();
        envExpandDist = SAFE_ENV_GRID_FACTOR * gridSize;
    }
    return envExpandDist;
}

/*private static*/
bool
OverlayUtil::safeEnv(const Envelope* env, const PrecisionModel* pm, Envelope& rsltEnvelope)
{
    double envExpandDist = safeExpandDistance(env, pm);
    rsltEnvelope = *env;
    rsltEnvelope.expandBy(envExpandDist);
    return true;
}

/*private static*/
bool
OverlayUtil::resultEnvelope(int opCode, const InputGeometry* inputGeom, const PrecisionModel* pm, Envelope& rsltEnvelope)
{
    switch (opCode) {
        case OverlayNG::INTERSECTION: {
            // use safe envelopes for intersection to ensure they contain rounded coordinates
            Envelope envA, envB;
            safeEnv(inputGeom->getEnvelope(0), pm, envA);
            safeEnv(inputGeom->getEnvelope(1), pm, envB);
            envA.intersection(envB, rsltEnvelope);
            return true;
        }
        case OverlayNG::DIFFERENCE: {
            safeEnv(inputGeom->getEnvelope(0), pm, rsltEnvelope);
            return true;
        }
    }
    // return false for UNION and SYMDIFFERENCE to indicate no clipping
    return false;
}

/*public static*/
bool
OverlayUtil::clippingEnvelope(int opCode, const InputGeometry* inputGeom, const PrecisionModel* pm, Envelope& rsltEnvelope)
{
    bool resultEnv = resultEnvelope(opCode, inputGeom, pm, rsltEnvelope);
    if (!resultEnv)
      return false;

    Envelope clipEnv = RobustClipEnvelopeComputer::getEnvelope(
        inputGeom->getGeometry(0),
        inputGeom->getGeometry(1),
        &rsltEnvelope);

    return safeEnv(&clipEnv, pm, rsltEnvelope);
}


/*public static*/
bool
OverlayUtil::isEmptyResult(int opCode, const Geometry* a, const Geometry* b, const PrecisionModel* pm)
{
    switch (opCode) {
    case OverlayNG::INTERSECTION: {
        if (isEnvDisjoint(a, b, pm))
            return true;
        break;
        }
    case OverlayNG::DIFFERENCE: {
        if (isEmpty(a))
            return true;
        break;
        }
    case OverlayNG::UNION:
    case OverlayNG::SYMDIFFERENCE: {
        if (isEmpty(a) && isEmpty(b))
            return true;
        break;
        }
    }
    return false;
}

/*private*/
bool
OverlayUtil::isEmpty(const Geometry* geom)
{
    return geom == nullptr || geom->isEmpty();
}

/*public static*/
bool
OverlayUtil::isEnvDisjoint(const Geometry* a, const Geometry* b, const PrecisionModel* pm)
{
    if (isEmpty(a) || isEmpty(b)) {
        return true;
    }
    if (isFloating(pm)) {
        return a->getEnvelopeInternal()->disjoint(b->getEnvelopeInternal());
    }
    return isDisjoint(a->getEnvelopeInternal(), b->getEnvelopeInternal(), pm);
}

/*private static*/
bool
OverlayUtil::isDisjoint(const Envelope* envA, const Envelope* envB, const PrecisionModel* pm)
{
    if (pm->makePrecise(envB->getMinX()) > pm->makePrecise(envA->getMaxX()))
        return true;
    if (pm->makePrecise(envB->getMaxX()) < pm->makePrecise(envA->getMinX()))
        return true;
    if (pm->makePrecise(envB->getMinY()) > pm->makePrecise(envA->getMaxY()))
        return true;
    if (pm->makePrecise(envB->getMaxY()) < pm->makePrecise(envA->getMinY()))
        return true;
    return false;
}

/*public static*/
std::unique_ptr<Geometry>
OverlayUtil::createEmptyResult(int dim, size_t coordDim, const GeometryFactory* geomFact)
{
    std::unique_ptr<Geometry> result(nullptr);
    switch (dim) {
    case 0:
        result = geomFact->createPoint(coordDim);
        break;
    case 1:
        result = geomFact->createLineString(coordDim);
        break;
    case 2:
        result = geomFact->createPolygon(coordDim);
        break;
    case -1:
        result = geomFact->createGeometryCollection();
        break;
    default:
        util::Assert::shouldNeverReachHere("Unable to determine overlay result geometry dimension");
    }
    return result;
}

/*public static*/
int
OverlayUtil::resultDimension(int opCode, int dim0, int dim1)
{
    int resultDimension = -1;
    switch (opCode) {
    case OverlayNG::INTERSECTION:
        resultDimension = std::min(dim0, dim1);
        break;
    case OverlayNG::UNION:
        resultDimension = std::max(dim0, dim1);
        break;
    case OverlayNG::DIFFERENCE:
        resultDimension = dim0;
        break;
    case OverlayNG::SYMDIFFERENCE:
        /**
        * This result is chosen because
        * <pre>
        * SymDiff = Union( Diff(A, B), Diff(B, A) )
        * </pre>
        * and Union has the dimension of the highest-dimension argument.
        */
        resultDimension = std::max(dim0, dim1);
        break;
    }
    return resultDimension;
}

/* public static */
uint8_t
OverlayUtil::resultCoordinateDimension(uint8_t coordDim0, uint8_t coordDim1)
{
    uint8_t resultCoordDim = 4;
    //-- handle cases where only one geometry provided
    if (coordDim0 >= 2 && coordDim0 < resultCoordDim) {
        resultCoordDim = coordDim0;
    }
    if (coordDim1 >= 2 && coordDim1 < resultCoordDim) {
        resultCoordDim = coordDim1;
    }
    //-- return value must be 2, 3 or 4
    return resultCoordDim;
}

/* public static */
bool
OverlayUtil::isResultAreaConsistent(
    const Geometry* geom0, const Geometry* geom1,
    int opCode, const Geometry* result)
{
    if (geom0 == nullptr || geom1 == nullptr)
        return true;

    double areaResult = result->getArea();
    double areaA = geom0->getArea();
    double areaB = geom1->getArea();
    bool isConsistent = true;

    switch (opCode) {
    case OverlayNG::INTERSECTION:
        isConsistent = isLess(areaResult, areaA, AREA_HEURISTIC_TOLERANCE)
                    && isLess(areaResult, areaB, AREA_HEURISTIC_TOLERANCE);
        break;
    case OverlayNG::DIFFERENCE:
        isConsistent = isLess(areaResult, areaA, AREA_HEURISTIC_TOLERANCE)
                    && isGreater(areaResult, areaA - areaB, AREA_HEURISTIC_TOLERANCE);
        break;
    case OverlayNG::SYMDIFFERENCE:
        isConsistent = isLess(areaResult, areaA + areaB, AREA_HEURISTIC_TOLERANCE);
        break;
    case OverlayNG::UNION:
        isConsistent = isLess(areaA, areaResult, AREA_HEURISTIC_TOLERANCE)
                    && isLess(areaB, areaResult, AREA_HEURISTIC_TOLERANCE)
                    && isGreater(areaResult, areaA - areaB, AREA_HEURISTIC_TOLERANCE);
        break;
    }
    return isConsistent;
}

/*
 * Tests if an envelope covers a target envelope,
 * except for a fraction of the target size plus a distance.
 */
static bool
coversMost(const Envelope& env, const Envelope& target, double tolFraction, double distance)
{
    if (target.isNull()) return true;
    if (env.isNull()) return false;
    const double tol = tolFraction * std::max(target.getWidth(), target.getHeight()) + distance;
    return env.getMinX() <= target.getMinX() + tol
        && env.getMaxX() >= target.getMaxX() - tol
        && env.getMinY() <= target.getMinY() + tol
        && env.getMaxY() >= target.getMaxY() - tol;
}

/* public static */
bool
OverlayUtil::isResultEnvelopeConsistent(
    const Geometry* geom0, const Geometry* geom1,
    int opCode, const Geometry* result)
{
    if (geom0 == nullptr || geom1 == nullptr)
        return true;

    const Envelope& envA = *geom0->getEnvelopeInternal();
    const Envelope& envB = *geom1->getEnvelopeInternal();
    const Envelope& envResult = *result->getEnvelopeInternal();

    if (envA.isNull() || envB.isNull() || ! envA.isfinite() || ! envB.isfinite())
        return true;

    //-- allow for the distance a vertex can move due to snapping
    Envelope envAll(envA);
    envAll.expandToInclude(envB);
    const double magnitude = std::max({ std::abs(envAll.getMinX()), std::abs(envAll.getMaxX()),
                                        std::abs(envAll.getMinY()), std::abs(envAll.getMaxY()) });
    const double snapTol = ENVELOPE_SNAP_TOLERANCE * magnitude;
    const double tol = ENVELOPE_HEURISTIC_TOLERANCE;

    switch (opCode) {
    case OverlayNG::INTERSECTION:
        return coversMost(envA, envResult, tol, snapTol)
            && coversMost(envB, envResult, tol, snapTol);
    case OverlayNG::DIFFERENCE: {
        //-- the extremes of A are either in the result or in B
        Envelope env(envResult);
        env.expandToInclude(envB);
        return coversMost(envA, envResult, tol, snapTol)
            && coversMost(env, envA, tol, snapTol);
    }
    case OverlayNG::SYMDIFFERENCE: {
        //-- the extremes of the inputs are either in the result or in both inputs
        Envelope env;
        envA.intersection(envB, env);
        env.expandToInclude(envResult);
        return coversMost(env, envA, tol, snapTol)
            && coversMost(env, envB, tol, snapTol);
    }
    case OverlayNG::UNION:
        return coversMost(envResult, envA, tol, snapTol)
            && coversMost(envResult, envB, tol, snapTol);
    }
    return true;
}


/*public static*/
std::unique_ptr<Geometry>
OverlayUtil::createResultGeometry(
    std::vector<std::unique_ptr<Surface>>& resultPolyList,
    std::vector<std::unique_ptr<Curve>>& resultLineList,
    std::vector<std::unique_ptr<Point>>& resultPointList,
    const GeometryFactory* geometryFactory)
{
    std::vector<std::unique_ptr<Geometry>> geomList;

    // TODO: for mixed dimension, return collection of Multigeom for each dimension (breaking change)

    // element geometries of the result are always in the order A,L,P
    if (resultPolyList.size() > 0)
        moveGeometry(resultPolyList, geomList);
    if (resultLineList.size() > 0)
        moveGeometry(resultLineList, geomList);
    if (resultPointList.size() > 0)
        moveGeometry(resultPointList, geomList);

    // build the most specific geometry possible
    // TODO: perhaps do this internally to give more control?
    return geometryFactory->buildGeometry(std::move(geomList));
}

/*public static*/
std::unique_ptr<Geometry>
OverlayUtil::toLines(OverlayGraph* graph, bool isOutputEdges, const GeometryFactory* geomFact)
{
    std::vector<std::unique_ptr<Geometry>> lines;
    std::vector<OverlayEdge*>& edges = graph->getEdges();
    for (OverlayEdge* edge : edges) {
      bool includeEdge = isOutputEdges || edge->isInResultArea();
      if (! includeEdge) continue;

      const auto& pts = edge->getCoordinatesOriented();

      std::unique_ptr<Geometry> edgeGeom;
      if (edge->isCurved()) {
        edgeGeom = geomFact->createCircularString(pts);
      } else {
        edgeGeom = geomFact->createLineString(pts);
      }
      // line->setUserData(labelForResult(edge));
      lines.push_back(std::move(edgeGeom));
    }
    return geomFact->buildGeometry(std::move(lines));
}

/*public static*/
bool
OverlayUtil::round(const Point* pt, const PrecisionModel* pm, Coordinate& rsltCoord)
{
    if (pt->isEmpty()) return false;
    pt->getCoordinatesRO()->getAt(0, rsltCoord);
    if (! isFloating(pm)) {
        pm->makePrecise(rsltCoord);
    }
    return true;
}

CoordinateXY
OverlayUtil::getDirectionPoint(const CoordinateSequence& pts, bool forward, bool isCurved)
{
    if (isCurved) {
        assert(pts.size() >= 3);
        if (forward) {
            CircularArc arc(pts, 0);
            return arc.getDirectionPoint();
        } else {
            CircularArc arc(pts, pts.size() - 3);
            return arc.getReverseDirectionPoint();
        }
    }

    assert(pts.size() >= 2);
    if (forward) {
        return pts.getAt<CoordinateXY>(1);
    }

    return pts.getAt<CoordinateXY>(pts.size() - 2);
}



} // namespace geos.operation.overlayng
} // namespace geos.operation
} // namespace geos
