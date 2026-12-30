/************************************************************************
 *
 *
 * C-Wrapper for GEOS library
 *
 * Copyright (C) 2010 2011 Sandro Santilli <strk@kbt.io>
 * Copyright (C) 2005-2006 Refractions Research Inc.
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 * Author: Sandro Santilli <strk@kbt.io>
 *
 ***********************************************************************/

#include <geos/algorithm/CurveToLineParams.h>
#include <geos/algorithm/LineToCurveParams.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/io/WKTWriter.h>
#include <geos/util/Interrupt.h>

#ifdef _MSC_VER
#pragma warning(disable : 4099)
#endif

#include "geos_c.h"

/// Define this if you want operations triggering Exceptions to
/// be printed (will use the NOTIFY channel - only implemented for GEOSUnion so far)
///
#undef VERBOSE_EXCEPTIONS

#include <geos/export.h>

/*
#if defined(_MSC_VER)
#  define GEOS_DLL     __declspec(dllexport)
#else
#  define GEOS_DLL
#endif
*/

using geos::geom::CoordinateSequence;
using geos::io::WKTWriter;

//## GLOBALS ################################################

// NOTE: SRID will have to be changed after geometry creation
GEOSContextHandle_t handle = NULL;

extern "C" {

    void
    initGEOS(GEOSMessageHandler nf, GEOSMessageHandler ef)
    {
        if(! handle) {
            handle = initGEOS_r(nf, ef);
        }
        else {
            GEOSContext_setNoticeHandler_r(handle, nf);
            GEOSContext_setErrorHandler_r(handle, ef);
        }

        geos::util::Interrupt::cancel();
    }

    void
    finishGEOS(void)
    {
        if(handle != NULL) {
            finishGEOS_r(handle);
            handle = NULL;
        }
    }

    GEOSInterruptCallback*
    GEOS_interruptRegisterCallback(GEOSInterruptCallback* cb)
    {
        return geos::util::Interrupt::registerCallback(cb);
    }

    void
    GEOS_interruptRequest(void)
    {
        geos::util::Interrupt::request();
    }

    void
    GEOS_interruptCancel(void)
    {
        geos::util::Interrupt::cancel();
    }

    void
    GEOSFree(void* buffer)
    {
        GEOSFree_r(handle, buffer);
    }

    /****************************************************************
    ** relate()-related functions
    ** return 0 = false, 1 = true, 2 = error occurred
    **
    */
    char
    GEOSDisjoint(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSDisjoint_r(handle, g1, g2);
    }

    char
    GEOSTouches(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSTouches_r(handle, g1, g2);
    }

    char
    GEOSIntersects(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSIntersects_r(handle, g1, g2);
    }

    char
    GEOSCrosses(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSCrosses_r(handle, g1, g2);
    }

    char
    GEOSWithin(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSWithin_r(handle, g1, g2);
    }

// call g1->contains(g2)
// returns 0 = false
//         1 = true
//         2 = error was trapped
    char
    GEOSContains(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSContains_r(handle, g1, g2);
    }

    char
    GEOSOverlaps(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSOverlaps_r(handle, g1, g2);
    }

    char
    GEOSCovers(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSCovers_r(handle, g1, g2);
    }

    char
    GEOSCoveredBy(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSCoveredBy_r(handle, g1, g2);
    }

    GEOSCurveToLineParams*
    GEOSCurveToLineParams_create()
    {
        return reinterpret_cast<GEOSCurveToLineParams*>(new geos::algorithm::CurveToLineParams);
    }

    int
    GEOSCurveToLineParams_setMaxStepDegrees(GEOSCurveToLineParams* params, double tolerance)
    {
        return GEOSCurveToLineParams_setMaxStepDegrees_r(handle, params, tolerance);
    }

    int
    GEOSCurveToLineParams_setMaxDeviation(GEOSCurveToLineParams* params, double tolerance)
    {
        return GEOSCurveToLineParams_setMaxDeviation_r(handle, params, tolerance);
    }

    void
    GEOSCurveToLineParams_destroy(GEOSCurveToLineParams* params)
    {
        delete reinterpret_cast<geos::algorithm::CurveToLineParams*>(params);
    }

    GEOSGeometry*
    GEOSCurveToLine(const GEOSGeometry* g, const GEOSCurveToLineParams* params)
    {
        return GEOSCurveToLine_r(handle, g, params);
    }

    GEOSGeometry*
    GEOSLineToCurve(const GEOSGeometry* g, const GEOSLineToCurveParams* params)
    {
        return GEOSLineToCurve_r(handle, g, params);
    }

    GEOSLineToCurveParams*
    GEOSLineToCurveParams_create()
    {
        return reinterpret_cast<GEOSLineToCurveParams*>(new geos::algorithm::LineToCurveParams);
    }

    void
    GEOSLineToCurveParams_destroy(GEOSLineToCurveParams* params)
    {
        delete reinterpret_cast<geos::algorithm::LineToCurveParams*>(params);
    }

    int
    GEOSLineToCurveParams_setRadiusTolerance(GEOSLineToCurveParams* params, double tolerance)
    {
        return GEOSLineToCurveParams_setRadiusTolerance_r(handle, params, tolerance);
    }

    int
    GEOSLineToCurveParams_setMaxStepDegrees(GEOSLineToCurveParams* params, double tolerance)
    {
        return GEOSLineToCurveParams_setMaxStepDegrees_r(handle, params, tolerance);
    }

    int
    GEOSLineToCurveParams_setMaxAngleDifferenceDegrees(GEOSLineToCurveParams* params, double tolerance)
    {
        return GEOSLineToCurveParams_setMaxAngleDifferenceDegrees_r(handle, params, tolerance);
    }

//-------------------------------------------------------------------
// low-level relate functions
//------------------------------------------------------------------

    char
    GEOSRelatePattern(const GEOSGeometry* g1, const GEOSGeometry* g2, const char* imPattern)
    {
        return GEOSRelatePattern_r(handle, g1, g2, imPattern);
    }

    char
    GEOSRelatePatternMatch(const char* intMatrix, const char* imPattern)
    {
        return GEOSRelatePatternMatch_r(handle, intMatrix, imPattern);
    }

    char*
    GEOSRelate(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSRelate_r(handle, g1, g2);
    }

    char*
    GEOSRelateBoundaryNodeRule(const GEOSGeometry* g1, const GEOSGeometry* g2, int bnr)
    {
        return GEOSRelateBoundaryNodeRule_r(handle, g1, g2, bnr);
    }


//-----------------------------------------------------------------
// isValid
//-----------------------------------------------------------------


    char
    GEOSisValid(const GEOSGeometry* g)
    {
        return GEOSisValid_r(handle, g);
    }

    char*
    GEOSisValidReason(const GEOSGeometry* g)
    {
        return GEOSisValidReason_r(handle, g);
    }

    char
    GEOSisValidDetail(const GEOSGeometry* g, int flags,
                      char** reason, GEOSGeometry** location)
    {
        return GEOSisValidDetail_r(handle, g, flags, reason, location);
    }

//-----------------------------------------------------------------
// general purpose
//-----------------------------------------------------------------

    char
    GEOSEquals(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSEquals_r(handle, g1, g2);
    }

    char
    GEOSEqualsExact(const GEOSGeometry* g1, const GEOSGeometry* g2, double tolerance)
    {
        return GEOSEqualsExact_r(handle, g1, g2, tolerance);
    }

    char
    GEOSEqualsIdentical(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSEqualsIdentical_r(handle, g1, g2);
    }

    int
    GEOSDistance(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSDistance_r(handle, g1, g2, dist);
    }

    char
    GEOSDistanceWithin(const GEOSGeometry* g1, const GEOSGeometry* g2, double dist)
    {
        return GEOSDistanceWithin_r(handle, g1, g2, dist);
    }

    int
    GEOSDistanceIndexed(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSDistanceIndexed_r(handle, g1, g2, dist);
    }

    int
    GEOSHausdorffDistance(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSHausdorffDistance_r(handle, g1, g2, dist);
    }

    int
    GEOSHausdorffDistanceWithPoints(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist, double* p1x, double* p1y, double* p2x, double* p2y)
    {
        return GEOSHausdorffDistanceWithPoints_r(handle, g1, g2, dist, p1x, p1y, p2x, p2y);
    }

    int
    GEOSHausdorffDistanceDensify(const GEOSGeometry* g1, const GEOSGeometry* g2, double densifyFrac, double* dist)
    {
        return GEOSHausdorffDistanceDensify_r(handle, g1, g2, densifyFrac, dist);
    }

    int
    GEOSHausdorffDistanceDensifyWithPoints(const GEOSGeometry* g1, const GEOSGeometry* g2, double densifyFrac, double* dist, double* p1x, double* p1y, double* p2x, double* p2y)
    {
        return GEOSHausdorffDistanceDensifyWithPoints_r(handle, g1, g2, densifyFrac, dist, p1x, p1y, p2x, p2y);
    }

    int
    GEOSDirectedHausdorffDistance(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSDirectedHausdorffDistance_r(handle, g1, g2, dist);
    }

    int
    GEOSDirectedHausdorffDistanceWithPoints(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist, double* p1x, double* p1y, double* p2x, double* p2y)
    {
        return GEOSDirectedHausdorffDistanceWithPoints_r(handle, g1, g2, dist, p1x, p1y, p2x, p2y);
    }

    int
    GEOSDirectedHausdorffDistanceWithin(const GEOSGeometry* g1, const GEOSGeometry* g2, double maxDistance)
    {
        return GEOSDirectedHausdorffDistanceWithin_r(handle, g1, g2, maxDistance);
    }

    int
    GEOSSymmetricHausdorffDistance(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSSymmetricHausdorffDistance_r(handle, g1, g2, dist);
    }

    int
    GEOSFrechetDistance(const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return GEOSFrechetDistance_r(handle, g1, g2, dist);
    }

    int
    GEOSFrechetDistanceDensify(const GEOSGeometry* g1, const GEOSGeometry* g2, double densifyFrac, double* dist)
    {
        return GEOSFrechetDistanceDensify_r(handle, g1, g2, densifyFrac, dist);
    }

    int
    GEOSArea(const GEOSGeometry* g, double* area)
    {
        return GEOSArea_r(handle, g, area);
    }

    int
    GEOSLength(const GEOSGeometry* g, double* length)
    {
        return GEOSLength_r(handle, g, length);
    }

    GEOSCoordSequence*
    GEOSNearestPoints(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSNearestPoints_r(handle, g1, g2);
    }

    GEOSClusterInfo*
    GEOSClusterDBSCAN(const GEOSGeometry* g, double eps, unsigned minPoints)
    {
        return GEOSClusterDBSCAN_r(handle, g, eps, minPoints);
    }

    GEOSClusterInfo*
    GEOSClusterGeometryDistance(const GEOSGeometry* g, double d)
    {
        return GEOSClusterGeometryDistance_r(handle, g, d);
    }

    GEOSClusterInfo*
    GEOSClusterGeometryIntersects(const GEOSGeometry* g)
    {
        return GEOSClusterGeometryIntersects_r(handle, g);
    }

    GEOSClusterInfo*
    GEOSClusterEnvelopeDistance(const GEOSGeometry* g, double d)
    {
        return GEOSClusterEnvelopeDistance_r(handle, g, d);
    }

    GEOSClusterInfo*
    GEOSClusterEnvelopeIntersects(const GEOSGeometry* g)
    {
        return GEOSClusterEnvelopeIntersects_r(handle, g);
    }

    std::size_t GEOSClusterInfo_getNumClusters(const GEOSClusterInfo* clusters)
    {
        return GEOSClusterInfo_getNumClusters_r(handle, clusters);
    }

    std::size_t GEOSClusterInfo_getClusterSize(const GEOSClusterInfo* clusters, size_t i)
    {
        return GEOSClusterInfo_getClusterSize_r(handle, clusters, i);
    }

    const std::size_t* GEOSClusterInfo_getInputsForClusterN(const GEOSClusterInfo* clusters, size_t i)
    {
        return GEOSClusterInfo_getInputsForClusterN_r(handle, clusters, i);
    }

    std::size_t* GEOSClusterInfo_getClustersForInputs(const GEOSClusterInfo* clusters)
    {
        return GEOSClusterInfo_getClustersForInputs_r(handle, clusters);
    }

    void GEOSClusterInfo_destroy(GEOSClusterInfo* info)
    {
        GEOSClusterInfo_destroy_r(handle, info);
    }

    GEOSGeometry*
    GEOSGeomFromWKT(const char* wkt)
    {
        return GEOSGeomFromWKT_r(handle, wkt);
    }

    char*
    GEOSGeomToWKT(const GEOSGeometry* g)
    {
        return GEOSGeomToWKT_r(handle, g);
    }

// Remember to free the result!
    unsigned char*
    GEOSGeomToWKB_buf(const GEOSGeometry* g, std::size_t* size)
    {
        return GEOSGeomToWKB_buf_r(handle, g, size);
    }

    GEOSGeometry*
    GEOSGeomFromWKB_buf(const unsigned char* wkb, std::size_t size)
    {
        return GEOSGeomFromWKB_buf_r(handle, wkb, size);
    }

    /* Read/write wkb hex values.  Returned geometries are
       owned by the caller.*/
    unsigned char*
    GEOSGeomToHEX_buf(const GEOSGeometry* g, std::size_t* size)
    {
        return GEOSGeomToHEX_buf_r(handle, g, size);
    }

    GEOSGeometry*
    GEOSGeomFromHEX_buf(const unsigned char* hex, std::size_t size)
    {
        return GEOSGeomFromHEX_buf_r(handle, hex, size);
    }

    char
    GEOSisEmpty(const GEOSGeometry* g)
    {
        return GEOSisEmpty_r(handle, g);
    }

    char
    GEOSisSimple(const GEOSGeometry* g)
    {
        return GEOSisSimple_r(handle, g);
    }

    char
    GEOSisSimpleDetail(const GEOSGeometry* g, int returnAllPoints, GEOSGeometry** result)
    {
        return GEOSisSimpleDetail_r(handle, g, returnAllPoints, result);
    }

    GEOSisSimpleParams*
    GEOSisSimpleParams_create(void)
    {
        return GEOSisSimpleParams_create_r(handle);
    }

    void
    GEOSisSimpleParams_destroy(GEOSisSimpleParams* parms)
    {
        return GEOSisSimpleParams_destroy_r(handle, parms);
    }

    void
    GEOSisSimpleParams_setFindAllLocations(GEOSisSimpleParams* params, int val)
    {
        return GEOSisSimpleParams_setFindAllLocations_r(handle, params, val);
    }

    void
    GEOSisSimpleParams_setBoundaryNodeRule(GEOSisSimpleParams* params, int bnr)
    {
        return GEOSisSimpleParams_setBoundaryNodeRule_r(handle, params, bnr);
    }

    char
    GEOSisSimpleWithParams(const GEOSGeometry *g, const GEOSisSimpleParams* params, GEOSGeometry** result)
    {
        return GEOSisSimpleWithParams_r(handle, g, params, result);
    }

    char
    GEOSisRing(const GEOSGeometry* g)
    {
        return GEOSisRing_r(handle, g);
    }



//free the result of this
    char*
    GEOSGeomType(const GEOSGeometry* g)
    {
        return GEOSGeomType_r(handle, g);
    }

// Return postgis geometry type index
    int
    GEOSGeomTypeId(const GEOSGeometry* g)
    {
        return GEOSGeomTypeId_r(handle, g);
    }




//-------------------------------------------------------------------
// GEOS functions that return geometries
//-------------------------------------------------------------------

    GEOSGeometry*
    GEOSEnvelope(const GEOSGeometry* g)
    {
        return GEOSEnvelope_r(handle, g);
    }

    GEOSGeometry*
    GEOSIntersection(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSIntersection_r(handle, g1, g2);
    }

    GEOSGeometry*
    GEOSIntersectionPrec(const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return GEOSIntersectionPrec_r(handle, g1, g2, gridSize);
    }

    GEOSGeometry*
    GEOSBuffer(const GEOSGeometry* g, double width, int quadrantsegments)
    {
        return GEOSBuffer_r(handle, g, width, quadrantsegments);
    }

    GEOSGeometry*
    GEOSBufferWithStyle(const GEOSGeometry* g, double width, int quadsegs,
                        int endCapStyle, int joinStyle, double mitreLimit)
    {
        return GEOSBufferWithStyle_r(handle, g, width, quadsegs, endCapStyle,
                                     joinStyle, mitreLimit);
    }

    GEOSGeometry*
    GEOSDensify(const GEOSGeometry* g, double tolerance)
    {
        return GEOSDensify_r(handle, g, tolerance);
    }


    GEOSGeometry*
    GEOSSingleSidedBuffer(const GEOSGeometry* g, double width, int quadsegs,
                          int joinStyle, double mitreLimit, int leftSide)
    {
        return GEOSSingleSidedBuffer_r(handle, g, width, quadsegs,
                                       joinStyle, mitreLimit, leftSide);
    }

    GEOSGeometry*
    GEOSOffsetCurve(const GEOSGeometry* g, double width, int quadsegs,
                    int joinStyle, double mitreLimit)
    {
        return GEOSOffsetCurve_r(handle, g, width, quadsegs,
                                 joinStyle, mitreLimit);
    }

    GEOSGeometry*
    GEOSConvexHull(const GEOSGeometry* g)
    {
        return GEOSConvexHull_r(handle, g);
    }

    GEOSGeometry*
    GEOSConcaveHull(const GEOSGeometry* g,
                    double ratio,
                    unsigned int allowHoles)

    {
        return GEOSConcaveHull_r(handle, g, ratio, allowHoles);
    }

    GEOSGeometry*
    GEOSConcaveHullByLength(const GEOSGeometry* g,
                    double length,
                    unsigned int allowHoles)

    {
        return GEOSConcaveHullByLength_r(handle, g, length, allowHoles);
    }

    GEOSGeometry*
    GEOSPolygonHullSimplify(const GEOSGeometry* g,
                            unsigned int isOuter,
                            double vertexNumFraction)
    {
        return GEOSPolygonHullSimplify_r(handle, g, isOuter, vertexNumFraction);
    }

    GEOSGeometry*
    GEOSPolygonHullSimplifyMode(const GEOSGeometry* g,
                            unsigned int isOuter,
                            unsigned int parameterMode,
                            double parameter)
    {
        return GEOSPolygonHullSimplifyMode_r(handle, g, isOuter, parameterMode, parameter);
    }

    GEOSGeometry*
    GEOSConcaveHullOfPolygons(const GEOSGeometry* g,
        double lengthRatio,
        unsigned int isTight,
        unsigned int isHolesAllowed)
    {
        return GEOSConcaveHullOfPolygons_r(handle,
            g, lengthRatio, isTight, isHolesAllowed);
    }

    GEOSGeometry*
    GEOSMinimumRotatedRectangle(const GEOSGeometry* g)
    {
        return GEOSMinimumRotatedRectangle_r(handle, g);
    }

    GEOSGeometry*
    GEOSMaximumInscribedCircle(const GEOSGeometry* g, double tolerance)
    {
        return GEOSMaximumInscribedCircle_r(handle, g, tolerance);
    }

    GEOSGeometry*
    GEOSLargestEmptyCircle(const GEOSGeometry* g, const GEOSGeometry* boundary, double tolerance)
    {
        return GEOSLargestEmptyCircle_r(handle, g, boundary, tolerance);
    }

    GEOSGeometry*
    GEOSMinimumWidth(const GEOSGeometry* g)
    {
        return GEOSMinimumWidth_r(handle, g);
    }

    GEOSGeometry*
    GEOSMinimumClearanceLine(const GEOSGeometry* g)
    {
        return GEOSMinimumClearanceLine_r(handle, g);
    }

    int
    GEOSMinimumClearance(const GEOSGeometry* g, double* d)
    {
        return GEOSMinimumClearance_r(handle, g, d);
    }

    GEOSGeometry*
    GEOSDifference(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSDifference_r(handle, g1, g2);
    }

    GEOSGeometry*
    GEOSDifferencePrec(const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return GEOSDifferencePrec_r(handle, g1, g2, gridSize);
    }

    GEOSGeometry*
    GEOSBoundary(const GEOSGeometry* g)
    {
        return GEOSBoundary_r(handle, g);
    }

    GEOSGeometry*
    GEOSSymDifference(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSSymDifference_r(handle, g1, g2);
    }

    GEOSGeometry*
    GEOSSymDifferencePrec(const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return GEOSSymDifferencePrec_r(handle, g1, g2, gridSize);
    }

    GEOSGeometry*
    GEOSUnion(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSUnion_r(handle, g1, g2);
    }

    GEOSGeometry*
    GEOSUnionPrec(const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return GEOSUnionPrec_r(handle, g1, g2, gridSize);
    }

    GEOSGeometry*
    GEOSUnaryUnion(const GEOSGeometry* g)
    {
        return GEOSUnaryUnion_r(handle, g);
    }

    GEOSGeometry*
    GEOSUnaryUnionPrec(const GEOSGeometry* g, double gridSize)
    {
        return GEOSUnaryUnionPrec_r(handle, g, gridSize);
    }

    GEOSGeometry*
    GEOSCoverageUnion(const GEOSGeometry* g)
    {
        return GEOSCoverageUnion_r(handle, g);
    }

    GEOSGeometry*
    GEOSDisjointSubsetUnion(const GEOSGeometry* g)
    {
        return GEOSDisjointSubsetUnion_r(handle, g);
    }

    GEOSGeometry*
    GEOSNode(const GEOSGeometry* g)
    {
        return GEOSNode_r(handle, g);
    }

    GEOSGeometry*
    GEOSSplit(const GEOSGeometry* g, const GEOSGeometry* edge)
    {
        return GEOSSplit_r(handle, g, edge);
    }

    GEOSGeometry*
    GEOSUnionCascaded(const GEOSGeometry* g)
    {
        return GEOSUnionCascaded_r(handle, g);
    }

    GEOSGeometry*
    GEOSPointOnSurface(const GEOSGeometry* g)
    {
        return GEOSPointOnSurface_r(handle, g);
    }


    GEOSGeometry*
    GEOSClipByRect(const GEOSGeometry* g, double xmin, double ymin, double xmax, double ymax)
    {
        return GEOSClipByRect_r(handle, g, xmin, ymin, xmax, ymax);
    }

    GEOSGeometry*
    GEOSSubdivideByGrid(const GEOSGeometry* g, double xmin, double ymin, double xmax, double ymax,
                        unsigned nx, unsigned ny, int include_exterior)
    {
        return GEOSSubdivideByGrid_r(handle, g, xmin, ymin, xmax, ymax, nx, ny, include_exterior);
    }

    int
    GEOSGridIntersectionFractions(const GEOSGeometry* g, double xmin, double ymin, double xmax, double ymax,
                                  unsigned nx, unsigned ny, float* buf)
    {
        return GEOSGridIntersectionFractions_r(handle, g, xmin, ymin, xmax, ymax, nx, ny, buf);
    }

    GEOSGeometry*
    GEOSGeom_transformXY(const GEOSGeometry* g, GEOSTransformXYCallback callback, void* userdata) {
        return GEOSGeom_transformXY_r(handle, g, callback, userdata);
    }


    GEOSGeometry*
    GEOSGeom_transformXYZ(const GEOSGeometry* g, GEOSTransformXYZCallback callback, void* userdata) {
        return GEOSGeom_transformXYZ_r(handle, g, callback, userdata);
    }


//-------------------------------------------------------------------
// memory management functions
//------------------------------------------------------------------


    void
    GEOSGeom_destroy(GEOSGeometry* a)
    {
        return GEOSGeom_destroy_r(handle, a);
    }


    int
    GEOSGetNumCoordinates(const GEOSGeometry* g)
    {
        return GEOSGetNumCoordinates_r(handle, g);
    }

    /*
     * Return -1 on exception, 0 otherwise.
     * Converts Geometry to normal form (or canonical form).
     */
    int
    GEOSNormalize(GEOSGeometry* g)
    {
        return GEOSNormalize_r(handle, g);
    }

    int
    GEOSOrientPolygons(GEOSGeometry* g, int exteriorCW)
    {
        return GEOSOrientPolygons_r(handle, g, exteriorCW);
    }

    int
    GEOSGetNumInteriorRings(const GEOSGeometry* g)
    {
        return GEOSGetNumInteriorRings_r(handle, g);
    }


// returns -1 on error and 1 for non-multi geometries
    int
    GEOSGetNumGeometries(const GEOSGeometry* g)
    {
        return GEOSGetNumGeometries_r(handle, g);
    }


    /*
     * Call only on GEOMETRYCOLLECTION or MULTI*.
     * Return a pointer to the internal Geometry.
     */
    const GEOSGeometry*
    GEOSGetGeometryN(const GEOSGeometry* g, int n)
    {
        return GEOSGetGeometryN_r(handle, g, n);
    }

    int
    GEOSGetNumCurves(const GEOSGeometry* g)
    {
        return GEOSGetNumCurves_r(handle, g);
    }

    const GEOSGeometry*
    GEOSGetCurveN(const GEOSGeometry* g, int n)
    {
        return GEOSGetCurveN_r(handle, g, n);
    }

    /*
     * Call only on LINESTRING
     * Returns NULL on exception
     */
    GEOSGeometry*
    GEOSGeomGetPointN(const GEOSGeometry* g, int n)
    {
        return GEOSGeomGetPointN_r(handle, g, n);
    }

    /*
     * Call only on LINESTRING
     */
    GEOSGeometry*
    GEOSGeomGetStartPoint(const GEOSGeometry* g)
    {
        return GEOSGeomGetStartPoint_r(handle, g);
    }

    /*
     * Call only on LINESTRING
     */
    GEOSGeometry*
    GEOSGeomGetEndPoint(const GEOSGeometry* g)
    {
        return GEOSGeomGetEndPoint_r(handle, g);
    }

    /*
     * Call only on LINESTRING
     * return 2 on exception, 1 on true, 0 on false
     */
    char
    GEOSisClosed(const GEOSGeometry* g)
    {
        return GEOSisClosed_r(handle, g);
    }

    /*
     * Call only on LINESTRING
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetLength(const GEOSGeometry* g, double* length)
    {
        return GEOSGeomGetLength_r(handle, g, length);
    }

    /*
     * Call only on LINESTRING
     * returns -1 on exception
     */
    int
    GEOSGeomGetNumPoints(const GEOSGeometry* g)
    {
        return GEOSGeomGetNumPoints_r(handle, g);
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetX(const GEOSGeometry* g, double* x)
    {
        return GEOSGeomGetX_r(handle, g, x);
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetY(const GEOSGeometry* g, double* y)
    {
        return GEOSGeomGetY_r(handle, g, y);
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetZ(const GEOSGeometry* g1, double* z)
    {
        return GEOSGeomGetZ_r(handle, g1, z);
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetM(const GEOSGeometry* g1, double* m)
    {
        return GEOSGeomGetM_r(handle, g1, m);
    }

    /*
     * Call only on polygon
     * Return a copy of the internal Geometry.
     */
    const GEOSGeometry*
    GEOSGetExteriorRing(const GEOSGeometry* g)
    {
        return GEOSGetExteriorRing_r(handle, g);
    }

    /*
     * Call only on polygon
     * Return a pointer to internal storage, do not destroy it.
     */
    const GEOSGeometry*
    GEOSGetInteriorRingN(const GEOSGeometry* g, int n)
    {
        return GEOSGetInteriorRingN_r(handle, g, n);
    }

    GEOSGeometry*
    GEOSGetCentroid(const GEOSGeometry* g)
    {
        return GEOSGetCentroid_r(handle, g);
    }

    int
    GEOSHilbertCode(const GEOSGeometry *geom, const GEOSGeometry* extent,
                unsigned int level, unsigned int *code)
    {
        return GEOSHilbertCode_r(handle, geom, extent, level, code);
    }

    GEOSGeometry*
    GEOSMinimumBoundingCircle(const GEOSGeometry* g, double* radius, GEOSGeometry** center)
    {
        return GEOSMinimumBoundingCircle_r(handle, g, radius, center);
    }

    GEOSGeometry*
    GEOSGeom_createCollection(int type, GEOSGeometry** geoms, unsigned int ngeoms)
    {
        return GEOSGeom_createCollection_r(handle, type, geoms, ngeoms);
    }

    GEOSGeometry**
    GEOSGeom_releaseCollection(GEOSGeometry* collection, unsigned int * ngeoms)
    {
        return GEOSGeom_releaseCollection_r(handle, collection, ngeoms);
    }

    GEOSGeometry*
    GEOSPolygonize(const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        return GEOSPolygonize_r(handle, g, ngeoms);
    }

    GEOSGeometry*
    GEOSPolygonize_valid(const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        return GEOSPolygonize_valid_r(handle, g, ngeoms);
    }

    GEOSGeometry*
    GEOSPolygonizer_getCutEdges(const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        return GEOSPolygonizer_getCutEdges_r(handle, g, ngeoms);
    }

    GEOSGeometry*
    GEOSPolygonize_full(const GEOSGeometry* input,
                        GEOSGeometry** cuts, GEOSGeometry** dangles, GEOSGeometry** invalid)
    {
        return GEOSPolygonize_full_r(handle, input, cuts, dangles, invalid);
    }

    GEOSGeometry*
    GEOSBuildArea(const GEOSGeometry* g)
    {
        return GEOSBuildArea_r(handle, g);
    }

    GEOSGeometry*
    GEOSMakeValid(const GEOSGeometry* g)
    {
        return GEOSMakeValid_r(handle, g);
    }

    GEOSMakeValidParams*
    GEOSMakeValidParams_create(void)
    {
        return GEOSMakeValidParams_create_r(handle);
    }

    void
    GEOSMakeValidParams_destroy(GEOSMakeValidParams* parms)
    {
        return GEOSMakeValidParams_destroy_r(handle, parms);
    }

    int
    GEOSMakeValidParams_setMethod(
        GEOSMakeValidParams* p,
        GEOSMakeValidMethods method)
    {
        return GEOSMakeValidParams_setMethod_r(handle, p, method);
    }

    int
    GEOSMakeValidParams_setKeepCollapsed(
        GEOSMakeValidParams* p,
        int keepCollapsed)
    {
        return GEOSMakeValidParams_setKeepCollapsed_r(handle, p, keepCollapsed);
    }

    GEOSGeometry*
    GEOSMakeValidWithParams(
        const GEOSGeometry* g,
        const GEOSMakeValidParams* params)
    {
        return GEOSMakeValidWithParams_r(handle, g, params);
    }

    GEOSCoverageCleanParams*
    GEOSCoverageCleanParams_create(void)
    {
        return GEOSCoverageCleanParams_create_r(handle);
    }

    void
    GEOSCoverageCleanParams_destroy(
        GEOSCoverageCleanParams* params)
    {
        return GEOSCoverageCleanParams_destroy_r(handle, params);
    }

    int
    GEOSCoverageCleanParams_setSnappingDistance(
        GEOSCoverageCleanParams* params, double snappingDistance)
    {
        return GEOSCoverageCleanParams_setSnappingDistance_r(
            handle, params, snappingDistance);
    }

    int
    GEOSCoverageCleanParams_setGapMaximumWidth(
        GEOSCoverageCleanParams* params, double gapMaximumWidth)
    {
        return GEOSCoverageCleanParams_setGapMaximumWidth_r(
            handle, params, gapMaximumWidth);
    }

    int
    GEOSCoverageCleanParams_setOverlapMergeStrategy(
        GEOSCoverageCleanParams* params, int overlapMergeStrategy)
    {
        return GEOSCoverageCleanParams_setOverlapMergeStrategy_r(
            handle, params, overlapMergeStrategy);
    }

    GEOSGeometry *
    GEOSCoverageCleanWithParams(
        const GEOSGeometry* input,
        const GEOSCoverageCleanParams* params)
    {
        return GEOSCoverageCleanWithParams_r(
            handle, input, params);
    }

    GEOSGeometry *
    GEOSCoverageClean(
        const GEOSGeometry * input)
    {
        return GEOSCoverageClean_r(
            handle, input);
    }

    GEOSGeometry *
    GEOSCoverageEdges(
        const GEOSGeometry * input,
        int edgetype)
    {
        return GEOSCoverageEdges_r(
            handle, input, edgetype);
    }

    GEOSGeometry*
    GEOSRemoveRepeatedPoints(
        const GEOSGeometry* g,
        double tolerance)
    {
        return GEOSRemoveRepeatedPoints_r(handle, g, tolerance);
    }

    GEOSGeometry*
    GEOSLineMerge(const GEOSGeometry* g)
    {
        return GEOSLineMerge_r(handle, g);
    }

    std::size_t*
    GEOSMinimumSpanningTree(const GEOSGeometry* const* geoms, unsigned int ngeoms)
    {
        return GEOSMinimumSpanningTree_r(handle, geoms, ngeoms);
    }

    GEOSGeometry*
    GEOSLineMergeDirected(const GEOSGeometry* g)
    {
        return GEOSLineMergeDirected_r(handle, g);
    }

    GEOSGeometry*
    GEOSLineSubstring(const GEOSGeometry* g, double start_fraction, double end_fraction)
    {
        return GEOSLineSubstring_r(handle, g, start_fraction, end_fraction);
    }

    GEOSGeometry*
    GEOSReverse(const GEOSGeometry* g)
    {
        return GEOSReverse_r(handle, g);
    }

    int
    GEOSGetSRID(const GEOSGeometry* g)
    {
        return GEOSGetSRID_r(handle, g);
    }

    void
    GEOSSetSRID(GEOSGeometry* g, int srid)
    {
        return GEOSSetSRID_r(handle, g, srid);
    }

    void*
    GEOSGeom_getUserData(const GEOSGeometry* g)
    {
        return GEOSGeom_getUserData_r(handle, g);
    }

    void
    GEOSGeom_setUserData(GEOSGeometry* g, void* userData)
    {
        return GEOSGeom_setUserData_r(handle, g, userData);
    }

    char
    GEOSHasZ(const GEOSGeometry* g)
    {
        return GEOSHasZ_r(handle, g);
    }

    char
    GEOSHasM(const GEOSGeometry* g)
    {
        return GEOSHasM_r(handle, g);
    }

    int
    GEOS_getWKBOutputDims(void)
    {
        return GEOS_getWKBOutputDims_r(handle);
    }

    int
    GEOS_setWKBOutputDims(int newdims)
    {
        return GEOS_setWKBOutputDims_r(handle, newdims);
    }

    int
    GEOS_getWKBByteOrder(void)
    {
        return GEOS_getWKBByteOrder_r(handle);
    }

    int
    GEOS_setWKBByteOrder(int byteOrder)
    {
        return GEOS_setWKBByteOrder_r(handle, byteOrder);
    }

    GEOSCoordSequence*
    GEOSCoordSeq_create(unsigned int size, unsigned int dims)
    {
        return GEOSCoordSeq_create_r(handle, size, dims);
    }

    GEOSCoordSequence*
    GEOSCoordSeq_createWithDimensions(unsigned int size, int hasZ, int hasM)
    {
        return GEOSCoordSeq_createWithDimensions_r(handle, size, hasZ, hasM);
    }

    GEOSCoordSequence*
    GEOSCoordSeq_copyFromBuffer(const double* buf, unsigned int size, int hasZ, int hasM)
    {
        return GEOSCoordSeq_copyFromBuffer_r(handle, buf, size, hasZ, hasM);
    }

    int
    GEOSCoordSeq_copyToBuffer(const GEOSCoordSequence* s, double* buf, int hasZ, int hasM)
    {
        return GEOSCoordSeq_copyToBuffer_r(handle, s, buf, hasZ, hasM);
    }

    GEOSCoordSequence*
    GEOSCoordSeq_copyFromArrays(const double* x, const double* y, const double* z, const double* m, unsigned int size)
    {
        return GEOSCoordSeq_copyFromArrays_r(handle, x, y, z, m, size);
    }

    int
    GEOSCoordSeq_copyToArrays(const GEOSCoordSequence* s, double* x, double* y, double* z, double* m)
    {
        return GEOSCoordSeq_copyToArrays_r(handle, s, x, y, z, m);
    }

    char
    GEOSCoordSeq_hasZ(GEOSCoordSequence* s)
    {
        return GEOSCoordSeq_hasZ_r(handle, s);
    }

    char
    GEOSCoordSeq_hasM(GEOSCoordSequence* s)
    {
        return GEOSCoordSeq_hasM_r(handle, s);
    }

    int
    GEOSCoordSeq_setOrdinate(GEOSCoordSequence* s, unsigned int idx, unsigned int dim, double val)
    {
        return GEOSCoordSeq_setOrdinate_r(handle, s, idx, dim, val);
    }

    int
    GEOSCoordSeq_setX(GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate(s, idx, CoordinateSequence::X, val);
    }

    int
    GEOSCoordSeq_setY(GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate(s, idx, CoordinateSequence::Y, val);
    }

    int
    GEOSCoordSeq_setZ(GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate(s, idx, CoordinateSequence::Z, val);
    }

    int
    GEOSCoordSeq_setM(GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate(s, idx, CoordinateSequence::M, val);
    }

    int
    GEOSCoordSeq_setXY(GEOSCoordSequence* s, unsigned int idx, double x, double y)
    {
        return GEOSCoordSeq_setXY_r(handle, s, idx, x, y);
    }

    int
    GEOSCoordSeq_setXYZ(GEOSCoordSequence* s, unsigned int idx, double x, double y, double z)
    {
        return GEOSCoordSeq_setXYZ_r(handle, s, idx, x, y, z);
    }

    GEOSCoordSequence*
    GEOSCoordSeq_clone(const GEOSCoordSequence* s)
    {
        return GEOSCoordSeq_clone_r(handle, s);
    }

    int
    GEOSCoordSeq_getOrdinate(const GEOSCoordSequence* s, unsigned int idx, unsigned int dim, double* val)
    {
        return GEOSCoordSeq_getOrdinate_r(handle, s, idx, dim, val);
    }

    int
    GEOSCoordSeq_getX(const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate(s, idx, CoordinateSequence::X, val);
    }

    int
    GEOSCoordSeq_getY(const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate(s, idx, CoordinateSequence::Y, val);
    }

    int
    GEOSCoordSeq_getZ(const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate(s, idx, CoordinateSequence::Z, val);
    }

    int
    GEOSCoordSeq_getM(const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate(s, idx, CoordinateSequence::M, val);
    }

    int
    GEOSCoordSeq_getXY(const GEOSCoordSequence* s, unsigned int idx, double* x, double* y)
    {
        return GEOSCoordSeq_getXY_r(handle, s, idx, x, y);
    }

    int
    GEOSCoordSeq_getXYZ(const GEOSCoordSequence* s, unsigned int idx, double* x, double* y, double* z)
    {
        return GEOSCoordSeq_getXYZ_r(handle, s, idx, x, y, z);
    }

    int
    GEOSCoordSeq_getSize(const GEOSCoordSequence* s, unsigned int* size)
    {
        return GEOSCoordSeq_getSize_r(handle, s, size);
    }

    int
    GEOSCoordSeq_getDimensions(const GEOSCoordSequence* s, unsigned int* dims)
    {
        return GEOSCoordSeq_getDimensions_r(handle, s, dims);
    }

    int
    GEOSCoordSeq_isCCW(const GEOSCoordSequence* s, char* is_ccw)
    {
        return GEOSCoordSeq_isCCW_r(handle, s, is_ccw);
    }

    void
    GEOSCoordSeq_destroy(GEOSCoordSequence* s)
    {
        return GEOSCoordSeq_destroy_r(handle, s);
    }

    const GEOSCoordSequence*
    GEOSGeom_getCoordSeq(const GEOSGeometry* g)
    {
        return GEOSGeom_getCoordSeq_r(handle, g);
    }

    GEOSGeometry*
    GEOSGeom_createPoint(GEOSCoordSequence* cs)
    {
        return GEOSGeom_createPoint_r(handle, cs);
    }

    GEOSGeometry*
    GEOSGeom_createPointFromXY(double x, double y)
    {
        return GEOSGeom_createPointFromXY_r(handle, x, y);
    }

    GEOSGeometry*
    GEOSGeom_createLinearRing(GEOSCoordSequence* cs)
    {
        return GEOSGeom_createLinearRing_r(handle, cs);
    }

    GEOSGeometry*
    GEOSGeom_createLineString(GEOSCoordSequence* cs)
    {
        return GEOSGeom_createLineString_r(handle, cs);
    }

    GEOSGeometry*
    GEOSGeom_createPolygon(GEOSGeometry* shell, GEOSGeometry** holes, unsigned int nholes)
    {
        return GEOSGeom_createPolygon_r(handle, shell, holes, nholes);
    }

    GEOSGeometry*
    GEOSGeom_createCircularString(GEOSCoordSequence* cs)
    {
        return GEOSGeom_createCircularString_r(handle, cs);
    }

    GEOSGeometry*
    GEOSGeom_createCompoundCurve(GEOSGeometry** curves, unsigned int ngeoms)
    {
        return GEOSGeom_createCompoundCurve_r(handle, curves, ngeoms);
    }

    GEOSGeometry*
    GEOSGeom_createCurvePolygon(GEOSGeometry* shell, GEOSGeometry** holes, unsigned int nholes)
    {
        return GEOSGeom_createCurvePolygon_r(handle, shell, holes, nholes);
    }

    GEOSGeometry*
    GEOSGeom_clone(const GEOSGeometry* g)
    {
        return GEOSGeom_clone_r(handle, g);
    }

    GEOSGeometry*
    GEOSGeom_setPrecision(const GEOSGeometry* g, double gridSize, int flags)
    {
        return GEOSGeom_setPrecision_r(handle, g, gridSize, flags);
    }

    double
    GEOSGeom_getPrecision(const GEOSGeometry* g)
    {
        return GEOSGeom_getPrecision_r(handle, g);
    }

    int
    GEOSGeom_getDimensions(const GEOSGeometry* g)
    {
        return GEOSGeom_getDimensions_r(handle, g);
    }

    int
    GEOSGeom_getCoordinateDimension(const GEOSGeometry* g)
    {
        return GEOSGeom_getCoordinateDimension_r(handle, g);
    }

    int GEOS_DLL GEOSGeom_getXMin(const GEOSGeometry* g, double* value)
    {
        return GEOSGeom_getXMin_r(handle, g, value);
    }

    int GEOS_DLL GEOSGeom_getYMin(const GEOSGeometry* g, double* value)
    {
        return GEOSGeom_getYMin_r(handle, g, value);
    }

    int GEOS_DLL GEOSGeom_getXMax(const GEOSGeometry* g, double* value)
    {
        return GEOSGeom_getXMax_r(handle, g, value);
    }

    int GEOS_DLL GEOSGeom_getYMax(const GEOSGeometry* g, double* value)
    {
        return GEOSGeom_getYMax_r(handle, g, value);
    }

    int GEOS_DLL GEOSGeom_getExtent(const GEOSGeometry* g, double* xmin, double* ymin, double* xmax, double* ymax)
    {
        return GEOSGeom_getExtent_r(handle, g, xmin, ymin, xmax, ymax);
    }

    GEOSGeometry*
    GEOSSimplify(const GEOSGeometry* g, double tolerance)
    {
        return GEOSSimplify_r(handle, g, tolerance);
    }

    GEOSGeometry*
    GEOSTopologyPreserveSimplify(const GEOSGeometry* g, double tolerance)
    {
        return GEOSTopologyPreserveSimplify_r(handle, g, tolerance);
    }


    /* WKT Reader */
    GEOSWKTReader*
    GEOSWKTReader_create(void)
    {
        return GEOSWKTReader_create_r(handle);
    }

    void
    GEOSWKTReader_destroy(GEOSWKTReader* reader)
    {
        GEOSWKTReader_destroy_r(handle, reader);
    }

    void
    GEOSWKTReader_setFixStructure(GEOSWKTReader* reader, char doFix)
    {
        GEOSWKTReader_setFixStructure_r(handle, reader, doFix);
    }

    GEOSGeometry*
    GEOSWKTReader_read(GEOSWKTReader* reader, const char* wkt)
    {
        return GEOSWKTReader_read_r(handle, reader, wkt);
    }

    /* WKT Writer */
    GEOSWKTWriter*
    GEOSWKTWriter_create(void)
    {
        return GEOSWKTWriter_create_r(handle);
    }

    void
    GEOSWKTWriter_destroy(GEOSWKTWriter* Writer)
    {
        GEOSWKTWriter_destroy_r(handle, Writer);
    }

    char*
    GEOSWKTWriter_write(GEOSWKTWriter* writer, const GEOSGeometry* geom)
    {
        return GEOSWKTWriter_write_r(handle, writer, geom);
    }

    void
    GEOSWKTWriter_setTrim(GEOSWKTWriter* writer, char trim)
    {
        GEOSWKTWriter_setTrim_r(handle, writer, trim);
    }

    void
    GEOSWKTWriter_setRoundingPrecision(GEOSWKTWriter* writer, int precision)
    {
        return GEOSWKTWriter_setRoundingPrecision_r(handle, writer, precision);
    }

    void
    GEOSWKTWriter_setOutputDimension(GEOSWKTWriter* writer, int dim)
    {
        GEOSWKTWriter_setOutputDimension_r(handle, writer, dim);
    }

    int
    GEOSWKTWriter_getOutputDimension(GEOSWKTWriter* writer)
    {
        return GEOSWKTWriter_getOutputDimension_r(handle, writer);
    }

    void
    GEOSWKTWriter_setOld3D(GEOSWKTWriter* writer, int useOld3D)
    {
        GEOSWKTWriter_setOld3D_r(handle, writer, useOld3D);
    }

    /* WKB Reader */
    GEOSWKBReader*
    GEOSWKBReader_create(void)
    {
        return GEOSWKBReader_create_r(handle);
    }

    void
    GEOSWKBReader_destroy(GEOSWKBReader* reader)
    {
        GEOSWKBReader_destroy_r(handle, reader);
    }

    void
    GEOSWKBReader_setFixStructure(GEOSWKBReader* reader, char doFix)
    {
        GEOSWKBReader_setFixStructure_r(handle, reader, doFix);
    }

    GEOSGeometry*
    GEOSWKBReader_read(GEOSWKBReader* reader, const unsigned char* wkb, std::size_t size)
    {
        return GEOSWKBReader_read_r(handle, reader, wkb, size);
    }

    GEOSGeometry*
    GEOSWKBReader_readHEX(GEOSWKBReader* reader, const unsigned char* hex, std::size_t size)
    {
        return GEOSWKBReader_readHEX_r(handle, reader, hex, size);
    }

    /* WKB Writer */
    GEOSWKBWriter*
    GEOSWKBWriter_create(void)
    {
        return GEOSWKBWriter_create_r(handle);
    }

    void
    GEOSWKBWriter_destroy(GEOSWKBWriter* Writer)
    {
        GEOSWKBWriter_destroy_r(handle, Writer);
    }


    /* The caller owns the result */
    unsigned char*
    GEOSWKBWriter_write(GEOSWKBWriter* writer, const GEOSGeometry* geom, std::size_t* size)
    {
        return GEOSWKBWriter_write_r(handle, writer, geom, size);
    }

    /* The caller owns the result */
    unsigned char*
    GEOSWKBWriter_writeHEX(GEOSWKBWriter* writer, const GEOSGeometry* geom, std::size_t* size)
    {
        return GEOSWKBWriter_writeHEX_r(handle, writer, geom, size);
    }

    int
    GEOSWKBWriter_getOutputDimension(const GEOSWKBWriter* writer)
    {
        return GEOSWKBWriter_getOutputDimension_r(handle, writer);
    }

    void
    GEOSWKBWriter_setOutputDimension(GEOSWKBWriter* writer, int newDimension)
    {
        GEOSWKBWriter_setOutputDimension_r(handle, writer, newDimension);
    }

    int
    GEOSWKBWriter_getByteOrder(const GEOSWKBWriter* writer)
    {
        return GEOSWKBWriter_getByteOrder_r(handle, writer);
    }

    void
    GEOSWKBWriter_setByteOrder(GEOSWKBWriter* writer, int newByteOrder)
    {
        GEOSWKBWriter_setByteOrder_r(handle, writer, newByteOrder);
    }

    int
    GEOSWKBWriter_getFlavor(const GEOSWKBWriter* writer)
    {
        return GEOSWKBWriter_getFlavor_r(handle, writer);
    }

    void
    GEOSWKBWriter_setFlavor(GEOSWKBWriter* writer, int newFlavor)
    {
        GEOSWKBWriter_setFlavor_r(handle, writer, newFlavor);
    }

    char
    GEOSWKBWriter_getIncludeSRID(const GEOSWKBWriter* writer)
    {
        return GEOSWKBWriter_getIncludeSRID_r(handle, writer);
    }

    void
    GEOSWKBWriter_setIncludeSRID(GEOSWKBWriter* writer, const char newIncludeSRID)
    {
        GEOSWKBWriter_setIncludeSRID_r(handle, writer, newIncludeSRID);
    }

    int
    GEOS_printDouble(double d, unsigned int precision, char *result) {
        return WKTWriter::writeTrimmedNumber(d, precision, result);
    }

    /* GeoJSON Reader */
    GEOSGeoJSONReader*
    GEOSGeoJSONReader_create(void)
    {
        return GEOSGeoJSONReader_create_r(handle);
    }

    void
    GEOSGeoJSONReader_destroy(GEOSGeoJSONReader* reader)
    {
        GEOSGeoJSONReader_destroy_r(handle, reader);
    }

    GEOSGeometry*
    GEOSGeoJSONReader_readGeometry(GEOSGeoJSONReader* reader, const char* geojson)
    {
        return GEOSGeoJSONReader_readGeometry_r(handle, reader, geojson);
    }

    /* GeoJSON Writer */
    GEOSGeoJSONWriter*
    GEOSGeoJSONWriter_create(void)
    {
        return GEOSGeoJSONWriter_create_r(handle);
    }

    void
    GEOSGeoJSONWriter_destroy(GEOSGeoJSONWriter* writer)
    {
        GEOSGeoJSONWriter_destroy_r(handle, writer);
    }

    char*
    GEOSGeoJSONWriter_writeGeometry(GEOSGeoJSONWriter* writer, const GEOSGeometry* g, int indent)
    {
        return GEOSGeoJSONWriter_writeGeometry_r(handle, writer, g, indent);
    }

    void
    GEOSGeoJSONWriter_setOutputDimension(GEOSGeoJSONWriter* writer, int dim)
    {
        GEOSGeoJSONWriter_setOutputDimension_r(handle, writer, dim);
    }

    int
    GEOSGeoJSONWriter_getOutputDimension(GEOSGeoJSONWriter* writer)
    {
        return GEOSGeoJSONWriter_getOutputDimension_r(handle, writer);
    }


//-----------------------------------------------------------------
// Prepared Geometry
//-----------------------------------------------------------------

    const GEOSPreparedGeometry*
    GEOSPrepare(const GEOSGeometry* g)
    {
        return GEOSPrepare_r(handle, g);
    }

    void
    GEOSPreparedGeom_destroy(const GEOSPreparedGeometry* a)
    {
        GEOSPreparedGeom_destroy_r(handle, a);
    }

    char
    GEOSPreparedContains(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedContains_r(handle, pg1, g2);
    }

    char
    GEOSPreparedContainsXY(const GEOSPreparedGeometry* pg1, double x, double y)
    {
        return GEOSPreparedContainsXY_r(handle, pg1, x, y);
    }

    char
    GEOSPreparedContainsProperly(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedContainsProperly_r(handle, pg1, g2);
    }

    char
    GEOSPreparedCoveredBy(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedCoveredBy_r(handle, pg1, g2);
    }

    char
    GEOSPreparedCovers(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedCovers_r(handle, pg1, g2);
    }

    char
    GEOSPreparedCrosses(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedCrosses_r(handle, pg1, g2);
    }

    char
    GEOSPreparedDisjoint(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedDisjoint_r(handle, pg1, g2);
    }

    char
    GEOSPreparedIntersects(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedIntersects_r(handle, pg1, g2);
    }

    char
    GEOSPreparedIntersectsXY(const GEOSPreparedGeometry* pg1, double x, double y)
    {
        return GEOSPreparedIntersectsXY_r(handle, pg1, x, y);
    }

    char
    GEOSPreparedOverlaps(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedOverlaps_r(handle, pg1, g2);
    }

    char
    GEOSPreparedTouches(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedTouches_r(handle, pg1, g2);
    }

    char
    GEOSPreparedWithin(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedWithin_r(handle, pg1, g2);
    }

    char *
    GEOSPreparedRelate(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2)
    {
        return GEOSPreparedRelate_r(handle, pg1, g2);
    }

    char
    GEOSPreparedRelatePattern(const GEOSPreparedGeometry* pg1, const GEOSGeometry* g2, const char* imPattern)
    {
        return GEOSPreparedRelatePattern_r(handle, pg1, g2, imPattern);
    }

    GEOSCoordSequence*
    GEOSPreparedNearestPoints(const GEOSPreparedGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSPreparedNearestPoints_r(handle, g1, g2);
    }

    int
    GEOSPreparedDistance(const GEOSPreparedGeometry* g1, const GEOSGeometry* g2, double *dist)
    {
        return GEOSPreparedDistance_r(handle, g1, g2, dist);
    }

    char
    GEOSPreparedDistanceWithin(const GEOSPreparedGeometry* g1, const GEOSGeometry* g2, double dist)
    {
        return GEOSPreparedDistanceWithin_r(handle, g1, g2, dist);
    }

    GEOSSTRtree*
    GEOSSTRtree_create(std::size_t nodeCapacity)
    {
        return GEOSSTRtree_create_r(handle, nodeCapacity);
    }

    int
    GEOSSTRtree_build(GEOSSTRtree* tree)
    {
        return GEOSSTRtree_build_r(handle, tree);
    }

    void
    GEOSSTRtree_insert(GEOSSTRtree* tree,
                       const GEOSGeometry* g,
                       void* item)
    {
        GEOSSTRtree_insert_r(handle, tree, g, item);
    }

    void
    GEOSSTRtree_query(GEOSSTRtree* tree,
                      const GEOSGeometry* g,
                      GEOSQueryCallback cb,
                      void* userdata)
    {
        GEOSSTRtree_query_r(handle, tree, g, cb, userdata);
    }

    const GEOSGeometry*
    GEOSSTRtree_nearest(GEOSSTRtree* tree,
                        const GEOSGeometry* g)
    {
        return GEOSSTRtree_nearest_r(handle, tree, g);
    }

    const void* GEOSSTRtree_nearest_generic(GEOSSTRtree* tree,
                                            const void* item,
                                            const GEOSGeometry* itemEnvelope,
                                            GEOSDistanceCallback distancefn,
                                            void* userdata)
    {
        return GEOSSTRtree_nearest_generic_r(handle, tree, item, itemEnvelope, distancefn, userdata);
    }

    void
    GEOSSTRtree_iterate(GEOSSTRtree* tree,
                        GEOSQueryCallback callback,
                        void* userdata)
    {
        GEOSSTRtree_iterate_r(handle, tree, callback, userdata);
    }

    char
    GEOSSTRtree_remove(GEOSSTRtree* tree,
                       const GEOSGeometry* g,
                       void* item)
    {
        return GEOSSTRtree_remove_r(handle, tree, g, item);
    }

    void
    GEOSSTRtree_destroy(GEOSSTRtree* tree)
    {
        GEOSSTRtree_destroy_r(handle, tree);
    }

    double
    GEOSProject(const GEOSGeometry* g,
                const GEOSGeometry* p)
    {
        return GEOSProject_r(handle, g, p);
    }

    GEOSGeometry*
    GEOSInterpolate(const GEOSGeometry* g,
                    double d)
    {
        return GEOSInterpolate_r(handle, g, d);
    }

    double
    GEOSProjectNormalized(const GEOSGeometry* g,
                          const GEOSGeometry* p)
    {
        return GEOSProjectNormalized_r(handle, g, p);
    }

    GEOSGeometry*
    GEOSInterpolateNormalized(const GEOSGeometry* g,
                              double d)
    {
        return GEOSInterpolateNormalized_r(handle, g, d);
    }

    GEOSGeometry*
    GEOSGeom_extractUniquePoints(const GEOSGeometry* g)
    {
        return GEOSGeom_extractUniquePoints_r(handle, g);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCollection(int type)
    {
        return GEOSGeom_createEmptyCollection_r(handle, type);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyPoint(void)
    {
        return GEOSGeom_createEmptyPoint_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyLineString(void)
    {
        return GEOSGeom_createEmptyLineString_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyPolygon(void)
    {
        return GEOSGeom_createEmptyPolygon_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCircularString(void)
    {
        return GEOSGeom_createEmptyCircularString_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCompoundCurve(void)
    {
        return GEOSGeom_createEmptyCompoundCurve_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCurvePolygon(void)
    {
        return GEOSGeom_createEmptyCurvePolygon_r(handle);
    }

    GEOSGeometry*
    GEOSGeom_createRectangle(double xmin, double ymin, double xmax,
                            double ymax)
    {
        return GEOSGeom_createRectangle_r(handle, xmin, ymin, xmax, ymax);
    }

    int
    GEOSOrientationIndex(double Ax, double Ay, double Bx, double By,
                         double Px, double Py)
    {
        return GEOSOrientationIndex_r(handle, Ax, Ay, Bx, By, Px, Py);
    }

    GEOSGeometry*
    GEOSSharedPaths(const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return GEOSSharedPaths_r(handle, g1, g2);
    }

    GEOSGeometry*
    GEOSSnap(const GEOSGeometry* g1, const GEOSGeometry* g2, double tolerance)
    {
        return GEOSSnap_r(handle, g1, g2, tolerance);
    }

    GEOSBufferParams*
    GEOSBufferParams_create(void)
    {
        return GEOSBufferParams_create_r(handle);
    }

    void
    GEOSBufferParams_destroy(GEOSBufferParams* p)
    {
        return GEOSBufferParams_destroy_r(handle, p);
    }

    int
    GEOSBufferParams_setEndCapStyle(GEOSBufferParams* p, int style)
    {
        return GEOSBufferParams_setEndCapStyle_r(handle, p, style);
    }

    int
    GEOSBufferParams_setJoinStyle(GEOSBufferParams* p, int joinStyle)
    {
        return GEOSBufferParams_setJoinStyle_r(handle, p, joinStyle);
    }

    int
    GEOSBufferParams_setMitreLimit(GEOSBufferParams* p, double l)
    {
        return GEOSBufferParams_setMitreLimit_r(handle, p, l);
    }

    int
    GEOSBufferParams_setQuadrantSegments(GEOSBufferParams* p, int joinStyle)
    {
        return GEOSBufferParams_setQuadrantSegments_r(handle, p, joinStyle);
    }

    int
    GEOSBufferParams_setSingleSided(GEOSBufferParams* p, int singleSided)
    {
        return GEOSBufferParams_setSingleSided_r(handle, p, singleSided);
    }

    GEOSGeometry*
    GEOSBufferWithParams(const GEOSGeometry* g, const GEOSBufferParams* p, double w)
    {
        return GEOSBufferWithParams_r(handle, g, p, w);
    }

    GEOSGeometry*
    GEOSDelaunayTriangulation(const GEOSGeometry* g, double tolerance, int onlyEdges)
    {
        return GEOSDelaunayTriangulation_r(handle, g, tolerance, onlyEdges);
    }

    GEOSGeometry*
    GEOSConstrainedDelaunayTriangulation(const GEOSGeometry* g)
    {
        return GEOSConstrainedDelaunayTriangulation_r(handle, g);
    }

    GEOSGeometry*
    GEOSVoronoiDiagram(const GEOSGeometry* g, const GEOSGeometry* env, double tolerance, int flags)
    {
        return GEOSVoronoiDiagram_r(handle, g, env, tolerance, flags);
    }

    int
    GEOSSegmentIntersection(double ax0, double ay0, double ax1, double ay1,
                            double bx0, double by0, double bx1, double by1,
                            double* cx, double* cy)
    {
        return GEOSSegmentIntersection_r(handle,
                                         ax0, ay0, ax1, ay1,
                                         bx0, by0, bx1, by1,
                                         cx, cy);
    }

    int
    GEOSCoverageIsValid(
        const GEOSGeometry* input,
        double gapWidth,
        GEOSGeometry** invalidEdges)
    {
        return GEOSCoverageIsValid_r(handle, input, gapWidth, invalidEdges);
    }

    GEOSGeometry*
    GEOSCoverageSimplifyVW(const GEOSGeometry* input, double tolerance, int preserveBoundary)
    {
        return GEOSCoverageSimplifyVW_r(handle, input, tolerance, preserveBoundary);
    }

} /* extern "C" */
