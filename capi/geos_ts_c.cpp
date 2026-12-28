/************************************************************************
 *
 *
 * C-Wrapper for GEOS library
 *
 * Copyright (C) 2005-2006 Refractions Research Inc.
 * Copyright (C) 2010-2012 Sandro Santilli <strk@kbt.io>
 * Copyright (C) 2016-2021 Daniel Baston <dbaston@gmail.com>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 * Author: Sandro Santilli <strk@kbt.io>
 * Thread Safety modifications: Chuck Thibert <charles.thibert@ingres.com>
 *
 ***********************************************************************/

#include <geos/algorithm/BoundaryNodeRule.h>
#include <geos/algorithm/CurveToLineParams.h>
#include <geos/algorithm/LineToCurveParams.h>
#include <geos/algorithm/MinimumBoundingCircle.h>
#include <geos/algorithm/MinimumDiameter.h>
#include <geos/algorithm/MinimumAreaRectangle.h>
#include <geos/algorithm/Orientation.h>
#include <geos/algorithm/construct/MaximumInscribedCircle.h>
#include <geos/algorithm/construct/LargestEmptyCircle.h>
#include <geos/algorithm/distance/DiscreteHausdorffDistance.h>
#include <geos/algorithm/distance/DirectedHausdorffDistance.h>
#include <geos/algorithm/distance/DiscreteFrechetDistance.h>
#include <geos/algorithm/hull/ConcaveHull.h>
#include <geos/algorithm/hull/ConcaveHullOfPolygons.h>
#include <geos/coverage/CoverageEdges.h>
#include <geos/coverage/CoverageCleaner.h>
#include <geos/coverage/CoverageSimplifier.h>
#include <geos/coverage/CoverageUnion.h>
#include <geos/coverage/CoverageValidator.h>
#include <geos/geom/CircularString.h>
#include <geos/geom/CompoundCurve.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/Curve.h>
#include <geos/geom/CurvePolygon.h>
#include <geos/geom/Envelope.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryCollection.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/IntersectionMatrix.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/LineSegment.h>
#include <geos/geom/LineString.h>
#include <geos/geom/MultiCurve.h>
#include <geos/geom/MultiLineString.h>
#include <geos/geom/MultiPoint.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/MultiSurface.h>
#include <geos/geom/Point.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/PrecisionModel.h>
#include <geos/geom/SimpleCurve.h>
#include <geos/geom/prep/PreparedGeometry.h>
#include <geos/geom/prep/PreparedGeometryFactory.h>
#include <geos/geom/util/Densifier.h>
#include <geos/geom/util/GeometryFixer.h>
#include <geos/index/ItemVisitor.h>
#include <geos/index/strtree/TemplateSTRtree.h>
#include <geos/io/WKBReader.h>
#include <geos/io/WKBWriter.h>
#include <geos/io/WKTReader.h>
#include <geos/io/WKTWriter.h>
#include <geos/io/GeoJSONReader.h>
#include <geos/io/GeoJSONWriter.h>
#include <geos/linearref/LengthIndexedLine.h>
#include <geos/noding/GeometryNoder.h>
#include <geos/noding/Noder.h>
#include <geos/operation/buffer/BufferBuilder.h>
#include <geos/operation/buffer/BufferOp.h>
#include <geos/operation/buffer/BufferParameters.h>
#include <geos/operation/buffer/OffsetCurve.h>
#include <geos/operation/cluster/DBSCANClusterFinder.h>
#include <geos/operation/cluster/EnvelopeDistanceClusterFinder.h>
#include <geos/operation/cluster/EnvelopeIntersectsClusterFinder.h>
#include <geos/operation/cluster/GeometryDistanceClusterFinder.h>
#include <geos/operation/cluster/GeometryIntersectsClusterFinder.h>
#include <geos/operation/distance/DistanceOp.h>
#include <geos/operation/distance/IndexedFacetDistance.h>
#include <geos/operation/union/UnaryUnionOp.h>
#include <geos/operation/grid/Grid.h>
#include <geos/operation/grid/GridIntersection.h>
#include <geos/operation/linemerge/LineMerger.h>
#include <geos/operation/spanning/SpanningTree.h>
#include <geos/operation/split/GeometrySplitter.h>
#include <geos/operation/intersection/Rectangle.h>
#include <geos/operation/intersection/RectangleIntersection.h>
#include <geos/operation/overlay/snap/GeometrySnapper.h>
#include <geos/operation/overlayng/PrecisionReducer.h>
#include <geos/operation/overlayng/OverlayNG.h>
#include <geos/operation/overlayng/OverlayNGRobust.h>
#include <geos/operation/overlayng/UnaryUnionNG.h>
#include <geos/operation/polygonize/Polygonizer.h>
#include <geos/operation/polygonize/BuildArea.h>
#include <geos/operation/relate/RelateOp.h>
#include <geos/operation/sharedpaths/SharedPathsOp.h>
#include <geos/operation/union/CascadedPolygonUnion.h>
#include <geos/operation/union/DisjointSubsetUnion.h>
#include <geos/operation/valid/IsSimpleOp.h>
#include <geos/operation/valid/IsValidOp.h>
#include <geos/operation/valid/MakeValid.h>
#include <geos/operation/valid/RepeatedPointRemover.h>

#include <geos/operation/relateng/RelateNG.h>

#include <geos/precision/GeometryPrecisionReducer.h>
#include <geos/shape/fractal/HilbertEncoder.h>
#include <geos/simplify/DouglasPeuckerSimplifier.h>
#include <geos/simplify/PolygonHullSimplifier.h>
#include <geos/simplify/TopologyPreservingSimplifier.h>
#include <geos/triangulate/DelaunayTriangulationBuilder.h>
#include <geos/triangulate/VoronoiDiagramBuilder.h>
#include <geos/triangulate/polygon/ConstrainedDelaunayTriangulator.h>
#include <geos/util.h>
#include <geos/util/IllegalArgumentException.h>
#include <geos/util/Interrupt.h>
#include <geos/util/UniqueCoordinateArrayFilter.h>
#include <geos/util/Machine.h>
#include <geos/util/Progress.h>
#include <geos/version.h>

// This should go away
#include <cmath> // finite
#include <cstdarg>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <memory>
#include <type_traits>

#ifdef _MSC_VER
#pragma warning(disable : 4099)
#endif

#include "geos_c.h"

// Implementation struct for the GEOSCoverageCleanParams object
struct GEOSCoverageCleanParams_t {
    double snappingDistance;
    int    overlapMergeStrategy;
    double gapMaximumWidth;
};

// Implementation struct for the GEOSMakeValidParams object
struct GEOSMakeValidParams_t {
    int method;
    int keepCollapsed;
};

// Implementation struct for the GEOSisSimpleParams object
struct GEOSisSimpleParams_t {
    bool findAllLocations;
    int boundaryNodeRule;
};

// Intentional, to allow non-standard C elements like C99 functions to be
// imported through C++ headers of C library, like <cmath>.
using namespace std;

/// Define this if you want operations triggering Exceptions to
/// be printed.
/// (will use the NOTIFY channel - only implemented for GEOSUnion so far)
///
#undef VERBOSE_EXCEPTIONS

#include <geos/export.h>
#include <geos/precision/MinimumClearance.h>


// import the most frequently used definitions globally
using geos::geom::Coordinate;
using geos::geom::CoordinateXY;
using geos::geom::CoordinateXYM;
using geos::geom::CoordinateXYZM;
using geos::geom::CoordinateSequence;
using geos::geom::Curve;
using geos::geom::Envelope;
using geos::geom::Geometry;
using geos::geom::GeometryCollection;
using geos::geom::GeometryFactory;
using geos::geom::LineString;
using geos::geom::LinearRing;
using geos::geom::MultiCurve;
using geos::geom::MultiLineString;
using geos::geom::MultiPolygon;
using geos::geom::Point;
using geos::geom::Polygon;
using geos::geom::PrecisionModel;
using geos::geom::SimpleCurve;
using geos::geom::Surface;

using geos::geom::prep::PreparedGeometry;

using geos::io::WKTReader;
using geos::io::WKTWriter;
using geos::io::WKBReader;
using geos::io::WKBWriter;
using geos::io::GeoJSONReader;
using geos::io::GeoJSONWriter;

using geos::algorithm::distance::DiscreteFrechetDistance;
using geos::algorithm::distance::DiscreteHausdorffDistance;
using geos::algorithm::distance::DirectedHausdorffDistance;
using geos::algorithm::hull::ConcaveHull;
using geos::algorithm::hull::ConcaveHullOfPolygons;

using geos::operation::buffer::BufferBuilder;
using geos::operation::buffer::BufferParameters;
using geos::operation::buffer::OffsetCurve;
using geos::operation::cluster::Clusters;
using geos::operation::distance::IndexedFacetDistance;
using geos::operation::geounion::CascadedPolygonUnion;
using geos::operation::overlayng::OverlayNG;
using geos::operation::overlayng::UnaryUnionNG;
using geos::operation::overlayng::OverlayNGRobust;
using geos::operation::relateng::RelateNG;
using geos::operation::valid::TopologyValidationError;

using geos::precision::GeometryPrecisionReducer;

using geos::simplify::PolygonHullSimplifier;

using geos::util::IllegalArgumentException;

typedef struct GEOSContextHandle_HS {
    const GeometryFactory* geomFactory;
    char msgBuffer[1024];
    GEOSMessageHandler noticeMessageOld;
    GEOSMessageHandler_r noticeMessageNew;
    void* noticeData;
    GEOSMessageHandler errorMessageOld;
    GEOSMessageHandler_r errorMessageNew;
    GEOSContextInterruptCallback* interrupt_cb;
    void* interrupt_cb_data;
    GEOSProgressCallback* progress_cb;
    void* progress_cb_data;
    void* errorData;
    uint8_t WKBOutputDims;
    int WKBByteOrder;
    int initialized;
    std::unique_ptr<Point> point2d;
    std::optional<geos::algorithm::LineToCurveParams> lineToCurveParams;
    std::optional<geos::algorithm::CurveToLineParams> curveToLineParams;
    geos::util::ProgressFunction progressFunction;

    GEOSContextHandle_HS()
        :
        geomFactory(nullptr),
        noticeMessageOld(nullptr),
        noticeMessageNew(nullptr),
        noticeData(nullptr),
        errorMessageOld(nullptr),
        errorMessageNew(nullptr),
        interrupt_cb(nullptr),
        interrupt_cb_data(nullptr),
        progress_cb(nullptr),
        progress_cb_data(nullptr),
        errorData(nullptr),
        point2d(nullptr)
    {
        memset(msgBuffer, 0, sizeof(msgBuffer));
        geomFactory = GeometryFactory::getDefaultInstance();
        point2d = geomFactory->createPoint(CoordinateXY{0, 0});
        WKBOutputDims = 2;
        WKBByteOrder = getMachineByteOrder();
        setNoticeHandler(nullptr);
        setErrorHandler(nullptr);
        initialized = 1;

        progressFunction = [this](double progress, const char* message)
        {
            if (progress_cb) {
                (*progress_cb)(progress, message, progress_cb_data);
            }
        };
    }

    GEOSMessageHandler
    setNoticeHandler(GEOSMessageHandler nf)
    {
        GEOSMessageHandler f = noticeMessageOld;
        noticeMessageOld = nf;
        noticeMessageNew = nullptr;
        noticeData = nullptr;

        return f;
    }

    GEOSMessageHandler
    setErrorHandler(GEOSMessageHandler nf)
    {
        GEOSMessageHandler f = errorMessageOld;
        errorMessageOld = nf;
        errorMessageNew = nullptr;
        errorData = nullptr;

        return f;
    }

    GEOSMessageHandler_r
    setNoticeHandler(GEOSMessageHandler_r nf, void* userData)
    {
        GEOSMessageHandler_r f = noticeMessageNew;
        noticeMessageOld = nullptr;
        noticeMessageNew = nf;
        noticeData = userData;

        return f;
    }

    GEOSMessageHandler_r
    setErrorHandler(GEOSMessageHandler_r ef, void* userData)
    {
        GEOSMessageHandler_r f = errorMessageNew;
        errorMessageOld = nullptr;
        errorMessageNew = ef;
        errorData = userData;

        return f;
    }

    GEOSContextInterruptCallback*
    setInterruptHandler(GEOSContextInterruptCallback* cb, void* userData)
    {
        auto old = interrupt_cb;
        interrupt_cb = cb;
        interrupt_cb_data = userData;
        return old;
    }

    GEOSProgressCallback*
    setProgressCallback(GEOSProgressCallback* cb, void* userData)
    {
        auto old = progress_cb;
        progress_cb = cb;
        progress_cb_data = userData;
        return old;
    }

    void
    NOTICE_MESSAGE(GEOS_PRINTF_FORMAT const char *fmt, ...) GEOS_PRINTF_FORMAT_ATTR(2, 3)
    {
        if(nullptr == noticeMessageOld && nullptr == noticeMessageNew) {
            return;
        }

        va_list args;
        va_start(args, fmt);
        #ifdef __MINGW32__
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wsuggest-attribute=format"
        #endif
        int result = vsnprintf(msgBuffer, sizeof(msgBuffer) - 1, fmt, args);
        #ifdef __MINGW32__
        #pragma GCC diagnostic pop
        #endif
        va_end(args);

        if(result > 0) {
            if(noticeMessageOld) {
                noticeMessageOld("%s", msgBuffer);
            }
            else {
                noticeMessageNew(msgBuffer, noticeData);
            }
        }
    }

    void
    ERROR_MESSAGE(GEOS_PRINTF_FORMAT const char *fmt, ...) GEOS_PRINTF_FORMAT_ATTR(2, 3)
    {
        if(nullptr == errorMessageOld && nullptr == errorMessageNew) {
            return;
        }

        va_list args;
        va_start(args, fmt);
        #ifdef __MINGW32__
        #pragma GCC diagnostic push
        #pragma GCC diagnostic ignored "-Wsuggest-attribute=format"
        #endif
        int result = vsnprintf(msgBuffer, sizeof(msgBuffer) - 1, fmt, args);
        #ifdef __MINGW32__
        #pragma GCC diagnostic pop
        #endif
        va_end(args);

        if(result > 0) {
            if(errorMessageOld) {
                errorMessageOld("%s", msgBuffer);
            }
            else {
                errorMessageNew(msgBuffer, errorData);
            }
        }
    }
} GEOSContextHandleInternal_t;

class InputGeometry {

public:
    explicit InputGeometry(const Geometry* geom) :
        m_geom(const_cast<Geometry*>(geom)), m_owned(false) {}

    explicit InputGeometry(std::unique_ptr<Geometry> geom) :
        m_geom(geom.release()), m_owned(true) {}

    ~InputGeometry() {
        if (m_owned) {
            delete m_geom;
        }
    }

    operator const Geometry*() const {
        return m_geom;
    }

    const Geometry* get() const {
        return m_geom;
    }

    const Geometry* operator->() const {
        return m_geom;
    }

    bool isLinearized() const {
        return m_owned;
    }

    InputGeometry(const InputGeometry&) = delete;
    InputGeometry& operator=(const InputGeometry&) = delete;

    InputGeometry(InputGeometry&& other) noexcept : m_geom(other.m_geom), m_owned(other.m_owned) {
        other.m_geom = nullptr;
        other.m_owned = false;
    }
    InputGeometry& operator=(InputGeometry&& other) noexcept {
        m_geom = other.m_geom;
        m_owned = other.m_owned;
        other.m_geom = nullptr;
        other.m_owned = false;

        return *this;
    }

private:
    Geometry* m_geom;
    bool m_owned;
};

static bool
isCurvedType (geos::geom::GeometryTypeId typ) {
    return typ == geos::geom::GeometryTypeId::GEOS_CIRCULARSTRING ||
        typ == geos::geom::GeometryTypeId::GEOS_COMPOUNDCURVE ||
        typ == geos::geom::GeometryTypeId::GEOS_CURVEPOLYGON ||
        typ == geos::geom::GeometryTypeId::GEOS_MULTICURVE ||
        typ == geos::geom::GeometryTypeId::GEOS_MULTISURFACE;
}

InputGeometry convertToLineIfNeeded(GEOSContextHandle_t extHandle, const Geometry* g) {
    if (extHandle->curveToLineParams.has_value() && g != nullptr && (isCurvedType(g->getGeometryTypeId()) || g->hasCurvedComponents())) {
        return InputGeometry(g->getLinearized(extHandle->curveToLineParams.value()));
    }
    return InputGeometry(g);
}

Geometry* convertToCurveIfNeeded(GEOSContextHandle_t extHandle, std::unique_ptr<Geometry> g) {
    if (extHandle->lineToCurveParams.has_value() && g->hasCurvedComponents()) {
        return g->getCurved(extHandle->lineToCurveParams.value()).release();
    }
    return g.release();
}

// CAPI_ItemVisitor is used internally by the CAPI STRtree
// wrappers. It's defined here just to keep it out of the
// extern "C" block.
class CAPI_ItemVisitor : public geos::index::ItemVisitor {
    GEOSQueryCallback callback;
    void* userdata;
public:
    CAPI_ItemVisitor(GEOSQueryCallback cb, void* ud)
        : ItemVisitor(), callback(cb), userdata(ud) {}

    void operator()(void* item) {
        callback(item, userdata);
    }

    void
    visitItem(void* item) override
    {
        callback(item, userdata);
    }
};


//## PROTOTYPES #############################################

extern "C" const char GEOS_DLL* GEOSjtsport();
extern "C" char GEOS_DLL* GEOSasText(GEOSGeometry* g1);


namespace { // anonymous

char*
gstrdup_s(const char* str, const std::size_t size)
{
    char* out = static_cast<char*>(malloc(size + 1));
    if(nullptr != out) {
        // as no strlen call necessary, memcpy may be faster than strcpy
        std::memcpy(out, str, size + 1);
    }

    assert(nullptr != out);

    // we haven't been checking allocation before ticket #371
    if(nullptr == out) {
        throw(std::runtime_error("Failed to allocate memory for duplicate string"));
    }

    return out;
}

char*
gstrdup(std::string const& str)
{
    return gstrdup_s(str.c_str(), str.size());
}

struct InterruptManager {
    InterruptManager(GEOSContextHandle_t handle) :
        cb(handle->interrupt_cb),
        cb_data(handle->interrupt_cb_data) {
        if (cb) {
            geos::util::CurrentThreadInterrupt::registerCallback(cb, cb_data);
        }
    }

    ~InterruptManager() {
        if (cb != nullptr) {
            geos::util::CurrentThreadInterrupt::registerCallback(nullptr, nullptr);
        }
    }

    GEOSContextInterruptCallback* cb;
    void* cb_data;
};

struct NotInterruptible {
    explicit NotInterruptible(GEOSContextHandle_t handle) {
        (void) handle;
    }
};

using Interruptible = InterruptManager;

// RAII construct that ensures a progress callback is called at completion of an operation,
// even if that operation does not support progress reporting.
struct DefaultProgress {
    explicit DefaultProgress(GEOSContextHandle_t handle)
        : cb(handle->progress_cb)
        , cb_data(handle->progress_cb_data)
    {}

    ~DefaultProgress() {
        if (cb) {
            (*cb)(1.0, "", cb_data);
        }
    }

    GEOSProgressCallback* cb;
    void* cb_data;
};

// Construct that avoids automatic progress reporting.
// Used for functions that have progress reporting implemented.
struct ReportsProgress {
    explicit ReportsProgress(GEOSContextHandle_t handle) {
        (void) handle;
    }
};

// Construct for trivial functions that avoids automatic progress
// reporting.
using NoProgress = ReportsProgress;

template <typename T, typename = void>
struct is_complete : std::false_type {};

template <typename T>
struct is_complete<T, std::void_t<decltype(sizeof(T))>> : std::true_type {};

template <typename T, typename = void>
struct is_geometry_type : std::false_type {};

template <typename T>
struct is_geometry_type<T, std::enable_if_t<is_complete<T>::value>>
    : std::is_base_of<geos::geom::Geometry, T> {};

#define GEOS_CAPI_HANDLE_CASTS(CapiType, CppType) \
    [[maybe_unused]] inline CapiType* to_capi(CppType* p) { return reinterpret_cast<CapiType*>(p); } \
    [[maybe_unused]] inline const CapiType* to_capi(const CppType* p) { return reinterpret_cast<const CapiType*>(p); } \
    [[maybe_unused]] inline CppType* to_cpp(CapiType* p) { return reinterpret_cast<CppType*>(p); } \
    [[maybe_unused]] inline const CppType* to_cpp(const CapiType* p) { return reinterpret_cast<const CppType*>(p); }

GEOS_CAPI_HANDLE_CASTS(GEOSGeometry, geos::geom::Geometry)
GEOS_CAPI_HANDLE_CASTS(GEOSPreparedGeometry, geos::geom::prep::PreparedGeometry)
GEOS_CAPI_HANDLE_CASTS(GEOSClusterInfo, geos::operation::cluster::Clusters)
GEOS_CAPI_HANDLE_CASTS(GEOSCoordSequence, geos::geom::CoordinateSequence)
GEOS_CAPI_HANDLE_CASTS(GEOSCurveToLineParams, geos::algorithm::CurveToLineParams)
GEOS_CAPI_HANDLE_CASTS(GEOSBufferParams, geos::operation::buffer::BufferParameters)
GEOS_CAPI_HANDLE_CASTS(GEOSLineToCurveParams, geos::algorithm::LineToCurveParams)
GEOS_CAPI_HANDLE_CASTS(GEOSSTRtree, geos::index::strtree::TemplateSTRtree<void*>)
GEOS_CAPI_HANDLE_CASTS(GEOSWKTReader, geos::io::WKTReader)
GEOS_CAPI_HANDLE_CASTS(GEOSWKTWriter, geos::io::WKTWriter)
GEOS_CAPI_HANDLE_CASTS(GEOSWKBReader, geos::io::WKBReader)
GEOS_CAPI_HANDLE_CASTS(GEOSWKBWriter, geos::io::WKBWriter)
GEOS_CAPI_HANDLE_CASTS(GEOSGeoJSONReader, geos::io::GeoJSONReader)
GEOS_CAPI_HANDLE_CASTS(GEOSGeoJSONWriter, geos::io::GeoJSONWriter)

#undef GEOS_CAPI_HANDLE_CASTS

template <typename T,
          std::enable_if_t<is_geometry_type<T>::value &&
                           !std::is_same_v<geos::geom::Geometry, T> &&
                           !std::is_const_v<T>, int> = 0>
inline GEOSGeometry* to_capi(T* p) {
    return reinterpret_cast<GEOSGeometry*>(static_cast<geos::geom::Geometry*>(p));
}

template <typename T,
          std::enable_if_t<is_geometry_type<T>::value &&
                           !std::is_same_v<geos::geom::Geometry, T>, int> = 0>
inline const GEOSGeometry* to_capi(const T* p) {
    return reinterpret_cast<const GEOSGeometry*>(static_cast<const geos::geom::Geometry*>(p));
}

template <typename T,
          std::enable_if_t<!is_geometry_type<std::remove_cv_t<std::remove_pointer_t<T>>>::value, int> = 0>
inline T to_capi(T x) {
    return x;
}

} // namespace anonymous

static InputGeometry convertToLineIfNeeded(GEOSContextHandle_t extHandle, const GEOSGeometry* g) {
    return convertToLineIfNeeded(extHandle, to_cpp(g));
}

// Execute a lambda, using the given context handle to process errors.
// Return errval on error.
// Errval should be of the type returned by f, unless f returns a bool in which case we promote to char.
template<typename InterruptManagerType=InterruptManager, typename ProgressManagerType=DefaultProgress, typename F>
inline auto execute(
        GEOSContextHandle_t extHandle,
        typename std::conditional<std::is_same<decltype(std::declval<F>()()),bool>::value,
                                  char,
                                  decltype(std::declval<F>()())>::type errval,
        F&& f) -> decltype(errval) {
    if (extHandle == nullptr) {
        throw std::runtime_error("GEOS context handle is uninitialized, call initGEOS");
    }

    GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
    if (!handle->initialized) {
        return errval;
    }

    InterruptManagerType ic(handle);
    ProgressManagerType pc(handle);

    try {
        return f();
    } catch (const std::exception& e) {
        handle->ERROR_MESSAGE("%s", e.what());
    } catch (...) {
        handle->ERROR_MESSAGE("Unknown exception thrown");
    }

    return errval;
}

// Execute a lambda, using the given context handle to process errors.
// Return nullptr on error.
template<typename InterruptManagerType=InterruptManager, typename ProgressManagerType=DefaultProgress, typename F, typename std::enable_if<!std::is_void<decltype(std::declval<F>()())>::value, std::nullptr_t>::type = nullptr>
inline auto execute(GEOSContextHandle_t extHandle, F&& f) -> decltype(to_capi(f())) {
    if (extHandle == nullptr) {
        throw std::runtime_error("context handle is uninitialized, call initGEOS");
    }

    GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
    if (!handle->initialized) {
        return nullptr;
    }

    InterruptManagerType ic(handle);
    ProgressManagerType pc(handle);

    try {
        return to_capi(f());
    } catch (const std::exception& e) {
        handle->ERROR_MESSAGE("%s", e.what());
    } catch (...) {
        handle->ERROR_MESSAGE("Unknown exception thrown");
    }

    return nullptr;
}

// Execute a lambda, using the given context handle to process errors.
// No return value.
template<typename InterruptManagerType=InterruptManager, typename ProgressManagerType=DefaultProgress, typename F, typename std::enable_if<std::is_void<decltype(std::declval<F>()())>::value, std::nullptr_t>::type = nullptr>
inline void execute(GEOSContextHandle_t extHandle, F&& f) {
    GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

    if (handle != nullptr) {
        InterruptManagerType ic(handle);
    }

    try {
        f();
    } catch (const std::exception& e) {
        handle->ERROR_MESSAGE("%s", e.what());
    } catch (...) {
        handle->ERROR_MESSAGE("Unknown exception thrown");
    }
}

template<typename F>
GEOSGeometry* convertCurvesAndExecute(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, F&& f)
{
    return execute(extHandle, [&]() {
        const auto geom1 = convertToLineIfNeeded(extHandle, g1);
        const auto geom2 = convertToLineIfNeeded(extHandle, g2);

        auto result = f(geom1.get(), geom2.get());

        if (result) {
            if (extHandle->lineToCurveParams && (geom1.isLinearized() || geom2.isLinearized())) {
                result = result->getCurved(extHandle->lineToCurveParams.value());
            }

            result->setSRID(to_cpp(g1)->getSRID());
        }

        return result.release();
    });
}

template<typename InterruptManagerType=InterruptManager, typename ProgressManagerType=DefaultProgress, typename F>
GEOSGeometry* convertCurvesAndExecute(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, F&& f)
{
    return execute<InterruptManagerType, ProgressManagerType>(extHandle, [&]() {
        const auto geom1 = convertToLineIfNeeded(extHandle, g1);

        auto g3 = f(geom1.get());

        if (extHandle->lineToCurveParams && (geom1.isLinearized())) {
            g3 = g3->getCurved(extHandle->lineToCurveParams.value());
        }

        g3->setSRID(to_cpp(g1)->getSRID());
        return g3.release();
    });
}

extern "C" {

    GEOSContextHandle_t
    initGEOS_r(GEOSMessageHandler nf, GEOSMessageHandler ef)
    {
        GEOSContextHandle_t handle = GEOS_init_r();

        if(nullptr != handle) {
            GEOSContext_setNoticeHandler_r(handle, nf);
            GEOSContext_setErrorHandler_r(handle, ef);
        }

        return handle;
    }

    GEOSContextHandle_t
    GEOS_init_r()
    {
        GEOSContextHandleInternal_t* handle = new GEOSContextHandleInternal_t();

        geos::util::Interrupt::cancel();

        return static_cast<GEOSContextHandle_t>(handle);
    }

    GEOSMessageHandler
    GEOSContext_setNoticeHandler_r(GEOSContextHandle_t extHandle, GEOSMessageHandler nf)
    {
        GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(0 == handle->initialized) {
            return nullptr;
        }

        return handle->setNoticeHandler(nf);
    }

    GEOSMessageHandler
    GEOSContext_setErrorHandler_r(GEOSContextHandle_t extHandle, GEOSMessageHandler nf)
    {
        GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(0 == handle->initialized) {
            return nullptr;
        }

        return handle->setErrorHandler(nf);
    }

    GEOSMessageHandler_r
    GEOSContext_setNoticeMessageHandler_r(GEOSContextHandle_t extHandle, GEOSMessageHandler_r nf, void* userData)
    {
        GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(0 == handle->initialized) {
            return nullptr;
        }

        return handle->setNoticeHandler(nf, userData);
    }

    GEOSMessageHandler_r
    GEOSContext_setErrorMessageHandler_r(GEOSContextHandle_t extHandle, GEOSMessageHandler_r ef, void* userData)
    {
        GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(0 == handle->initialized) {
            return nullptr;
        }

        return handle->setErrorHandler(ef, userData);
    }

    GEOSContextInterruptCallback*
    GEOSContext_setInterruptCallback_r(GEOSContextHandle_t extHandle, GEOSContextInterruptCallback* cb, void* userData)
    {
        GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(0 == handle->initialized) {
            return nullptr;
        }

        return handle->setInterruptHandler(cb, userData);
    }

    GEOSProgressCallback*
    GEOSContext_setProgressCallback_r(GEOSContextHandle_t extHandle, GEOSProgressCallback* cb, void* userData)
    {
        if(0 == extHandle->initialized) {
            return nullptr;
        }

        return extHandle->setProgressCallback(cb, userData);
    }

    void GEOSContext_setCurveToLineParams_r(GEOSContextHandle_t extHandle, const GEOSCurveToLineParams* params)
    {
        if (params) {
            extHandle->curveToLineParams = *to_cpp(params);
        } else {
            extHandle->curveToLineParams = std::nullopt;
        }
    }

    void GEOSContext_setLineToCurveParams_r(GEOSContextHandle_t extHandle, const GEOSLineToCurveParams* params)
    {
        if (params) {
            extHandle->lineToCurveParams = *to_cpp(params);
        } else {
            extHandle->lineToCurveParams = std::nullopt;
        }
    }

    void
    finishGEOS_r(GEOSContextHandle_t extHandle)
    {
        // Fix up freeing handle w.r.t. malloc above
        delete extHandle;
        extHandle = nullptr;
    }

    void
    GEOS_finish_r(GEOSContextHandle_t extHandle)
    {
        finishGEOS_r(extHandle);
    }

    void
    GEOSFree_r(GEOSContextHandle_t extHandle, void* buffer)
    {
        assert(nullptr != extHandle);
        geos::ignore_unused_variable_warning(extHandle);

        free(buffer);
    }

//-----------------------------------------------------------
// relate()-related functions
//  return 0 = false, 1 = true, 2 = error occurred
//-----------------------------------------------------------

    char
    GEOSDisjoint_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->disjoint(geom2);
        });
    }

    char
    GEOSTouches_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->touches(geom2);
        });
    }

    char
    GEOSIntersects_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->intersects(geom2);
        });
    }

    char
    GEOSCrosses_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->crosses(geom2);
        });
    }

    char
    GEOSWithin_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->within(geom2);
        });
    }

    char
    GEOSContains_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->contains(geom2);
        });
    }

    char
    GEOSOverlaps_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->overlaps(geom2);
        });
    }

    char
    GEOSCovers_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->covers(geom2);
        });
    }

    char
    GEOSCoveredBy_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->coveredBy(geom2);
        });
    }

    char
    GEOSEquals_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            return geom1->equals(geom2);
        });
    }


//-------------------------------------------------------------------
// low-level relate functions
//------------------------------------------------------------------

    char
    GEOSRelatePattern_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, const char* imPattern)
    {
        return execute(extHandle, 2, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            std::string s(imPattern);
            return geom1->relate(geom2, s);
        });
    }

    char
    GEOSRelatePatternMatch_r(GEOSContextHandle_t extHandle, const char* intMatrix,
                             const char* imPattern)
    {
        return execute(extHandle, 2, [&]() {
            using geos::geom::IntersectionMatrix;

            std::string m(intMatrix);
            std::string p(imPattern);
            IntersectionMatrix im(m);

            return im.matches(p);
        });
    }

    char*
    GEOSRelate_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() {
            const auto geom1 = convertToLineIfNeeded(extHandle, g1);
            const auto geom2 = convertToLineIfNeeded(extHandle, g2);

            using geos::geom::IntersectionMatrix;

            auto im = geom1->relate(geom2);
            if(im == nullptr) {
                return (char*) nullptr;
            }

            return gstrdup(im->toString());
        });
    }

    char*
    GEOSRelateBoundaryNodeRule_r(GEOSContextHandle_t extHandle, const GEOSGeometry* geom1, const GEOSGeometry* geom2, int bnr)
    {
        using geos::operation::relate::RelateOp;
        using geos::geom::IntersectionMatrix;
        using geos::algorithm::BoundaryNodeRule;
        using geos::util::IllegalArgumentException;

        return execute(extHandle, [&]() -> char* {
            std::unique_ptr<IntersectionMatrix> im;
            const auto g1 = convertToLineIfNeeded(extHandle, geom1);
            const auto g2 = convertToLineIfNeeded(extHandle, geom2);

            switch (bnr) {
                case GEOSRELATE_BNR_MOD2: /* same as OGC */
                    im = RelateNG::relate(g1, g2,
                                          BoundaryNodeRule::getBoundaryRuleMod2());
                    break;
                case GEOSRELATE_BNR_ENDPOINT:
                    im = RelateNG::relate(g1, g2,
                                          BoundaryNodeRule::getBoundaryEndPoint());
                    break;
                case GEOSRELATE_BNR_MULTIVALENT_ENDPOINT:
                    im = RelateNG::relate(g1, g2,
                                          BoundaryNodeRule::getBoundaryMultivalentEndPoint());
                    break;
                case GEOSRELATE_BNR_MONOVALENT_ENDPOINT:
                    im = RelateNG::relate(g1, g2,
                                          BoundaryNodeRule::getBoundaryMonovalentEndPoint());
                    break;
                default:
                    std::ostringstream ss;
                    ss << "Invalid boundary node rule " << bnr;
                    throw IllegalArgumentException(ss.str());
            }

            if(!im) {
                return nullptr;
            }

            char* result = gstrdup(im->toString());

            return result;
        });
    }



//-----------------------------------------------------------------
// isValid
//-----------------------------------------------------------------


    char
    GEOSisValid_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, 2, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            using geos::operation::valid::IsValidOp;

            IsValidOp ivo(inputGeom);
            const TopologyValidationError* err = ivo.getValidationError();

            if(err) {
                handle->NOTICE_MESSAGE("%s", err->toString().c_str());
                return false;
            }
            else {
                return true;
            }
        });
    }

    char*
    GEOSisValidReason_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            using geos::operation::valid::IsValidOp;

            char* result = nullptr;
            char const* const validstr = "Valid Geometry";

            IsValidOp ivo(inputGeom);
            const TopologyValidationError* err = ivo.getValidationError();

            if(err) {
                std::ostringstream ss;
                ss.precision(15);
                ss << err->getCoordinate();
                const std::string errloc = ss.str();
                std::string errmsg(err->getMessage());
                errmsg += "[" + errloc + "]";
                result = gstrdup(errmsg);
            }
            else {
                result = gstrdup(std::string(validstr));
            }

            return result;
        });
    }

    char
    GEOSisValidDetail_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                        int flags, char** reason, GEOSGeometry** location)
    {
        using geos::operation::valid::IsValidOp;

        return execute(extHandle, 2, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            IsValidOp ivo(inputGeom);
            if(flags & GEOSVALID_ALLOW_SELFTOUCHING_RING_FORMING_HOLE) {
                ivo.setSelfTouchingRingFormingHoleValid(true);
            }
            const TopologyValidationError* err = ivo.getValidationError();
            if(err != nullptr) {
                if(location) {
                    *location = to_capi(to_cpp(g)->getFactory()->createPoint(err->getCoordinate()).release());
                }
                if(reason) {
                    std::string errmsg(err->getMessage());
                    *reason = gstrdup(errmsg);
                }
                return false;
            }

            if(location) {
                *location = nullptr;
            }
            if(reason) {
                *reason = nullptr;
            }
            return true; /* valid */

        });
    }

//-----------------------------------------------------------------
// general purpose
//-----------------------------------------------------------------

    char
    GEOSEqualsExact_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double tolerance)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g1)->equalsExact(to_cpp(g2), tolerance);
        });
    }

    char
    GEOSEqualsIdentical_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g1)->equalsIdentical(to_cpp(g2));
        });
    }

    int
    GEOSDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            *dist = to_cpp(g1)->distance(to_cpp(g2));
            return 1;
        });
    }

    char
    GEOSDistanceWithin_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double dist)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g1)->isWithinDistance(to_cpp(g2), dist);
        });
    }

    int
    GEOSDistanceIndexed_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = IndexedFacetDistance::distance(input1, input2);
            return 1;
        });
    }

    int
    GEOSHausdorffDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DiscreteHausdorffDistance::distance(*input1, *input2);
            return 1;
        });
    }

    int
    GEOSHausdorffDistanceWithPoints_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1, const GEOSGeometry* g2,
        double* dist, double* p1x, double* p1y,
    	double* p2x, double* p2y)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            DiscreteHausdorffDistance dhd(*input1, *input2);
            *dist = dhd.distance();
            const auto& pts = dhd.getCoordinates();
            *p1x = pts[0].x;
            *p1y = pts[0].y;
            *p2x = pts[1].x;
            *p2y = pts[1].y;
            return 1;
        });
    }

    int
    GEOSHausdorffDistanceDensify_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2,
                                   double densifyFrac, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DiscreteHausdorffDistance::distance(*input1, *input2, densifyFrac);
            return 1;
        });
    }

    int
    GEOSHausdorffDistanceDensifyWithPoints_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2,
		                   double densifyFrac, double* dist, double* p1x, double* p1y, double* p2x, double* p2y)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            DiscreteHausdorffDistance dhd(*input1, *input2);
            dhd.setDensifyFraction(densifyFrac);
            *dist = dhd.distance();
            const auto& pts = dhd.getCoordinates();
            *p1x = pts[0].x;
            *p1y = pts[0].y;
            *p2x = pts[1].x;
            *p2y = pts[1].y;
            return 1;
        });
    }

    int
    GEOSDirectedHausdorffDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DirectedHausdorffDistance::distance(*input1, *input2);
            return 1;
        });
    }

    int
    GEOSDirectedHausdorffDistanceWithPoints_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1, const GEOSGeometry* g2,
        double* dist, double* p1x, double* p1y,
        double* p2x, double* p2y)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            auto pts = DirectedHausdorffDistance::distancePoints(*input1, *input2);
            if (!pts) {
                *dist = std::numeric_limits<double>::quiet_NaN();
                *p1x = *p1y = *p2x = *p2y = std::numeric_limits<double>::quiet_NaN();
                return 1;
            }
            *dist = (*pts)[0].distance((*pts)[1]);
            *p1x = (*pts)[0].x;
            *p1y = (*pts)[0].y;
            *p2x = (*pts)[1].x;
            *p2y = (*pts)[1].y;
            return 1;
        });
    }

    int
    GEOSDirectedHausdorffDistanceWithin_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1, const GEOSGeometry* g2, double maxDistance)
    {
        return execute(extHandle, 2, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);
            return DirectedHausdorffDistance::isFullyWithinDistance(*input1, *input2, maxDistance) ? 1 : 0;
        });
    }

    int
    GEOSSymmetricHausdorffDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DirectedHausdorffDistance::hausdorffDistance(*input1, *input2);
            return 1;
        });
    }

    int
    GEOSFrechetDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DiscreteFrechetDistance::distance(*input1, *input2);
            return 1;
        });
    }

    int
    GEOSFrechetDistanceDensify_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double densifyFrac,
                                 double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            *dist = DiscreteFrechetDistance::distance(*input1, *input2, densifyFrac);
            return 1;
        });
    }

    int
    GEOSArea_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* area)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            *area = to_cpp(g)->getArea();
            return 1;
        });
    }

    int
    GEOSLength_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* length)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            *length = to_cpp(g)->getLength();
            return 1;
        });
    }

    GEOSCoordSequence*
    GEOSNearestPoints_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() -> CoordinateSequence* {
            if(to_cpp(g1)->isEmpty() || to_cpp(g2)->isEmpty()) {
                return nullptr;
            }

            const auto input1 = convertToLineIfNeeded(extHandle, g1);
            const auto input2 = convertToLineIfNeeded(extHandle, g2);

            return geos::operation::distance::DistanceOp::nearestPoints(input1, input2).release();
        });
    }

    static Clusters* capi_clusters(const Geometry* g,
                                   geos::operation::cluster::AbstractClusterFinder& finder)
    {
        std::vector<const Geometry*> input{g->getNumGeometries()};
        for (std::size_t i = 0; i < input.size(); i++) {
            input[i] = g->getGeometryN(i);
        }

        return new Clusters(finder.cluster(input));
    }

    GEOSClusterInfo*
    GEOSClusterDBSCAN_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double eps, unsigned minPoints)
    {
        return execute(extHandle, [&]() {
            geos::operation::cluster::DBSCANClusterFinder finder(eps, minPoints);
            const auto input = convertToLineIfNeeded(extHandle, g);
            return capi_clusters(input, finder);
        });
    }

    GEOSClusterInfo*
    GEOSClusterGeometryIntersects_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            geos::operation::cluster::GeometryIntersectsClusterFinder finder;
            const auto input = convertToLineIfNeeded(extHandle, g);
            return capi_clusters(input, finder);
        });
    }

    GEOSClusterInfo*
    GEOSClusterEnvelopeIntersects_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            geos::operation::cluster::EnvelopeIntersectsClusterFinder finder;
            return capi_clusters(to_cpp(g), finder);
        });
    }

    GEOSClusterInfo*
    GEOSClusterEnvelopeDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double d)
    {
        return execute(extHandle, [&]() {
            geos::operation::cluster::EnvelopeDistanceClusterFinder finder(d);
            return capi_clusters(to_cpp(g), finder);
        });
    }

    GEOSClusterInfo*
    GEOSClusterGeometryDistance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double d)
    {
        return execute(extHandle, [&]() {
            geos::operation::cluster::GeometryDistanceClusterFinder finder(d);
            const auto input = convertToLineIfNeeded(extHandle, g);
            return capi_clusters(input, finder);
        });
    }

    std::size_t GEOSClusterInfo_getNumClusters_r(GEOSContextHandle_t extHandle, const GEOSClusterInfo* clusters)
    {
        return execute(extHandle, 0, [&]() -> std::size_t {
            return static_cast<unsigned>(to_cpp(clusters)->getNumClusters());
        });
    }

    std::size_t GEOSClusterInfo_getClusterSize_r(GEOSContextHandle_t extHandle, const GEOSClusterInfo* clusters, std::size_t i)
    {
        return execute(extHandle, 0, [&]() {
            return static_cast<unsigned>(to_cpp(clusters)->getSize(i));
        });
    }

    const std::size_t* GEOSClusterInfo_getInputsForClusterN_r(GEOSContextHandle_t extHandle, const GEOSClusterInfo* clusters, std::size_t i)
    {
        return execute(extHandle, [&]() {
            return &*to_cpp(clusters)->begin(i);
        });
    }

    std::size_t* GEOSClusterInfo_getClustersForInputs_r(GEOSContextHandle_t extHandle, const GEOSClusterInfo* clusters)
    {
        return execute(extHandle, [&]() {
            auto ids = to_cpp(clusters)->getClusterIds(GEOS_CLUSTER_NONE);
            std::size_t* ids_buf = (size_t*) malloc(ids.size() * sizeof(std::size_t));
            if (!ids_buf) return ids_buf;
            std::copy(ids.begin(), ids.end(), ids_buf);
            return ids_buf;
        });
    }

    void GEOSClusterInfo_destroy_r(GEOSContextHandle_t, GEOSClusterInfo* clusters)
    {
        delete to_cpp(clusters);
    }

    GEOSGeometry*
    GEOSGeomFromWKT_r(GEOSContextHandle_t extHandle, const char* wkt)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            const std::string wktstring(wkt);
            WKTReader r(static_cast<GeometryFactory const*>(handle->geomFactory));

            auto g = r.read(wktstring);
            return g.release();
        });
    }

    char*
    GEOSGeomToWKT_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            // Deprecated, show untrimmed 2D output
            geos::io::WKTWriter writer;
            writer.setTrim(false);
            writer.setOutputDimension(2);
            char* result = gstrdup(writer.write(to_cpp(g1)));
            return result;
        });
    }

    // Remember to free the result!
    unsigned char*
    GEOSGeomToWKB_buf_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, std::size_t* size)
    {
        using geos::io::WKBWriter;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            int byteOrder = handle->WKBByteOrder;
            WKBWriter w(handle->WKBOutputDims, byteOrder);
            std::ostringstream os(std::ios_base::binary);
            w.write(*to_cpp(g), os);

#if __cplusplus >= 202002L
            const std::string_view wkbstring = os.view();
#else
            const std::string& wkbstring = os.str();
#endif
            const std::size_t len = wkbstring.length();
            unsigned char* result = static_cast<unsigned char*>(malloc(len));
            if (result) {
                std::memcpy(result, wkbstring.data(), len);
                *size = len;
            }
            return result;
        });
    }

    GEOSGeometry*
    GEOSGeomFromWKB_buf_r(GEOSContextHandle_t extHandle, const unsigned char* wkb, std::size_t size)
    {
        using geos::io::WKBReader;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            WKBReader r(*(static_cast<GeometryFactory const*>(handle->geomFactory)));
            return r.read(wkb, size).release();
        });
    }

    /* Read/write wkb hex values.  Returned geometries are
       owned by the caller.*/
    unsigned char*
    GEOSGeomToHEX_buf_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, std::size_t* size)
    {
        using geos::io::WKBWriter;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            int byteOrder = handle->WKBByteOrder;
            WKBWriter w(handle->WKBOutputDims, byteOrder);
            std::ostringstream os(std::ios_base::binary);
            w.writeHEX(*to_cpp(g), os);
#if __cplusplus >= 202002L
            const std::string_view hexstring = os.view();
#else
            const std::string& hexstring = os.str();
#endif
            unsigned char* result = static_cast<unsigned char*>(malloc(hexstring.size() + 1));
            if (result) {
                std::memcpy(result, hexstring.data(), hexstring.size());
                result[hexstring.size()] = '\0';
                *size = hexstring.size();
            }

            return result;
        });
    }

    GEOSGeometry*
    GEOSGeomFromHEX_buf_r(GEOSContextHandle_t extHandle, const unsigned char* hex, std::size_t size)
    {
        using geos::io::WKBReader;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            std::string_view hexstring(reinterpret_cast<const char*>(hex), size);
            WKBReader r(*(static_cast<GeometryFactory const*>(handle->geomFactory)));

            auto g = r.readHEX(hexstring);
            return g.release();
        });
    }

    char
    GEOSisEmpty_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g1)->isEmpty();
        });
    }

/************************************************************************
 * IsSimpleOp {
 */

    char
    GEOSisSimple_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, 2, [&]() {
            return convertToLineIfNeeded(extHandle, g1)->isSimple();
        });
    }

    char
    GEOSisSimpleDetail_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, int returnAllPoints, GEOSGeometry** result)
    {
        return execute(extHandle, 2, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            geos::operation::valid::IsSimpleOp iso(inputGeom);
            iso.setFindAllLocations(returnAllPoints);

            bool simple = iso.isSimple();
            if ( result ) {
                *result = nullptr;
                if (!simple) {
                    auto locations = iso.getNonSimpleLocations();
                    std::unique_ptr<Geometry> locGeom;
                    if (locations.size() == 1 || !returnAllPoints) {
                        locGeom = extHandle->geomFactory->createPoint(locations.front());
                    } else {
                        locGeom = extHandle->geomFactory->createMultiPoint(locations);
                    }
                    locGeom->setSRID(inputGeom->getSRID());
                    *result = to_capi(locGeom.release());
                }
            }

            return simple;
        });
    }

    GEOSisSimpleParams*
    GEOSisSimpleParams_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::algorithm::BoundaryNodeRule;

        return execute(extHandle, [&]() {
            GEOSisSimpleParams* p = new GEOSisSimpleParams();
            p->findAllLocations = false;
            p->boundaryNodeRule = GEOSRELATE_BNR_MOD2;
            return p;
        });
    }

    void
    GEOSisSimpleParams_destroy_r(GEOSContextHandle_t extHandle, GEOSisSimpleParams* parms)
    {
        (void)extHandle;
        delete parms;
    }

    void
    GEOSisSimpleParams_setFindAllLocations_r(GEOSContextHandle_t extHandle, GEOSisSimpleParams* params, int val)
    {
        (void)extHandle;
        params->findAllLocations = val;
    }

    void
    GEOSisSimpleParams_setBoundaryNodeRule_r(GEOSContextHandle_t extHandle, GEOSisSimpleParams* params, int bnr)
    {
        (void)extHandle;
        params->boundaryNodeRule = bnr;
    }


    char
    GEOSisSimpleWithParams_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSisSimpleParams* params, GEOSGeometry** result)
    {
        using geos::algorithm::BoundaryNodeRule;
        using geos::operation::valid::IsSimpleOp;
        using geos::util::IllegalArgumentException;

        return execute(extHandle, 2, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);
            std::unique_ptr<IsSimpleOp> op;

            switch ( params->boundaryNodeRule ) {
                case GEOSRELATE_BNR_MOD2: /* same as OGC */
                    op = std::make_unique<IsSimpleOp>(*inputGeom, BoundaryNodeRule::getBoundaryRuleMod2());
                    break;
                case GEOSRELATE_BNR_ENDPOINT:
                    op = std::make_unique<IsSimpleOp>(*inputGeom, BoundaryNodeRule::getBoundaryEndPoint());
                    break;
                case GEOSRELATE_BNR_MULTIVALENT_ENDPOINT:
                    op = std::make_unique<IsSimpleOp>(*inputGeom, BoundaryNodeRule::getBoundaryMultivalentEndPoint());
                    break;
                case GEOSRELATE_BNR_MONOVALENT_ENDPOINT:
                    op = std::make_unique<IsSimpleOp>(*inputGeom, BoundaryNodeRule::getBoundaryMonovalentEndPoint());
                    break;
                default:
                    std::ostringstream ss;
                    ss << "Invalid boundary node rule " << params->boundaryNodeRule;
                    throw IllegalArgumentException(ss.str());
            }

            op->setFindAllLocations( params->findAllLocations );


            bool simple = op->isSimple();
            if ( result ) {
                *result = nullptr;
                if (!simple) {
                    auto locations = op->getNonSimpleLocations();
                    std::unique_ptr<Geometry> locGeom;
                    if (locations.size() == 1 || ! params->findAllLocations ) {
                        locGeom = extHandle->geomFactory->createPoint(locations.front());
                    } else {
                        locGeom = extHandle->geomFactory->createMultiPoint(locations);
                    }
                    locGeom->setSRID(inputGeom->getSRID());
                    *result = to_capi(locGeom.release());
                }
            }

            return simple;
        });
    }

/*
 * IsSimpleOp }
 ************************************************************************/

    char
    GEOSisRing_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);
            const Curve* ls = dynamic_cast<const Curve*>(inputGeom.get());
            if(ls) {
                return ls->isRing();
            }
            else {
                return false;
            }
        });
    }

    //free the result of this
    char*
    GEOSGeomType_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            std::string s = to_cpp(g1)->getGeometryType();

            char* result = gstrdup(s);
            return result;
        });
    }

    // Return postgis geometry type index
    int
    GEOSGeomTypeId_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, -1, [&]() {
            return static_cast<int>(to_cpp(g1)->getGeometryTypeId());
        });
    }

//-------------------------------------------------------------------
// GEOS functions that return geometries
//-------------------------------------------------------------------

    GEOSGeometry*
    GEOSEnvelope_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            Geometry* g3 = to_cpp(g1)->getEnvelope().release();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3;
        });
    }

    GEOSGeometry*
    GEOSIntersection_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g1)->intersection(to_cpp(g2));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSIntersectionPrec_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return execute(extHandle, [&]() {
            std::unique_ptr<PrecisionModel> pm;
            if(gridSize != 0) {
                pm.reset(new PrecisionModel(1.0 / gridSize));
            }
            else {
                pm.reset(new PrecisionModel());
            }
            const Geometry* geom1 = to_cpp(g1);
            const Geometry* geom2 = to_cpp(g2);
            auto g3 = gridSize != 0 ?
              OverlayNG::overlay(geom1, geom2, OverlayNG::INTERSECTION, pm.get())
              :
              OverlayNGRobust::Overlay(geom1, geom2, OverlayNG::INTERSECTION);
            g3->setSRID(geom1->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSBuffer_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double width, int quadrantsegments)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            auto g3 = inputGeom->buffer(width, quadrantsegments);
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSBufferWithStyle_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double width, int quadsegs, int endCapStyle,
                          int joinStyle, double mitreLimit)
    {
        using geos::operation::buffer::BufferParameters;
        using geos::operation::buffer::BufferOp;
        using geos::util::IllegalArgumentException;

        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            BufferParameters bp;
            bp.setQuadrantSegments(quadsegs);

            if(endCapStyle > BufferParameters::CAP_SQUARE) {
                throw IllegalArgumentException("Invalid buffer endCap style");
            }
            bp.setEndCapStyle(
                static_cast<BufferParameters::EndCapStyle>(endCapStyle)
            );

            if(joinStyle > BufferParameters::JOIN_BEVEL) {
                throw IllegalArgumentException("Invalid buffer join style");
            }
            bp.setJoinStyle(
                static_cast<BufferParameters::JoinStyle>(joinStyle)
            );
            bp.setMitreLimit(mitreLimit);
            BufferOp op(inputGeom, bp);
            std::unique_ptr<Geometry> g3 = op.getResultGeometry(width);
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSDensify_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double tolerance)
    {
        using geos::geom::util::Densifier;

        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            Densifier densifier(inputGeom);
            densifier.setDistanceTolerance(tolerance);
            auto g3 = densifier.getResultGeometry();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSOffsetCurve_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double width, int quadsegs, int joinStyle,
                      double mitreLimit)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            BufferParameters bp;
            //-- use default cap style ROUND
            bp.setQuadrantSegments(quadsegs);

            if(joinStyle > BufferParameters::JOIN_BEVEL) {
                throw IllegalArgumentException("Invalid buffer join style");
            }
            bp.setJoinStyle(
                static_cast<BufferParameters::JoinStyle>(joinStyle)
            );
            bp.setMitreLimit(mitreLimit);

            OffsetCurve oc(*inputGeom, width, bp);
            std::unique_ptr<Geometry> g3 = oc.getCurve();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    /* @deprecated in 3.3.0 */
    GEOSGeometry*
    GEOSSingleSidedBuffer_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double width, int quadsegs, int joinStyle,
                            double mitreLimit, int leftSide)
    {
        return execute(extHandle, [&]() {
            BufferParameters bp;
            bp.setEndCapStyle(BufferParameters::CAP_FLAT);
            bp.setQuadrantSegments(quadsegs);

            if(joinStyle > BufferParameters::JOIN_BEVEL) {
                throw IllegalArgumentException("Invalid buffer join style");
            }
            bp.setJoinStyle(
                static_cast<BufferParameters::JoinStyle>(joinStyle)
            );
            bp.setMitreLimit(mitreLimit);

            bool isLeftSide = leftSide == 0 ? false : true;
            BufferBuilder bufBuilder(bp);
            std::unique_ptr<Geometry> g3 = bufBuilder.bufferLineSingleSided(to_cpp(g1), width, isLeftSide);
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSConvexHull_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);
            auto g3 = inputGeom->convexHull();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSConcaveHull_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1,
        double ratio,
        unsigned int allowHoles)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            ConcaveHull hull(inputGeom);
            hull.setMaximumEdgeLengthRatio(ratio);
            hull.setHolesAllowed(allowHoles);
            std::unique_ptr<Geometry> g3 = hull.getHull();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSConcaveHullByLength_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1,
        double length,
        unsigned int allowHoles)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            ConcaveHull hull(inputGeom);
            hull.setMaximumEdgeLength(length);
            hull.setHolesAllowed(allowHoles);
            std::unique_ptr<Geometry> g3 = hull.getHull();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSPolygonHullSimplify_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1,
        unsigned int isOuter,
        double vertexNumFraction)
    {
        return convertCurvesAndExecute(extHandle, g1, [&](const Geometry* inputGeom) {
            return PolygonHullSimplifier::hull(inputGeom, isOuter, vertexNumFraction);
        });
    }

    GEOSGeometry*
    GEOSPolygonHullSimplifyMode_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1,
        unsigned int isOuter,
        unsigned int parameterMode,
        double parameter)
    {
        return convertCurvesAndExecute(extHandle, g1, [&](const Geometry* inputGeom) {
            if (parameterMode == GEOSHULL_PARAM_AREA_RATIO) {
                return PolygonHullSimplifier::hullByAreaDelta(inputGeom, isOuter, parameter);
            }
            else if (parameterMode == GEOSHULL_PARAM_VERTEX_RATIO) {
                return PolygonHullSimplifier::hull(inputGeom, isOuter, parameter);
            }
            else {
                throw IllegalArgumentException("GEOSPolygonHullSimplifyMode_r: Unknown parameterMode");
            }
        });
    }

    GEOSGeometry*
    GEOSConcaveHullOfPolygons_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* g1,
        double lengthRatio,
        unsigned int isTight,
        unsigned int isHolesAllowed)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            std::unique_ptr<Geometry> g3 =
                ConcaveHullOfPolygons::concaveHullByLengthRatio(
                    inputGeom, lengthRatio,
                    isTight > 0,
                    isHolesAllowed > 0);
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSMinimumRotatedRectangle_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        using geos::algorithm::MinimumAreaRectangle;

        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            auto g3 = MinimumAreaRectangle::getMinimumRectangle(inputGeom);
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSMaximumInscribedCircle_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double tolerance)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            geos::algorithm::construct::MaximumInscribedCircle mic(inputGeom, tolerance);
            auto g3 = mic.getRadiusLine();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSLargestEmptyCircle_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, const GEOSGeometry* boundary, double tolerance)
    {
        return execute(extHandle, [&]() {
            const auto obstacles = convertToLineIfNeeded(extHandle, g);
            const auto bounds = convertToLineIfNeeded(extHandle, boundary);

            geos::algorithm::construct::LargestEmptyCircle lec(obstacles, bounds, tolerance);
            auto g3 = lec.getRadiusLine();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSMinimumWidth_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            geos::algorithm::MinimumDiameter m(inputGeom);
            auto g3 = m.getDiameter();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSMinimumClearanceLine_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);
            geos::precision::MinimumClearance mc(inputGeom);
            auto g3 = mc.getLine();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    int
    GEOSMinimumClearance_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* d)
    {
        return execute(extHandle, 2, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);
            geos::precision::MinimumClearance mc(inputGeom);
            double res = mc.getDistance();
            *d = res;
            return 0;
        });
    }


    GEOSGeometry*
    GEOSDifference_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g1)->difference(to_cpp(g2));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSDifferencePrec_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return execute(extHandle, [&]() {

            std::unique_ptr<PrecisionModel> pm;
            if(gridSize != 0) {
                pm.reset(new PrecisionModel(1.0 / gridSize));
            }
            else {
                pm.reset(new PrecisionModel());
            }
            const Geometry* geom1 = to_cpp(g1);
            const Geometry* geom2 = to_cpp(g2);
            auto g3 = gridSize != 0 ?
                OverlayNG::overlay(geom1, geom2, OverlayNG::DIFFERENCE, pm.get())
                :
                OverlayNGRobust::Overlay(geom1, geom2, OverlayNG::DIFFERENCE);
            g3->setSRID(geom1->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSBoundary_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g1)->getBoundary();
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSSymDifference_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g1)->symDifference(to_cpp(g2));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSSymDifferencePrec_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return execute(extHandle, [&]() {

            std::unique_ptr<PrecisionModel> pm;
            if(gridSize != 0) {
                pm.reset(new PrecisionModel(1.0 / gridSize));
            }
            else {
                pm.reset(new PrecisionModel());
            }
            const Geometry* geom1 = to_cpp(g1);
            const Geometry* geom2 = to_cpp(g2);
            auto g3 = gridSize != 0 ?
              OverlayNG::overlay(geom1, geom2, OverlayNG::SYMDIFFERENCE, pm.get())
              :
              OverlayNGRobust::Overlay(geom1, geom2, OverlayNG::SYMDIFFERENCE);
            g3->setSRID(geom1->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSUnion_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g1)->Union(to_cpp(g2));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSUnionPrec_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2, double gridSize)
    {
        return execute(extHandle, [&]() {

            std::unique_ptr<PrecisionModel> pm;
            if(gridSize != 0) {
                pm.reset(new PrecisionModel(1.0 / gridSize));
            }
            else {
                pm.reset(new PrecisionModel());
            }
            const Geometry* geom1 = to_cpp(g1);
            const Geometry* geom2 = to_cpp(g2);
            auto g3 = gridSize != 0 ?
              OverlayNG::overlay(geom1, geom2, OverlayNG::UNION, pm.get())
              :
              OverlayNGRobust::Overlay(geom1, geom2, OverlayNG::UNION);
            g3->setSRID(geom1->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSCoverageUnion_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return convertCurvesAndExecute(extHandle, g, [&](const Geometry* inputGeom) {
            return geos::coverage::CoverageUnion::Union(inputGeom);
        });
    }

    GEOSGeometry*
    GEOSDisjointSubsetUnion_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return convertCurvesAndExecute(extHandle, g, [&](const Geometry* inputGeom) {
            return geos::operation::geounion::DisjointSubsetUnion::Union(inputGeom);
        });
    }

    GEOSGeometry*
    GEOSUnaryUnion_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute<Interruptible, ReportsProgress>(extHandle, [&]() {
            auto g3 = geos::operation::geounion::UnaryUnionOp::Union(*to_cpp(g), &extHandle->progressFunction);
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSUnaryUnionPrec_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double gridSize)
    {
        return execute<Interruptible, DefaultProgress>(extHandle, [&]() {

            std::unique_ptr<PrecisionModel> pm;
            if(gridSize != 0) {
                pm.reset(new PrecisionModel(1.0 / gridSize));
            }
            else {
                pm.reset(new PrecisionModel());
            }
            const Geometry* geom1 = to_cpp(g1);
            auto g3 = gridSize != 0 ?
              UnaryUnionNG::Union(geom1, *pm)
              :
              OverlayNGRobust::Union(geom1);
            g3->setSRID(geom1->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSNode_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            auto g3 = geos::noding::GeometryNoder::node(*to_cpp(g));
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSSplit_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, const GEOSGeometry* edge)
    {
        return execute(extHandle, [&]() {
            auto g3 = geos::operation::split::GeometrySplitter::split(*to_cpp(g), *to_cpp(edge));
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSUnionCascaded_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            // CascadedUnion is the same as UnaryUnion, except that
            // CascadedUnion only works on MultiPolygon, so we just delegate
            // now and retain a check on MultiPolygon type.
            const MultiPolygon *p = dynamic_cast<const MultiPolygon *>(to_cpp(g1));
            if (!p) {
                throw IllegalArgumentException("Invalid argument (must be a MultiPolygon)");
            }
            return GEOSUnaryUnion_r(extHandle, g1);
        });
    }

    GEOSGeometry*
    GEOSPointOnSurface_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            auto ret = convertToLineIfNeeded(extHandle, g1)->getInteriorPoint();
            ret->setSRID(to_cpp(g1)->getSRID());
            return ret.release();
        });
    }

    GEOSGeometry*
    GEOSClipByRect_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double xmin, double ymin, double xmax, double ymax)
    {
        return convertCurvesAndExecute(extHandle, g, [&](const Geometry* inputGeom) {
            using geos::operation::intersection::Rectangle;
            using geos::operation::intersection::RectangleIntersection;
            Rectangle rect(xmin, ymin, xmax, ymax);
            std::unique_ptr<Geometry> g3 = RectangleIntersection::clip(*inputGeom, rect);
            g3->setSRID(to_cpp(g)->getSRID());
            return g3;
        });
    }

    GEOSGeometry*
    GEOSSubdivideByGrid_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double xmin, double ymin,
                          double xmax, double ymax, unsigned nx, unsigned ny, int include_exterior)
    {
        return convertCurvesAndExecute(extHandle, g, [&](const Geometry* inputGeom) {
            Envelope env(xmin, xmax, ymin, ymax);
            double dx = env.getWidth() / static_cast<double>(nx);
            double dy = env.getHeight() / static_cast<double>(ny);
            geos::operation::grid::Grid<geos::operation::grid::bounded_extent> grid(env, dx, dy);

            return geos::operation::grid::GridIntersection::subdividePolygon(grid, *inputGeom, include_exterior);
        });
    }

    int
    GEOSGridIntersectionFractions_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double xmin, double ymin,
                                    double xmax, double ymax, unsigned nx, unsigned ny, float* buf)
    {
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Warray-bounds"
#endif
        return execute(extHandle, 0, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            Envelope env(xmin, xmax, ymin, ymax);
            double dx = env.getWidth() / static_cast<double>(nx);
            double dy = env.getHeight() / static_cast<double>(ny);
            geos::operation::grid::Grid<geos::operation::grid::bounded_extent> grid(env, dx, dy);

            // Matrix wants a shared_ptr, but we don't actually want anything to be freed because
            // buf is externally owned. So we give it an empty deleter.
            std::shared_ptr<float[]> bufPtr(buf, [](float*) {});

            auto cov = std::make_shared<geos::operation::grid::Matrix<float>>(ny, nx, bufPtr);
            geos::operation::grid::GridIntersection isect(grid, *inputGeom, cov);

            return 1;
        });
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
    }

    GEOSGeometry*
    GEOSGeom_transformXY_r(GEOSContextHandle_t handle, const GEOSGeometry* g, GEOSTransformXYCallback callback, void* userdata) {

        struct TransformFilter final: public geos::geom::CoordinateFilter {
            TransformFilter(GEOSTransformXYCallback p_callback,
                            void* p_userdata) :
                            m_callback(p_callback),
                            m_userdata(p_userdata) {}

            void filter_rw(CoordinateXY* c) const override {
                if (!m_callback(&(c->x), &(c->y), m_userdata)) {
                    throw std::runtime_error(std::string("Failed to transform coordinates."));
                }
            }

            GEOSTransformXYCallback m_callback;
            void* m_userdata;
        };

        return execute(handle, [&]() {
            TransformFilter filter(callback, userdata);
            auto ret = to_cpp(g)->clone();
            ret->apply_rw(&filter);
            ret->geometryChanged();
            return ret.release();
        });
    }


    GEOSGeometry*
    GEOSGeom_transformXYZ_r(GEOSContextHandle_t handle, const GEOSGeometry* g, GEOSTransformXYZCallback callback, void* userdata) {

        struct TransformFilter final: public geos::geom::CoordinateFilter {
            TransformFilter(GEOSTransformXYZCallback p_callback,
                            void* p_userdata) :
                            m_callback(p_callback),
                            m_userdata(p_userdata) {}

            void filter_rw(Coordinate* c) const override {
                if (!m_callback(&(c->x), &(c->y), &(c->z), m_userdata)) {
                    throw std::runtime_error(std::string("Failed to transform coordinates."));
                }
            }

            GEOSTransformXYZCallback m_callback;
            void* m_userdata;
        };

        return execute(handle, [&]() {
            TransformFilter filter(callback, userdata);
            auto ret = to_cpp(g)->clone();
            ret->apply_rw(&filter);
            ret->geometryChanged();
            return ret.release();
        });
    }


//-------------------------------------------------------------------
// memory management functions
//------------------------------------------------------------------

    void
    GEOSGeom_destroy_r(GEOSContextHandle_t extHandle, GEOSGeometry* a)
    {
        execute(extHandle, [&]() {
            // FIXME: mloskot: Does this try-catch around delete means that
            // destructors in GEOS may throw? If it does, this is a serious
            // violation of "never throw an exception from a destructor" principle
            delete to_cpp(a);
        });
    }

    void
    GEOSGeom_setUserData_r(GEOSContextHandle_t extHandle, GEOSGeometry* g, void* userData)
    {
        execute(extHandle, [&]() {
            to_cpp(g)->setUserData(userData);
        });
    }

    void
    GEOSSetSRID_r(GEOSContextHandle_t extHandle, GEOSGeometry* g, int srid)
    {
        execute(extHandle, [&]() {
            to_cpp(g)->setSRID(srid);
        });
    }


    int
    GEOSGetNumCoordinates_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, -1, [&]() {
            return static_cast<int>(to_cpp(g)->getNumPoints());
        });
    }

    /*
     * Return -1 on exception, 0 otherwise.
     * Converts Geometry to normal form (or canonical form).
     */
    int
    GEOSNormalize_r(GEOSContextHandle_t extHandle, GEOSGeometry* g)
    {
        return execute(extHandle, -1, [&]() {
            to_cpp(g)->normalize();
            return 0; // SUCCESS
        });
    }

    int
    GEOSOrientPolygons_r(GEOSContextHandle_t extHandle, GEOSGeometry* g, int exteriorCW)
    {
        return execute(extHandle, -1, [&]() {
            class OrientPolygons : public geos::geom::GeometryComponentFilter {
            public:
                OrientPolygons(bool isExteriorCW) : exteriorCW(isExteriorCW) {}

                void filter_rw(Geometry* g) override {
                    if (g->getGeometryTypeId() == geos::geom::GeometryTypeId::GEOS_POLYGON) {
                        auto p = geos::detail::down_cast<Polygon*>(g);
                        p->orientRings(exteriorCW);
                    } else if (g->getGeometryTypeId() == geos::geom::GeometryTypeId::GEOS_CURVEPOLYGON) {
                        throw geos::util::UnsupportedOperationException("Curved geometries not supported.");
                    }
                }

            private:
                bool exteriorCW;
            };

            OrientPolygons op(exteriorCW);
            to_cpp(g)->apply_rw(&op);

            return 0;
        });
    }

    int
    GEOSGetNumInteriorRings_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, -1, [&]() {
            const Surface* p = dynamic_cast<const Surface*>(to_cpp(g1));
            if(!p) {
                throw IllegalArgumentException("Argument is not a Surface");
            }
            return static_cast<int>(p->getNumInteriorRing());
        });
    }


    // returns -1 on error and 1 for non-multi geometries
    int
    GEOSGetNumGeometries_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, -1, [&]() {
            return static_cast<int>(to_cpp(g1)->getNumGeometries());
        });
    }


    /*
     * Call only on GEOMETRYCOLLECTION or MULTI*.
     * Return a pointer to the internal Geometry.
     */
    const GEOSGeometry*
    GEOSGetGeometryN_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, int n)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, [&]() {
            if(n < 0) {
                throw IllegalArgumentException("Index must be non-negative.");
            }
            return to_cpp(g1)->getGeometryN(static_cast<size_t>(n));
        });
    }

    int
    GEOSGetNumCurves_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, -1, [&]() {
            const Curve* curve = dynamic_cast<const Curve*>(to_cpp(g1));
            if (curve) {
                return static_cast<int>(curve->getNumCurves());
            }

            return 0;
        });
    }

    const GEOSGeometry*
    GEOSGetCurveN_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, int n)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, [&]() -> const Geometry* {
            if(n < 0) {
                throw IllegalArgumentException("Index must be non-negative.");
            }

            const Curve* curve = dynamic_cast<const Curve*>(to_cpp(g));
            if (curve) {
                return curve->getCurveN(static_cast<std::size_t>(n));
            }

            return nullptr;
        });
    }

    /*
     * Call only on LineString, CircularString, or CompoundCurve
     * Returns NULL on exception
     */
    GEOSGeometry*
    GEOSGeomGetPointN_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, int n)
    {
        return execute(extHandle, [&]() {
            const Curve* ls = dynamic_cast<const Curve*>(to_cpp(g1));
            if(!ls) {
                throw IllegalArgumentException("Argument is not a Curve (LineString, CircularString, or CompoundCurve)");
            }
            if(n < 0) {
                throw IllegalArgumentException("Index must be non-negative.");
            }
            return ls->getPointN(static_cast<size_t>(n)).release();
        });
    }

    /*
     * Call only on LineString, CircularString, or CompoundCurve
     * Returns NULL on exception
     */
    GEOSGeometry*
    GEOSGeomGetStartPoint_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            const Curve* ls = dynamic_cast<const Curve*>(to_cpp(g1));
            if(!ls) {
                throw IllegalArgumentException("Argument is not a Curve (LineString, CircularString, or CompoundCurve)");
            }

            return ls->getStartPoint().release();
        });
    }

    /*
     * Call only on LineString, CircularString, or CompoundCurve
     * Returns NULL on exception
     */
    GEOSGeometry*
    GEOSGeomGetEndPoint_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, [&]() {
            const Curve* ls = dynamic_cast<const Curve*>(to_cpp(g1));
            if(!ls) {
                throw IllegalArgumentException("Argument is not a Curve (LineString, CircularString, or CompoundCurve)");
            }
            return ls->getEndPoint().release();
        });
    }

    /*
     * Call only on LINESTRING or MULTILINESTRING
     * return 2 on exception, 1 on true, 0 on false
     */
    char
    GEOSisClosed_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, 2, [&]() {
            const Geometry* geom = to_cpp(g1);
            const Curve* ls = dynamic_cast<const Curve*>(geom);
            if(ls) {
                return ls->isClosed();
            }

            const MultiLineString* mls = dynamic_cast<const MultiLineString*>(geom);
            if(mls) {
                return mls->isClosed();
            }

            const MultiCurve* mc = dynamic_cast<const MultiCurve*>(geom);
            if(mc) {
                return mc->isClosed();
            }

            throw IllegalArgumentException("Argument is not a Curve, MultiLineString, or MultiCurve");
        });
    }

    /*
     * Call only on LineString, CircularString, or CompoundCurve
     * Returns NULL on exception
     */
    int
    GEOSGeomGetLength_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double* length)
    {
        return execute(extHandle, 0, [&]() {
            const Curve* ls = dynamic_cast<const Curve*>(to_cpp(g1));
            if(!ls) {
                throw IllegalArgumentException("Argument is not a Curve (LineString, CircularString, or CompoundCurve)");
            }
            *length = ls->getLength();
            return 1;
        });
    }

    /*
     * Call only on LineString, CircularString, or CompoundCurve
     * Returns NULL on exception
     */
    int
    GEOSGeomGetNumPoints_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute(extHandle, -1, [&]() {
            const Curve* ls = dynamic_cast<const Curve*>(to_cpp(g1));
            if(!ls) {
                throw IllegalArgumentException("Argument is not a Curve (LineString, CircularString, or CompoundCurve)");
            }
            return static_cast<int>(ls->getNumPoints());
        });
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetX_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double* x)
    {
        return execute(extHandle, 0, [&]() {
            const Point* po = dynamic_cast<const Point*>(to_cpp(g1));
            if(!po) {
                throw IllegalArgumentException("Argument is not a Point");
            }
            *x = po->getX();
            return 1;
        });
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetY_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double* y)
    {
        return execute(extHandle, 0, [&]() {
            const Point* po = dynamic_cast<const Point*>(to_cpp(g1));
            if(!po) {
                throw IllegalArgumentException("Argument is not a Point");
            }
            *y = po->getY();
            return 1;
        });
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetZ_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double* z)
    {
        return execute(extHandle, 0, [&]() {
            const Point* po = dynamic_cast<const Point*>(to_cpp(g1));
            if(!po) {
                throw IllegalArgumentException("Argument is not a Point");
            }
            *z = po->getZ();
            return 1;
        });
    }

    /*
     * For POINT
     * returns 0 on exception, otherwise 1
     */
    int
    GEOSGeomGetM_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double* m)
    {
        return execute(extHandle, 0, [&]() {
            const Point* po = dynamic_cast<const Point*>(to_cpp(g1));
            if(!po) {
                throw IllegalArgumentException("Argument is not a Point");
            }
            *m = po->getM();
            return 1;
        });
    }

    /*
     * Call only on polygon
     * Return a pointer to the internal Geometry.
     */
    const GEOSGeometry*
    GEOSGetExteriorRing_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, [&]() {
            const Surface* p = dynamic_cast<const Surface*>(to_cpp(g1));
            if(!p) {
                throw IllegalArgumentException("Invalid argument (must be a Surface)");
            }
            return p->getExteriorRing();
        });
    }

    /*
     * Call only on polygon
     * Return a pointer to internal storage, do not destroy it.
     */
    const GEOSGeometry*
    GEOSGetInteriorRingN_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, int n)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, [&]() {
            const Surface* p = dynamic_cast<const Surface*>(to_cpp(g1));
            if(!p) {
                throw IllegalArgumentException("Invalid argument (must be a Surface)");
            }
            if(n < 0) {
                throw IllegalArgumentException("Index must be non-negative.");
            }
            return p->getInteriorRingN(static_cast<size_t>(n));
        });
    }

    GEOSGeometry*
    GEOSGetCentroid_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() -> Geometry* {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            auto ret = inputGeom->getCentroid();
            ret->setSRID(to_cpp(g)->getSRID());
            return ret.release();
        });
    }

    int
    GEOSHilbertCode_r(GEOSContextHandle_t extHandle, const GEOSGeometry *geom,
                const GEOSGeometry* extent, unsigned int level,
                unsigned int *code)
    {
        using geos::shape::fractal::HilbertEncoder;

        return execute(extHandle, 0, [&]() {
            Envelope e = *to_cpp(extent)->getEnvelopeInternal();
            HilbertEncoder encoder(level, e);
            *code = encoder.encode(to_cpp(geom)->getEnvelopeInternal());
            return 1;
        });
    }

    GEOSGeometry*
    GEOSMinimumBoundingCircle_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
        double* radius, GEOSGeometry** center)
    {
        return execute(extHandle, [&]() -> Geometry* {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            geos::algorithm::MinimumBoundingCircle mc(inputGeom);
            std::unique_ptr<Geometry> ret = mc.getCircle();
            const GeometryFactory* gf = handle->geomFactory;
            if (center) *center = to_capi(gf->createPoint(mc.getCentre()).release());
            if (radius) *radius = mc.getRadius();
            ret->setSRID(to_cpp(g)->getSRID());
            return ret.release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCollection_r(GEOSContextHandle_t extHandle, int type)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            std::unique_ptr<Geometry> g = 0;
            switch(type) {
            case GEOS_GEOMETRYCOLLECTION:
                g = gf->createGeometryCollection();
                break;
            case GEOS_MULTIPOINT:
                g = gf->createMultiPoint();
                break;
            case GEOS_MULTILINESTRING:
                g = gf->createMultiLineString();
                break;
            case GEOS_MULTIPOLYGON:
                g = gf->createMultiPolygon();
                break;
            case GEOS_MULTICURVE:
                g = gf->createMultiCurve();
                break;
            case GEOS_MULTISURFACE:
                g = gf->createMultiSurface();
                break;
            default:
                throw IllegalArgumentException("Unsupported type request for GEOSGeom_createEmptyCollection_r");
            }

            return g.release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createCollection_r(GEOSContextHandle_t extHandle, int type, GEOSGeometry** geoms, unsigned int ngeoms)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            const GeometryFactory* gf = handle->geomFactory;

            std::vector<std::unique_ptr<Geometry>> vgeoms(ngeoms);
            for (std::size_t i = 0; i < ngeoms; i++) {
                vgeoms[i].reset(to_cpp(geoms[i]));
            }

            std::unique_ptr<Geometry> g;
            switch(type) {
            case GEOS_GEOMETRYCOLLECTION:
                g = gf->createGeometryCollection(std::move(vgeoms));
                break;
            case GEOS_MULTIPOINT:
                g = gf->createMultiPoint(std::move(vgeoms));
                break;
            case GEOS_MULTILINESTRING:
                g = gf->createMultiLineString(std::move(vgeoms));
                break;
            case GEOS_MULTIPOLYGON:
                g = gf->createMultiPolygon(std::move(vgeoms));
                break;
            case GEOS_MULTICURVE:
                g = gf->createMultiCurve(std::move(vgeoms));
                break;
            case GEOS_MULTISURFACE:
                g = gf->createMultiSurface(std::move(vgeoms));
                break;
            default:
                handle->ERROR_MESSAGE("Unsupported type request for GEOSGeom_createCollection_r");
            }

            return g.release();
        });
    }

    GEOSGeometry**
    GEOSGeom_releaseCollection_r(GEOSContextHandle_t extHandle, GEOSGeometry* collection, unsigned int * ngeoms)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            if (ngeoms == nullptr) {
                handle->ERROR_MESSAGE("Parameter ngeoms of GEOSGeom_releaseCollection_r must not be null");
            }

            GeometryCollection *col = dynamic_cast<GeometryCollection*>(to_cpp(collection));
            if (!col) {
                handle->ERROR_MESSAGE("Parameter collection of GEOSGeom_releaseCollection_r must be a collection");
            } else {
                *ngeoms = static_cast<unsigned int>(col->getNumGeometries());
            }

            // Early exit on empty/null input
            if (!col || *ngeoms == 0) {
                return static_cast<GEOSGeometry**>(nullptr);
            }

            std::vector<std::unique_ptr<Geometry>> subgeoms = col->releaseGeometries();

            GEOSGeometry** subgeomArray = static_cast<GEOSGeometry**>(malloc(sizeof(GEOSGeometry*) * subgeoms.size()));
            for (std::size_t i = 0; i < subgeoms.size(); i++) {
                subgeomArray[i] = to_capi(subgeoms[i].release());
            }

            return subgeomArray;
        });
    }

    GEOSGeometry*
    GEOSPolygonize_r(GEOSContextHandle_t extHandle, const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        using geos::operation::polygonize::Polygonizer;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);

            // Polygonize
            Polygonizer plgnzr;
            int srid = 0;
            for(std::size_t i = 0; i < ngeoms; ++i) {
                const Geometry* geom = to_cpp(g[i]);
                plgnzr.add(geom);
                if (!srid) {
                    srid = geom->getSRID();
                }
            }

            auto polys = plgnzr.getSurfaces();
            const GeometryFactory* gf = handle->geomFactory;
            auto out = gf->createGeometryCollection(std::move(polys));
            out->setSRID(srid);
            return out.release();
        });
    }

    GEOSGeometry*
    GEOSPolygonize_valid_r(GEOSContextHandle_t extHandle, const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        using geos::operation::polygonize::Polygonizer;

        return execute(extHandle, [&]() -> Geometry* {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            std::unique_ptr<Geometry> out;

            // Polygonize
            Polygonizer plgnzr(true);
            int srid = 0;
            for(std::size_t i = 0; i < ngeoms; ++i) {
                const Geometry* geom = to_cpp(g[i]);
                plgnzr.add(geom);
                if (!srid) {
                    srid = geom->getSRID();
                }
            }

            auto surfaces = plgnzr.getSurfaces();
            if (surfaces.empty()) {
                out = handle->geomFactory->createGeometryCollection();
            } else if (surfaces.size() == 1) {
                out = std::move(surfaces[0]);
            } else {
                const bool isCurved = std::any_of(surfaces.begin(), surfaces.end(), [](const auto& poly) {
                    return poly->hasCurvedComponents();
                });

                if (isCurved) {
                    out = handle->geomFactory->createMultiSurface(std::move(surfaces));
                } else {
                    std::vector<std::unique_ptr<Polygon>> polygons(surfaces.size());
                    for (std::size_t i = 0; i < surfaces.size(); i++) {
                        polygons[i].reset(geos::detail::down_cast<Polygon*>(surfaces[i].release()));
                    }
                    out = handle->geomFactory->createMultiPolygon(std::move(polygons));
                }
            }

            out->setSRID(srid);
            return out.release();
        });
    }

    GEOSGeometry*
    GEOSBuildArea_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        using geos::operation::polygonize::BuildArea;

        return execute(extHandle, [&]() {
            BuildArea builder;
            auto out = builder.build(to_cpp(g));
            out->setSRID(to_cpp(g)->getSRID());
            return out.release();
        });
    }

/************************************************************************
 * Make Valid
 */

    GEOSGeometry*
    GEOSMakeValid_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        GEOSMakeValidParams params;
        params.method = GEOS_MAKE_VALID_LINEWORK;
        params.keepCollapsed = 1;
        return GEOSMakeValidWithParams_r(extHandle, g, &params);
    }

    GEOSMakeValidParams*
    GEOSMakeValidParams_create_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSMakeValidParams* p = new GEOSMakeValidParams();
            p->method = GEOS_MAKE_VALID_LINEWORK;
            p->keepCollapsed = 0;
            return p;
        });
    }

    void
    GEOSMakeValidParams_destroy_r(GEOSContextHandle_t extHandle, GEOSMakeValidParams* parms)
    {
        (void)extHandle;
        delete parms;
    }

    int
    GEOSMakeValidParams_setKeepCollapsed_r(GEOSContextHandle_t extHandle,
        GEOSMakeValidParams* p, int keepCollapsed)
    {
        return execute(extHandle, 0, [&]() {
            p->keepCollapsed = keepCollapsed;
            return 1;
        });
    }

    int
    GEOSMakeValidParams_setMethod_r(GEOSContextHandle_t extHandle,
        GEOSMakeValidParams* p, GEOSMakeValidMethods method)
    {
        return execute(extHandle, 0, [&]() {
            p->method = method;
            return 1;
        });
    }

    GEOSGeometry*
    GEOSMakeValidWithParams_r(
        GEOSContextHandle_t extHandle,
        const GEOSGeometry* input,
        const GEOSMakeValidParams* params)
    {
        using geos::geom::util::GeometryFixer;
        using geos::operation::valid::MakeValid;

        return convertCurvesAndExecute(extHandle, input, [params](const Geometry* g) {
            if (params && params->method == GEOS_MAKE_VALID_LINEWORK) {
                MakeValid makeValid;
                return makeValid.build(g);
            }
            if (params && params->method == GEOS_MAKE_VALID_STRUCTURE) {
                GeometryFixer fixer(g);
                fixer.setKeepCollapsed(params->keepCollapsed == 0 ? false : true);
                return fixer.getResult();
            }

            throw IllegalArgumentException("Unknown method in GEOSMakeValidParams");
        });
    }

    GEOSGeometry*
    GEOSRemoveRepeatedPoints_r(
        GEOSContextHandle_t extHandle,
        const GEOSGeometry* g,
        double tolerance)
    {
        using geos::operation::valid::RepeatedPointRemover;

        return execute(extHandle, [&]() {
            auto out = RepeatedPointRemover::removeRepeatedPoints(to_cpp(g), tolerance);
            out->setSRID(to_cpp(g)->getSRID());
            return out.release();
        });
    }

    GEOSGeometry*
    GEOSPolygonizer_getCutEdges_r(GEOSContextHandle_t extHandle, const GEOSGeometry* const* g, unsigned int ngeoms)
    {
        using geos::operation::polygonize::Polygonizer;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            // Polygonize
            Polygonizer plgnzr;
            int srid = 0;
            for(std::size_t i = 0; i < ngeoms; ++i) {
                const Geometry* geom = to_cpp(g[i]);
                plgnzr.add(geom);
                if (srid == 0) {
                    srid = geom->getSRID();
                }
            }

            const std::vector<const SimpleCurve*>& lines = plgnzr.getCutEdges();

            // We need a vector of Geometry pointers, not Polygon pointers.
            // STL vector doesn't allow transparent upcast of this
            // nature, so we explicitly convert.
            // (it's just a waste of processor and memory, btw)
            // XXX mloskot: See comment for GEOSPolygonize_r

            std::vector<std::unique_ptr<Geometry>> linevec(lines.size());

            for(std::size_t i = 0, n = lines.size(); i < n; ++i) {
                linevec[i] = lines[i]->clone();
            }

            auto out = gf->createGeometryCollection(std::move(linevec));
            out->setSRID(srid);

            return out.release();
        });
    }

    GEOSGeometry*
    GEOSPolygonize_full_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                          GEOSGeometry** cuts, GEOSGeometry** dangles, GEOSGeometry** invalid)
    {
        using geos::operation::polygonize::Polygonizer;

        return execute(extHandle, [&]() {
            // Polygonize
            Polygonizer plgnzr;
            const Geometry* geom = to_cpp(g);
            const int srid = geom->getSRID();
            for(std::size_t i = 0; i < geom->getNumGeometries(); ++i) {
                plgnzr.add(geom->getGeometryN(i));
            }

            const GeometryFactory* gf = geom->getFactory();

            if(cuts) {
                const std::vector<const SimpleCurve*>& lines = plgnzr.getCutEdges();
                std::vector<std::unique_ptr<Geometry>> linevec(lines.size());
                for(std::size_t i = 0, n = lines.size(); i < n; ++i) {
                    linevec[i] = lines[i]->clone();
                }

                auto cutsGeom = gf->createGeometryCollection(std::move(linevec));
                cutsGeom->setSRID(srid);
                *cuts = to_capi(cutsGeom.release());
            }

            if(dangles) {
                const std::vector<const SimpleCurve*>& lines = plgnzr.getDangles();
                std::vector<std::unique_ptr<Geometry>> linevec(lines.size());
                for(std::size_t i = 0, n = lines.size(); i < n; ++i) {
                    linevec[i] = lines[i]->clone();
                }

                auto danglesGeom = gf->createGeometryCollection(std::move(linevec));
                danglesGeom->setSRID(srid);
                *dangles = to_capi(danglesGeom.release());
            }

            if(invalid) {
                const std::vector<std::unique_ptr<Curve>>& lines = plgnzr.getInvalidRingLines();
                std::vector<std::unique_ptr<Geometry>> linevec(lines.size());
                for(std::size_t i = 0, n = lines.size(); i < n; ++i) {
                    linevec[i] = lines[i]->clone();
                }

                auto invalidGeom = gf->createGeometryCollection(std::move(linevec));
                invalidGeom->setSRID(srid);
                *invalid = to_capi(invalidGeom.release());
            }

            auto polys = plgnzr.getSurfaces();
            auto out = gf->createGeometryCollection(std::move(polys));
            out->setSRID(srid);
            return out.release();
        });
    }

    GEOSGeometry*
    GEOSLineMerge_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        using geos::operation::linemerge::LineMerger;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            LineMerger lmrgr;
            lmrgr.add(to_cpp(g));

            auto lines = lmrgr.getMergedCurves();

            auto out = gf->buildGeometry(std::move(lines));
            out->setSRID(to_cpp(g)->getSRID());

            return out.release();
        });
    }

    std::size_t*
    GEOSMinimumSpanningTree_r(GEOSContextHandle_t extHandle, const GEOSGeometry* const* geoms, unsigned int ngeoms)
    {
        using geos::operation::spanning::SpanningTree;
        using geos::geom::Curve;

        if (ngeoms == 0 || geoms == nullptr) {
            return nullptr;
        }

        return execute(extHandle, [&]() {
            std::vector<const Curve*> curvevec(ngeoms);
            for (unsigned int i = 0; i < ngeoms; ++i) {
                if (const Geometry* geom = to_cpp(geoms[i])) {
                    auto typeId = geom->getGeometryTypeId();
                    if (typeId == geos::geom::GEOS_LINESTRING ||
                        typeId == geos::geom::GEOS_CIRCULARSTRING ||
                        typeId == geos::geom::GEOS_COMPOUNDCURVE) {
                        curvevec[i] = static_cast<const Curve*>(geom);
                    }
                    else {
                        curvevec[i] = nullptr;
                    }
                }
                else {
                    curvevec[i] = nullptr;
                }
            }

            std::vector<std::size_t> result;
            SpanningTree::mst(curvevec, result);

            std::size_t* result_buf = static_cast<std::size_t*>(malloc(ngeoms * sizeof(std::size_t)));
            if (result_buf) {
                std::copy(result.begin(), result.end(), result_buf);
            }
            return result_buf;
        });
    }

    GEOSGeometry*
    GEOSLineMergeDirected_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        using geos::operation::linemerge::LineMerger;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            LineMerger lmrgr(true);
            lmrgr.add(to_cpp(g));

            auto lines = lmrgr.getMergedCurves();

            auto out = gf->buildGeometry(std::move(lines));
            out->setSRID(to_cpp(g)->getSRID());

            return out.release();
        });
    }

    GEOSGeometry*
    GEOSLineSubstring_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double start_fraction, double end_fraction)
    {
        using geos::linearref::LengthIndexedLine;

        return execute(extHandle, [&]() {
            if (start_fraction < 0 || end_fraction < 0) {
                throw IllegalArgumentException("start fraction must be >= 0");
            }
            if (start_fraction > 1 || end_fraction > 1) {
                throw IllegalArgumentException("end fraction must be <= 1");
            }

            const Geometry* geom = to_cpp(g);
            LengthIndexedLine lil(geom);

            auto length = geom->getLength();

            auto out = lil.extractLine(start_fraction * length, end_fraction * length);
            out->setSRID(geom->getSRID());

            return out.release();
        });
    }

    GEOSGeometry*
    GEOSReverse_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            auto g3 = to_cpp(g)->reverse();
            g3->setSRID(to_cpp(g)->getSRID());
            return g3.release();
        });
    }

    void*
    GEOSGeom_getUserData_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            return to_cpp(g)->getUserData();
        });
    }

    int
    GEOSGetSRID_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 0, [&]() {
            return to_cpp(g)->getSRID();
        });
    }

    const char* GEOSversion()
    {
        static char version[256];
        snprintf(version, 256, "%s", GEOS_CAPI_VERSION);
        return version;
    }

    const char* GEOSrevision()
    {
        static char rev[256];
        snprintf(rev, 256, "%s", GEOS_REVISION);
        return rev;
    }

    const char* GEOSjtsport()
    {
        return GEOS_JTS_PORT;
    }

    char
    GEOSHasZ_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g)->hasZ();
        });
    }

    char
    GEOSHasM_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(g)->hasM();
        });
    }

    int
    GEOS_getWKBOutputDims_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, -1, [&]() -> int {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            return handle->WKBOutputDims;
        });
    }

    int
    GEOS_setWKBOutputDims_r(GEOSContextHandle_t extHandle, int newdims)
    {
        return execute(extHandle, -1, [&]() {
            GEOSContextHandleInternal_t *handle = reinterpret_cast<GEOSContextHandleInternal_t *>(extHandle);

            if (newdims < 2 || newdims > 4) {
                handle->ERROR_MESSAGE("WKB output dimensions out of range 2..4");
            }

            const int olddims = handle->WKBOutputDims;
            handle->WKBOutputDims = static_cast<uint8_t>(newdims);

            return olddims;
        });
    }

    int
    GEOS_getWKBByteOrder_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, -1, [&]() {
            GEOSContextHandleInternal_t *handle = reinterpret_cast<GEOSContextHandleInternal_t *>(extHandle);
            return handle->WKBByteOrder;
        });
    }

    int
    GEOS_setWKBByteOrder_r(GEOSContextHandle_t extHandle, int byteOrder)
    {
        return execute(extHandle, -1, [&]() {
            GEOSContextHandleInternal_t *handle = reinterpret_cast<GEOSContextHandleInternal_t *>(extHandle);
            const int oldByteOrder = handle->WKBByteOrder;
            handle->WKBByteOrder = byteOrder;

            return oldByteOrder;
        });
    }


    GEOSCoordSequence*
    GEOSCoordSeq_create_r(GEOSContextHandle_t extHandle, unsigned int size, unsigned int dims)
    {
        return execute(extHandle, [&]() {
            return new CoordinateSequence(size, dims);
        });
    }

    GEOSCoordSequence*
    GEOSCoordSeq_createWithDimensions_r(GEOSContextHandle_t extHandle, unsigned int size, int hasZ, int hasM)
    {
        return execute(extHandle, [&]() {
            return new CoordinateSequence(size, hasZ, hasM);
        });
    }

    GEOSCoordSequence*
    GEOSCoordSeq_copyFromBuffer_r(GEOSContextHandle_t extHandle, const double* buf, unsigned int size, int hasZ, int hasM)
    {
        return execute(extHandle, [&]() {
            std::ptrdiff_t stride = 2 + hasZ + hasM;
            auto coords = geos::detail::make_unique<CoordinateSequence>(size, hasZ, hasM, false);
            if (hasZ) {
                if (hasM) {
                    // XYZM
                    assert(coords->getCoordinateType() == geos::geom::CoordinateType::XYZM);
                    std::memcpy(coords->data(), buf, size * sizeof(CoordinateXYZM));
                } else {
                    // XYZ
                    assert(coords->getCoordinateType() == geos::geom::CoordinateType::XYZ);
                    std::memcpy(coords->data(), buf, size * sizeof(Coordinate));
                }
            } else {
                if (hasM) {
                    // XYM
                    for (std::size_t i = 0; i < size; i++) {
                        coords->setAt(CoordinateXYM{ *buf, *(buf + 1), *(buf + 2)}, i);
                        buf += stride;
                    }
                } else {
                    // XY
                    for (std::size_t i = 0; i < size; i++) {
                        coords->setAt(Coordinate{ *buf, *(buf + 1) }, i);
                        buf += stride;
                    }
                }
            }

            return coords.release();
        });
    }

    GEOSCoordSequence*
    GEOSCoordSeq_copyFromArrays_r(GEOSContextHandle_t extHandle, const double* x, const double* y, const double* z, const double* m, unsigned int size)
    {
        return execute(extHandle, [&]() {
            bool hasZ = z != nullptr;
            bool hasM = m != nullptr;

            auto coords = geos::detail::make_unique<geos::geom::CoordinateSequence>(size, hasZ, hasM, false);

            CoordinateXYZM c;
            for (std::size_t i = 0; i < size; i++) {
                c.x = x[i];
                c.y = y[i];
                if (z) {
                    c.z = z[i];
                }
                if (m) {
                    c.m = m[i];
                }

                coords->setAt(c, i);
            }

            return coords.release();
        });
    }

    int
    GEOSCoordSeq_copyToArrays_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs,
                                double* x, double* y, double* z, double* m)
    {
        return execute(extHandle, 0, [&]() {
            CoordinateXYZM c;
            for (std::size_t i = 0; i < to_cpp(cs)->size(); i++) {
                to_cpp(cs)->getAt(i, c);
                x[i] = c.x;
                y[i] = c.y;
                if (z) {
                    z[i] = c.z;
                }
                if (m) {
                    m[i] = c.m;
                }
            }

            return 1;
        });
    }

    int
    GEOSCoordSeq_copyToBuffer_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs,
                                double* buf, int hasZ, int hasM)
    {
        using geos::geom::CoordinateType;

        return execute(extHandle, 0, [&]() {
            const CoordinateSequence* seq = to_cpp(cs);
            CoordinateType srcType = seq->getCoordinateType();
            CoordinateType dstType;
            std::size_t stride;
            if (hasZ) {
                if (hasM) {
                    dstType = CoordinateType::XYZM;
                    stride = 4;
                } else {
                    dstType = CoordinateType::XYZ;
                    stride = 3;
                }
            } else {
                if (hasM) {
                    dstType = CoordinateType::XYM;
                    stride = 3;
                } else {
                    dstType = CoordinateType::XY;
                    stride = 2;
                }
            }

            if (srcType == dstType) {
                std::memcpy(buf, seq->data(), seq->size() * stride * sizeof(double));
            } else {
                switch(dstType) {
                    case CoordinateType::XY: {
                        for (std::size_t i = 0; i < seq->size(); i++) {
                            CoordinateXY* c = reinterpret_cast<CoordinateXY*>(buf + i*stride);
                            seq->getAt(i, *c);
                        }
                        break;
                    }
                    case CoordinateType::XYZ: {
                        for (std::size_t i = 0; i < seq->size(); i++) {
                            Coordinate* c = reinterpret_cast<Coordinate*>(buf + i*stride);
                            seq->getAt(i, *c);
                        }
                        break;
                    }
                    case CoordinateType::XYM: {
                        for (std::size_t i = 0; i < seq->size(); i++) {
                            CoordinateXYM* c = reinterpret_cast<CoordinateXYM*>(buf + i*stride);
                            seq->getAt(i, *c);
                        }
                        break;
                    }
                    case CoordinateType::XYZM: {
                        for (std::size_t i = 0; i < seq->size(); i++) {
                            CoordinateXYZM* c = reinterpret_cast<CoordinateXYZM*>(buf + i*stride);
                            seq->getAt(i, *c);
                        }
                        break;
                    }
                }
            }

            return 1;
        });
    }

    char
    GEOSCoordSeq_hasZ_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(cs)->hasZ();
        });
    }

    char
    GEOSCoordSeq_hasM_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(cs)->hasM();
        });
    }

    int
    GEOSCoordSeq_setOrdinate_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs,
                               unsigned int idx, unsigned int dim, double val)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            to_cpp(cs)->setOrdinate(idx, dim, val);
            return 1;
        });
    }

    int
    GEOSCoordSeq_setX_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate_r(extHandle, s, idx, CoordinateSequence::X, val);
    }

    int
    GEOSCoordSeq_setY_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate_r(extHandle, s, idx, CoordinateSequence::Y, val);
    }

    int
    GEOSCoordSeq_setZ_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate_r(extHandle, s, idx, CoordinateSequence::Z, val);
    }

    int
    GEOSCoordSeq_setM_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* s, unsigned int idx, double val)
    {
        return GEOSCoordSeq_setOrdinate_r(extHandle, s, idx, CoordinateSequence::M, val);
    }

    int
    GEOSCoordSeq_setXY_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs, unsigned int idx, double x, double y)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            to_cpp(cs)->setAt(CoordinateXY{x, y}, idx);
            return 1;
        });
    }

    int
    GEOSCoordSeq_setXYZ_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs, unsigned int idx, double x, double y, double z)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            to_cpp(cs)->setAt(Coordinate{x, y, z}, idx);
            return 1;
        });
    }

    GEOSCoordSequence*
    GEOSCoordSeq_clone_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs)
    {
        return execute(extHandle, [&]() {
            return to_cpp(cs)->clone().release();
        });
    }

    int
    GEOSCoordSeq_getOrdinate_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs,
                               unsigned int idx, unsigned int dim, double* val)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            *val = to_cpp(cs)->getOrdinate(idx, dim);
            return 1;
        });
    }

    int
    GEOSCoordSeq_getX_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate_r(extHandle, s, idx, CoordinateSequence::X, val);
    }

    int
    GEOSCoordSeq_getY_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate_r(extHandle, s, idx, CoordinateSequence::Y, val);
    }

    int
    GEOSCoordSeq_getZ_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate_r(extHandle, s, idx, CoordinateSequence::Z, val);
    }

    int
    GEOSCoordSeq_getM_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* s, unsigned int idx, double* val)
    {
        return GEOSCoordSeq_getOrdinate_r(extHandle, s, idx, CoordinateSequence::M, val);
    }

    int
    GEOSCoordSeq_getXY_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs, unsigned int idx, double* x, double* y)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            auto& c = to_cpp(cs)->getAt<CoordinateXY>(idx);
            *x = c.x;
            *y = c.y;
            return 1;
        });
    }

    int
    GEOSCoordSeq_getXYZ_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs, unsigned int idx, double* x, double* y, double* z)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            auto& c = to_cpp(cs)->getAt(idx);
            *x = c.x;
            *y = c.y;
            *z = c.z;
            return 1;
        });
    }

    int
    GEOSCoordSeq_getSize_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs, unsigned int* size)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            const std::size_t sz = to_cpp(cs)->getSize();
            *size = static_cast<unsigned int>(sz);
            return 1;
        });
    }

    int
    GEOSCoordSeq_getDimensions_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs, unsigned int* dims)
    {
        return execute<NotInterruptible, NoProgress>(extHandle, 0, [&]() {
            const std::size_t dim = to_cpp(cs)->getDimension();
            *dims = static_cast<unsigned int>(dim);

            return 1;
        });
    }

    int
    GEOSCoordSeq_isCCW_r(GEOSContextHandle_t extHandle, const GEOSCoordSequence* cs, char* val)
    {
        return execute(extHandle, 0, [&]() {
            *val = geos::algorithm::Orientation::isCCW(to_cpp(cs));
            return 1;
        });
    }

    void
    GEOSCoordSeq_destroy_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* s)
    {
        return execute(extHandle, [&]() {
            delete to_cpp(s);
        });
    }

    const GEOSCoordSequence*
    GEOSGeom_getCoordSeq_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            const SimpleCurve* ls = dynamic_cast<const SimpleCurve*>(to_cpp(g));
            if(ls) {
                return ls->getCoordinatesRO();
            }

            const Point* p = dynamic_cast<const Point*>(to_cpp(g));
            if(p) {
                return p->getCoordinatesRO();
            }

            throw IllegalArgumentException("Geometry must be a Point or LineString");
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyPoint_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            return gf->createPoint().release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createPoint_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createPoint(std::unique_ptr<CoordinateSequence>(to_cpp(cs))).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createPointFromXY_r(GEOSContextHandle_t extHandle, double x, double y)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            CoordinateXY c(x, y);
            return gf->createPoint(c).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createLinearRing_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createLinearRing(std::unique_ptr<CoordinateSequence>(to_cpp(cs))).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyLineString_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createLineString().release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createLineString_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createLineString(std::unique_ptr<CoordinateSequence>(to_cpp(cs))).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyPolygon_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            return gf->createPolygon().release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createPolygon_r(GEOSContextHandle_t extHandle, GEOSGeometry* shell, GEOSGeometry** holes, unsigned int nholes)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            bool good_holes = true, good_shell = true;

            // Validate input before taking ownership
            for (std::size_t i = 0; i < nholes; i++) {
                if ((!holes) || (!dynamic_cast<LinearRing*>(to_cpp(holes[i])))) {
                    good_holes = false;
                    break;
                }
            }
            Geometry* shellGeom = to_cpp(shell);
            if (!dynamic_cast<LinearRing*>(shellGeom)) {
                good_shell = false;
            }

            // Contract for GEOSGeom_createPolygon is to take ownership of arguments
            // which implies freeing them on exception,
            // see https://trac.osgeo.org/geos/ticket/1111
            if (!(good_holes && good_shell)) {
                if (shellGeom) delete shellGeom;
                for (std::size_t i = 0; i < nholes; i++) {
                    if (holes && holes[i])
                        delete to_cpp(holes[i]);
                }
                if (!good_shell)
                    throw IllegalArgumentException("Shell is not a LinearRing");
                else
                    throw IllegalArgumentException("Hole is not a LinearRing");
            }

            std::unique_ptr<LinearRing> tmpshell(static_cast<LinearRing*>(shellGeom));
            if (nholes) {
                std::vector<std::unique_ptr<LinearRing>> tmpholes(nholes);
                for (size_t i = 0; i < nholes; i++) {
                    tmpholes[i].reset(static_cast<LinearRing*>(to_cpp(holes[i])));
                }

                return gf->createPolygon(std::move(tmpshell), std::move(tmpholes)).release();
            }

            return gf->createPolygon(std::move(tmpshell)).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createRectangle_r(GEOSContextHandle_t extHandle,
                            double xmin, double ymin,
                            double xmax, double ymax)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            Envelope env(xmin, xmax, ymin, ymax);
            return (gf->toGeometry(&env)).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createCircularString_r(GEOSContextHandle_t extHandle, GEOSCoordSequence* cs)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createCircularString(std::unique_ptr<CoordinateSequence>(to_cpp(cs))).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCircularString_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createCircularString(false, false).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createCompoundCurve_r(GEOSContextHandle_t extHandle, GEOSGeometry** geoms, unsigned int ngeoms)
    {
        return execute(extHandle, [&]() -> Geometry* {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            bool invalid_input = false;
            std::vector<std::unique_ptr<SimpleCurve>> geom_vec(ngeoms);
            for (std::size_t i = 0; i < ngeoms; i++) {
                Geometry* geom = to_cpp(geoms[i]);
                if (SimpleCurve* c = dynamic_cast<SimpleCurve*>(geom)) {
                    geom_vec[i].reset(c);
                } else {
                    delete geom;
                    invalid_input = true;
                }
            }

            if (invalid_input) {
                throw IllegalArgumentException("Input is not a SimpleCurve");
            }

            return gf->createCompoundCurve(std::move(geom_vec)).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createEmptyCompoundCurve_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;

            return gf->createCompoundCurve().release();
        });
    }

    GEOSGeometry*
    GEOSGeom_createCurvePolygon_r(GEOSContextHandle_t extHandle, GEOSGeometry* p_shell, GEOSGeometry** p_holes, unsigned int nholes)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            bool good_holes = true, good_shell = true;

            std::unique_ptr<Curve> shell;
            std::vector<std::unique_ptr<Curve>> holes(nholes);

            Geometry* shellGeom = to_cpp(p_shell);
            if (Curve* c = dynamic_cast<Curve*>(shellGeom)) {
                shell.reset(c);
            } else {
                good_shell = false;
                delete shellGeom;
            }

            for (std::size_t i = 0; i < nholes; i++) {
                Geometry* holeGeom = to_cpp(p_holes[i]);
                if (Curve* c = dynamic_cast<Curve*>(holeGeom)) {
                    holes[i].reset(c);
                } else {
                    good_shell = false;
                    delete holeGeom;
                }
            }

            if (good_shell && good_holes) {
                return gf->createCurvePolygon(std::move(shell), std::move(holes)).release();
            } else if (!good_shell) {
                throw IllegalArgumentException("Shell is not a Curve");
            } else {
                throw IllegalArgumentException("Hole is not a Curve");
            }
        });
    }


    GEOSGeometry*
    GEOSGeom_createEmptyCurvePolygon_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            return gf->createCurvePolygon(false, false).release();
        });
    }

    GEOSGeometry*
    GEOSGeom_clone_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            return to_cpp(g)->clone().release();
        });
    }

    GEOSGeometry*
    GEOSGeom_setPrecision_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                            double gridSize, int flags)
    {
        return execute(extHandle, [&]() {
            PrecisionModel newpm;
            if(gridSize != 0) {
                // Convert gridSize to scale factor
                double scale = 1.0 / std::abs(gridSize);
                newpm = PrecisionModel(scale);
            }

            const Geometry* geom = to_cpp(g);
            const PrecisionModel* pm = geom->getPrecisionModel();
            double cursize = pm->isFloating() ? 0 : 1.0 / pm->getScale();
            std::unique_ptr<Geometry> ret;
            GeometryFactory::Ptr gf =
                GeometryFactory::create(&newpm, geom->getSRID());
            if(gridSize != 0 && cursize != gridSize) {
                GeometryPrecisionReducer reducer(*gf);
                reducer.setChangePrecisionModel(true);
                reducer.setUseAreaReducer(!(flags & GEOS_PREC_NO_TOPO));
                reducer.setPointwise(flags & GEOS_PREC_NO_TOPO);
                reducer.setRemoveCollapsedComponents(!(flags & GEOS_PREC_KEEP_COLLAPSED));
                ret = reducer.reduce(*geom);
            }
            else {
                // No need or willing to snap, just change the factory
                ret = gf->createGeometry(geom);
            }
            return ret.release();
        });
    }

    double
    GEOSGeom_getPrecision_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, -1.0, [&]() {
            const PrecisionModel* pm = to_cpp(g)->getPrecisionModel();
            double cursize = pm->isFloating() ? 0 : 1.0 / pm->getScale();
            return cursize;
        });
    }

    GEOSGeometry*
    GEOSCurveToLine_r(GEOSContextHandle_t extHandle, const GEOSGeometry *g,
                      const GEOSCurveToLineParams* params)
    {
        return execute(extHandle, [&]() {
            return to_cpp(g)->getLinearized(*to_cpp(params)).release();
        });
    }

    int
    GEOSCurveToLineParams_setMaxStepDegrees_r(GEOSContextHandle_t extHandle, GEOSCurveToLineParams* params,
                                              double toleranceValue)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(params)->setMaxStepDegrees(toleranceValue);
            return 1;
        });
    }

    int
    GEOSCurveToLineParams_setMaxDeviation_r(GEOSContextHandle_t extHandle, GEOSCurveToLineParams* params,
                                            double toleranceValue)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(params)->setMaxDeviation(toleranceValue);
            return 1;
        });
    }

    GEOSGeometry*
    GEOSLineToCurve_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                      const GEOSLineToCurveParams* params)
    {
        return execute(extHandle, [&]() {
            return to_cpp(g)->getCurved(*to_cpp(params)).release();
        });
    }

    int
    GEOSLineToCurveParams_setMaxAngleDifferenceDegrees_r(GEOSContextHandle_t extHandle, GEOSLineToCurveParams* params, double tolerance)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(params)->setMaxAngleDifferenceDegrees(tolerance);
            return 1;
        });
    }

    int
    GEOSLineToCurveParams_setMaxStepDegrees_r(GEOSContextHandle_t extHandle, GEOSLineToCurveParams* params, double tolerance)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(params)->setMaxStepDegrees(tolerance);
            return 1;
        });
    }

    int
    GEOSLineToCurveParams_setRadiusTolerance_r(GEOSContextHandle_t extHandle, GEOSLineToCurveParams* params, double tolerance)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(params)->setRadiusTolerance(tolerance);
            return 1;
        });
    }

    int
    GEOSGeom_getDimensions_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 0, [&]() {
            return (int) to_cpp(g)->getDimension();
        });
    }

    int
    GEOSGeom_getCoordinateDimension_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, 0, [&]() {
            return (int)(to_cpp(g)->getCoordinateDimension());
        });
    }

    int
    GEOSGeom_getXMin_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* value)
    {
        return execute(extHandle, 0, [&]() {
            if(to_cpp(g)->isEmpty()) {
                return 0;
            }

            *value = to_cpp(g)->getEnvelopeInternal()->getMinX();
            return 1;
        });
    }

    int
    GEOSGeom_getXMax_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* value)
    {
        return execute(extHandle, 0, [&]() {
            if(to_cpp(g)->isEmpty()) {
                return 0;
            }

            *value = to_cpp(g)->getEnvelopeInternal()->getMaxX();
            return 1;
        });
    }

    int
    GEOSGeom_getYMin_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* value)
    {
        return execute(extHandle, 0, [&]() {
            if(to_cpp(g)->isEmpty()) {
                return 0;
            }

            *value = to_cpp(g)->getEnvelopeInternal()->getMinY();
            return 1;
        });
    }

    int
    GEOSGeom_getYMax_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* value)
    {
        return execute(extHandle, 0, [&]() {
            if(to_cpp(g)->isEmpty()) {
                return 0;
            }

            *value = to_cpp(g)->getEnvelopeInternal()->getMaxY();
            return 1;
        });
    }

    int
    GEOSGeom_getExtent_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double* xmin, double* ymin, double* xmax, double* ymax)
    {
        return execute(extHandle, 0, [&]() {
            if(to_cpp(g)->isEmpty()) {
                return 0;
            }
            const Envelope* extent = to_cpp(g)->getEnvelopeInternal();
            *xmin = extent->getMinX();
            *ymin = extent->getMinY();
            *xmax = extent->getMaxX();
            *ymax = extent->getMaxY();
            return 1;
        });
    }

    GEOSGeometry*
    GEOSSimplify_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double tolerance)
    {
        return execute(extHandle, [&]() {
            Geometry::Ptr g3(geos::simplify::DouglasPeuckerSimplifier::simplify(to_cpp(g1), tolerance));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSTopologyPreserveSimplify_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double tolerance)
    {
        return execute(extHandle, [&]() {
            Geometry::Ptr g3(geos::simplify::TopologyPreservingSimplifier::simplify(to_cpp(g1), tolerance));
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }


    /* WKT Reader */
    GEOSWKTReader*
    GEOSWKTReader_create_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t *handle = reinterpret_cast<GEOSContextHandleInternal_t *>(extHandle);
            return new WKTReader((GeometryFactory *) handle->geomFactory);
        });
    }

    void
    GEOSWKTReader_destroy_r(GEOSContextHandle_t extHandle, GEOSWKTReader* reader)
    {
        return execute(extHandle, [&]() {
            delete to_cpp(reader);
        });
    }

    void
    GEOSWKTReader_setFixStructure_r(GEOSContextHandle_t extHandle, GEOSWKTReader* reader, char doFix)
    {
        return execute(extHandle, [&]() {
            return to_cpp(reader)->setFixStructure(doFix);
        });
    }

    GEOSGeometry*
    GEOSWKTReader_read_r(GEOSContextHandle_t extHandle, GEOSWKTReader* reader, const char* wkt)
    {
        return execute(extHandle, [&]() {
            const std::string wktstring(wkt);
            return to_cpp(reader)->read(wktstring).release();
        });
    }

    /* WKT Writer */
    GEOSWKTWriter*
    GEOSWKTWriter_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::io::WKTWriter;

        return execute(extHandle, [&]() {
            return new WKTWriter();
        });
    }

    void
    GEOSWKTWriter_destroy_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* Writer)
    {
        execute(extHandle, [&]() {
            delete to_cpp(Writer);
        });
    }


    char*
    GEOSWKTWriter_write_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer, const GEOSGeometry* geom)
    {
        return execute(extHandle, [&]() {
            std::string sgeom(to_cpp(writer)->write(to_cpp(geom)));
            char* result = gstrdup(sgeom);
            return result;
        });
    }

    void
    GEOSWKTWriter_setTrim_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer, char trim)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setTrim(0 != trim);
        });
    }

    void
    GEOSWKTWriter_setRoundingPrecision_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer, int precision)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setRoundingPrecision(precision);
        });
    }

    void
    GEOSWKTWriter_setOutputDimension_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer, int dim)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setOutputDimension(static_cast<uint8_t>(dim));
        });
    }

    int
    GEOSWKTWriter_getOutputDimension_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer)
    {
        return execute(extHandle, -1, [&]() {
            return to_cpp(writer)->getOutputDimension();
        });
    }

    void
    GEOSWKTWriter_setOld3D_r(GEOSContextHandle_t extHandle, GEOSWKTWriter* writer, int useOld3D)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setOld3D(0 != useOld3D);
        });
    }

    /* WKB Reader */
    GEOSWKBReader*
    GEOSWKBReader_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::io::WKBReader;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            return new WKBReader(*(GeometryFactory*)handle->geomFactory);
        });
    }

    void
    GEOSWKBReader_destroy_r(GEOSContextHandle_t extHandle, GEOSWKBReader* reader)
    {
        execute(extHandle, [&]() {
            delete to_cpp(reader);
        });
    }

    void
    GEOSWKBReader_setFixStructure_r(GEOSContextHandle_t extHandle, GEOSWKBReader* reader, char doFix)
    {
        return execute(extHandle, [&]() {
            return to_cpp(reader)->setFixStructure(doFix);
        });
    }

    struct membuf : public std::streambuf {
        membuf(char* s, std::size_t n)
        {
            setg(s, s, s + n);
        }
    };

    GEOSGeometry*
    GEOSWKBReader_read_r(GEOSContextHandle_t extHandle, GEOSWKBReader* reader, const unsigned char* wkb, std::size_t size)
    {
        return execute(extHandle, [&]() {
            return to_cpp(reader)->read(wkb, size).release();
        });
    }

    GEOSGeometry*
    GEOSWKBReader_readHEX_r(GEOSContextHandle_t extHandle, GEOSWKBReader* reader, const unsigned char* hex, std::size_t size)
    {
        return execute(extHandle, [&]() {
            std::string_view hexstring(reinterpret_cast<const char*>(hex), size);

            return to_cpp(reader)->readHEX(hexstring).release();
        });
    }

    /* WKB Writer */
    GEOSWKBWriter*
    GEOSWKBWriter_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::io::WKBWriter;

        return execute(extHandle, [&]() {
            return new WKBWriter();
        });
    }

    void
    GEOSWKBWriter_destroy_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* Writer)
    {
        execute(extHandle, [&]() {
            delete to_cpp(Writer);
        });
    }


    /* The caller owns the result */
    unsigned char*
    GEOSWKBWriter_write_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, const GEOSGeometry* geom, std::size_t* size)
    {
        return execute(extHandle, [&]() {
            std::ostringstream os(std::ios_base::binary);
            to_cpp(writer)->write(*to_cpp(geom), os);

#if __cplusplus >= 202002L
            const std::string_view wkbstring = os.view();
#else
            const std::string& wkbstring = os.str();
#endif
            const std::size_t len = wkbstring.length();
            unsigned char* result = static_cast<unsigned char*>(malloc(len));
            if (result) {
                std::memcpy(result, wkbstring.data(), len);
                *size = len;
            }
            return result;
        });
    }

    /* The caller owns the result */
    unsigned char*
    GEOSWKBWriter_writeHEX_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, const GEOSGeometry* geom, std::size_t* size)
    {
        return execute(extHandle, [&]() {
            std::ostringstream os(std::ios_base::binary);
            to_cpp(writer)->writeHEX(*to_cpp(geom), os);
#if __cplusplus >= 202002L
            const std::string_view wkbstring = os.view();
#else
            const std::string& wkbstring = os.str();
#endif
            const std::size_t len = wkbstring.length();

            unsigned char* result = static_cast<unsigned char*>(malloc(len));
            if (result) {
                std::memcpy(result, wkbstring.data(), len);
                *size = len;
            }
            return result;
        });
    }

    int
    GEOSWKBWriter_getOutputDimension_r(GEOSContextHandle_t extHandle, const GEOSWKBWriter* writer)
    {
        return execute(extHandle, 0, [&]() {
            return to_cpp(writer)->getOutputDimension();
        });
    }

    void
    GEOSWKBWriter_setOutputDimension_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, int newDimension)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setOutputDimension(static_cast<uint8_t>(newDimension));
        });
    }

    int
    GEOSWKBWriter_getByteOrder_r(GEOSContextHandle_t extHandle, const GEOSWKBWriter* writer)
    {
        return execute(extHandle, 0, [&]() {
            return to_cpp(writer)->getByteOrder();
        });
    }

    void
    GEOSWKBWriter_setByteOrder_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, int newByteOrder)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setByteOrder(newByteOrder);
        });
    }

    char
    GEOSWKBWriter_getIncludeSRID_r(GEOSContextHandle_t extHandle, const GEOSWKBWriter* writer)
    {
        return execute(extHandle, 2, [&]{
            return to_cpp(writer)->getIncludeSRID();
        });
    }

    void
    GEOSWKBWriter_setIncludeSRID_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, const char newIncludeSRID)
    {
        execute(extHandle, [&]{
            to_cpp(writer)->setIncludeSRID(newIncludeSRID);
        });
    }

    int
    GEOSWKBWriter_getFlavor_r(GEOSContextHandle_t extHandle, const GEOSWKBWriter* writer)
    {
        return execute(extHandle, -1, [&]{
            return to_cpp(writer)->getFlavor();
        });
    }

    void
    GEOSWKBWriter_setFlavor_r(GEOSContextHandle_t extHandle, GEOSWKBWriter* writer, int flavor)
    {
        execute(extHandle, [&]{
            to_cpp(writer)->setFlavor(flavor);
        });
    }

    /* GeoJSON Reader */
    GEOSGeoJSONReader*
    GEOSGeoJSONReader_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::io::GeoJSONReader;

        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t *handle = reinterpret_cast<GEOSContextHandleInternal_t *>(extHandle);
            return new GeoJSONReader(*(GeometryFactory*)handle->geomFactory);
        });
    }

    void
    GEOSGeoJSONReader_destroy_r(GEOSContextHandle_t extHandle, GEOSGeoJSONReader* reader)
    {
        return execute(extHandle, [&]() {
            delete to_cpp(reader);
        });
    }

    GEOSGeometry*
    GEOSGeoJSONReader_readGeometry_r(GEOSContextHandle_t extHandle, GEOSGeoJSONReader* reader, const char* geojson)
    {
        return execute(extHandle, [&]() {
            const std::string geojsonstring(geojson);
            return to_cpp(reader)->read(geojsonstring).release();
        });
    }

    /* GeoJSON Writer */
    GEOSGeoJSONWriter*
    GEOSGeoJSONWriter_create_r(GEOSContextHandle_t extHandle)
    {
        using geos::io::GeoJSONWriter;

        return execute(extHandle, [&]() {
            return new GeoJSONWriter();
        });
    }

    void
    GEOSGeoJSONWriter_destroy_r(GEOSContextHandle_t extHandle, GEOSGeoJSONWriter* writer)
    {
        return execute(extHandle, [&]() {
            delete to_cpp(writer);
        });
    }

    char*
    GEOSGeoJSONWriter_writeGeometry_r(GEOSContextHandle_t extHandle, GEOSGeoJSONWriter* writer, const GEOSGeometry* g, int indent)
    {
        return execute(extHandle, [&]() {
            std::string geojson;
            if (indent >= 0) {
                geojson = to_cpp(writer)->writeFormatted(to_cpp(g), geos::io::GeoJSONType::GEOMETRY, indent);
            } else {
                geojson = to_cpp(writer)->write(to_cpp(g), geos::io::GeoJSONType::GEOMETRY);
            }
            char* result = gstrdup(geojson);
            return result;
        });
    }

    void
    GEOSGeoJSONWriter_setOutputDimension_r(GEOSContextHandle_t extHandle, GEOSGeoJSONWriter* writer, int dim)
    {
        execute(extHandle, [&]() {
            to_cpp(writer)->setOutputDimension(static_cast<uint8_t>(dim));
        });
    }

    int
    GEOSGeoJSONWriter_getOutputDimension_r(GEOSContextHandle_t extHandle, GEOSGeoJSONWriter* writer)
    {
        return execute(extHandle, -1, [&]() {
            return to_cpp(writer)->getOutputDimension();
        });
    }


//-----------------------------------------------------------------
// Prepared Geometry
//-----------------------------------------------------------------

    const GEOSPreparedGeometry*
    GEOSPrepare_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            return geos::geom::prep::PreparedGeometryFactory::prepare(to_cpp(g)).release();
        });
    }

    void
    GEOSPreparedGeom_destroy_r(GEOSContextHandle_t extHandle, const GEOSPreparedGeometry* a)
    {
        execute(extHandle, [&]() {
            delete to_cpp(a);
        });
    }

    char
    GEOSPreparedContains_r(GEOSContextHandle_t extHandle,
                           const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->contains(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedContainsXY_r(GEOSContextHandle_t extHandle,
                           const GEOSPreparedGeometry* pg, double x, double y)
    {
        extHandle->point2d->setXY(x, y);

        return GEOSPreparedContains_r(extHandle, pg, to_capi(extHandle->point2d.get()));
    }

    char
    GEOSPreparedContainsProperly_r(GEOSContextHandle_t extHandle,
                                   const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->containsProperly(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedCoveredBy_r(GEOSContextHandle_t extHandle,
                            const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->coveredBy(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedCovers_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->covers(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedCrosses_r(GEOSContextHandle_t extHandle,
                          const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->crosses(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedDisjoint_r(GEOSContextHandle_t extHandle,
                           const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->disjoint(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedIntersects_r(GEOSContextHandle_t extHandle,
                             const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->intersects(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedIntersectsXY_r(GEOSContextHandle_t extHandle,
                             const GEOSPreparedGeometry* pg, double x, double y)
    {
        extHandle->point2d->setXY(x, y);

        return GEOSPreparedIntersects_r(extHandle, pg, to_capi(extHandle->point2d.get()));
    }

    char
    GEOSPreparedOverlaps_r(GEOSContextHandle_t extHandle,
                           const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->overlaps(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedTouches_r(GEOSContextHandle_t extHandle,
                          const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->touches(convertToLineIfNeeded(extHandle, g));
        });
    }

    char
    GEOSPreparedWithin_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->within(convertToLineIfNeeded(extHandle, g));
        });
    }

    char *
    GEOSPreparedRelate_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() -> char * {
            return gstrdup(to_cpp(pg)->relate(convertToLineIfNeeded(extHandle, g))->toString());
        });
    }

    char
    GEOSPreparedRelatePattern_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg, const GEOSGeometry* g, const char* imPattern)
    {
        return execute(extHandle, 2, [&]() {
            return to_cpp(pg)->relate(convertToLineIfNeeded(extHandle, g), std::string(imPattern));
        });
    }

    GEOSCoordSequence*
    GEOSPreparedNearestPoints_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg, const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() -> geos::geom::CoordinateSequence* {
            const PreparedGeometry* prep = to_cpp(pg);
            const Geometry* geom = to_cpp(g);
            if (geom->hasCurvedComponents()) {
                geos::operation::distance::DistanceOp dop(prep->getGeometry(), *geom);
                return dop.nearestPoints().release();
            }
            return prep->nearestPoints(geom).release();
        });
    }

    int
    GEOSPreparedDistance_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg,
                         const GEOSGeometry* g, double* dist)
    {
        return execute(extHandle, 0, [&]() {
            const PreparedGeometry* prep = to_cpp(pg);
            const Geometry* geom = to_cpp(g);
            if (geom->hasCurvedComponents()) {
                *dist = prep->getGeometry().distance(geom);
            } else {
                *dist = prep->distance(geom);
            }
            return 1;
        });
    }

    char
    GEOSPreparedDistanceWithin_r(GEOSContextHandle_t extHandle,
                         const GEOSPreparedGeometry* pg,
                         const GEOSGeometry* g, double dist)
    {
        return execute(extHandle, 2, [&]() {
            const PreparedGeometry* prep = to_cpp(pg);
            const Geometry* geom = to_cpp(g);
            if (geom->hasCurvedComponents()) {
                return prep->getGeometry().isWithinDistance(geom, dist);
            }
            return prep->isWithinDistance(geom, dist);
        });
    }


//-----------------------------------------------------------------
// STRtree
//-----------------------------------------------------------------

    GEOSSTRtree*
    GEOSSTRtree_create_r(GEOSContextHandle_t extHandle,
                         std::size_t nodeCapacity)
    {
        return execute(extHandle, [&]() {
            return new geos::index::strtree::TemplateSTRtree<void*>(nodeCapacity);
        });
    }

    int
    GEOSSTRtree_build_r(GEOSContextHandle_t extHandle,
                        GEOSSTRtree* tree)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(tree)->build();
            return 1;
        });
    }

    void
    GEOSSTRtree_insert_r(GEOSContextHandle_t extHandle,
                         GEOSSTRtree* tree,
                         const GEOSGeometry* g,
                         void* item)
    {
        execute(extHandle, [&]() {
            to_cpp(tree)->insert(to_cpp(g)->getEnvelopeInternal(), item);
        });
    }

    void
    GEOSSTRtree_query_r(GEOSContextHandle_t extHandle,
                        GEOSSTRtree* tree,
                        const GEOSGeometry* g,
                        GEOSQueryCallback callback,
                        void* userdata)
    {
        execute(extHandle, [&]() {
            CAPI_ItemVisitor visitor(callback, userdata);
            to_cpp(tree)->query(to_cpp(g)->getEnvelopeInternal(), visitor);
        });
    }

    const GEOSGeometry*
    GEOSSTRtree_nearest_r(GEOSContextHandle_t extHandle,
                          GEOSSTRtree* tree,
                          const GEOSGeometry* geom)
    {
        return (const GEOSGeometry*) GEOSSTRtree_nearest_generic_r(extHandle, tree, geom, geom, nullptr, nullptr);
    }

    const void*
    GEOSSTRtree_nearest_generic_r(GEOSContextHandle_t extHandle,
                                  GEOSSTRtree* tree,
                                  const void* item,
                                  const GEOSGeometry* itemEnvelope,
                                  GEOSDistanceCallback distancefn,
                                  void* userdata)
    {
        struct CustomItemDistance {
            CustomItemDistance(GEOSDistanceCallback p_distancefn, void* p_userdata)
                : m_distancefn(p_distancefn), m_userdata(p_userdata) {}

            GEOSDistanceCallback m_distancefn;
            void* m_userdata;

            double operator()(const void* a, const void* b) const
            {
                double d;

                if(!m_distancefn(a, b, &d, m_userdata)) {
                    throw std::runtime_error(std::string("Failed to compute distance."));
                }

                return d;
            }
        };

        struct GeometryDistance {
            double operator()(void* a, void* b) const {
                return static_cast<const Geometry*>(a)->distance(static_cast<const Geometry*>(b));
            }
        };

        return execute(extHandle, [&]() {
            if(distancefn) {
                CustomItemDistance itemDistance(distancefn, userdata);
                return to_cpp(tree)->nearestNeighbour(*to_cpp(itemEnvelope)->getEnvelopeInternal(), (void*) item, itemDistance);
            }
            else {
                return to_cpp(tree)->nearestNeighbour<GeometryDistance>(*to_cpp(itemEnvelope)->getEnvelopeInternal(), (void*) item);
            }
        });
    }

    void
    GEOSSTRtree_iterate_r(GEOSContextHandle_t extHandle,
                          GEOSSTRtree* tree,
                          GEOSQueryCallback callback,
                          void* userdata)
    {
        return execute(extHandle, [&]() {
            CAPI_ItemVisitor visitor(callback, userdata);
            to_cpp(tree)->iterate(visitor);
        });
    }

    char
    GEOSSTRtree_remove_r(GEOSContextHandle_t extHandle,
                         GEOSSTRtree* tree,
                         const GEOSGeometry* g,
                         void* item) {
        return execute(extHandle, 2, [&]() {
            return to_cpp(tree)->remove(to_cpp(g)->getEnvelopeInternal(), item);
        });
    }

    void
    GEOSSTRtree_destroy_r(GEOSContextHandle_t extHandle,
                          GEOSSTRtree* tree)
    {
        return execute(extHandle, [&]() {
            delete to_cpp(tree);
        });
    }

    double
    GEOSProject_r(GEOSContextHandle_t extHandle,
                  const GEOSGeometry* g,
                  const GEOSGeometry* p)
    {
        return execute(extHandle, -1.0, [&]() {
            const Point* point = dynamic_cast<const Point*>(to_cpp(p));
            if(!point || point->isEmpty()) {
                throw IllegalArgumentException("third argument of GEOSProject_r must be non-empty Point");
            }
            const geos::geom::Coordinate inputPt(*to_cpp(p)->getCoordinate());
            const auto inputLine = convertToLineIfNeeded(extHandle, g);

            return geos::linearref::LengthIndexedLine(inputLine).project(inputPt);
        });
    }


    GEOSGeometry*
    GEOSInterpolate_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g, double d)
    {
        return execute(extHandle, [&]() {
            GEOSContextHandleInternal_t* handle = reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
            const GeometryFactory* gf = handle->geomFactory;
            const auto inputGeom = convertToLineIfNeeded(extHandle, g);

            geos::linearref::LengthIndexedLine lil(inputGeom);
            CoordinateXYZM coord = lil.extractPoint(d);

            std::unique_ptr<Point> point;

            const Geometry* geom = to_cpp(g);
            if (coord.isNull()) {
                point = gf->createPoint(geom->hasZ(), geom->hasM());
            } else {
                auto seq = std::make_unique<CoordinateSequence>(1, geom->hasZ(), geom->hasM());
                seq->setAt(coord, 0);
                point = gf->createPoint(std::move(seq));
            }

            point->setSRID(geom->getSRID());
            return point.release();
        });
    }


    double
    GEOSProjectNormalized_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                            const GEOSGeometry* p)
    {
        return execute(extHandle, -1, [&]() {
            const auto inputLine = convertToLineIfNeeded(extHandle, g);

            double length = inputLine->getLength();
            double distance = GEOSProject_r(extHandle, to_capi(inputLine.get()), p);

            if (distance == 0.0 && length == 0.0)
                return 0.0;

            /* Meaningless projection? error */
            if (distance < 0.0 || ! std::isfinite(distance) || length == 0.0) {
                return -1.0;
            } else {
                return distance / length;
            }
        });
    }


    GEOSGeometry*
    GEOSInterpolateNormalized_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g,
                                double d)
    {
        double length;
        if (GEOSLength_r(extHandle, g, &length) != 1) {
            return 0;
        }
        return GEOSInterpolate_r(extHandle, g, d * length);
    }

    GEOSGeometry*
    GEOSGeom_extractUniquePoints_r(GEOSContextHandle_t extHandle,
                                   const GEOSGeometry* g)
    {
        return execute(extHandle, [&]() {
            const Geometry* geom = to_cpp(g);
            /* 1: extract points */
            std::vector<const Coordinate*> coords;
            geos::util::UniqueCoordinateArrayFilter filter(coords);
            geom->apply_ro(&filter);

            /* 2: for each point, create a geometry and put into a vector */
            std::vector<std::unique_ptr<Geometry>> points;
            points.reserve(coords.size());
            const GeometryFactory* factory = geom->getFactory();
            for(std::vector<const Coordinate*>::iterator it = coords.begin(),
                    itE = coords.end();
                    it != itE; ++it) {
                auto point = factory->createPoint(*(*it));
                points.push_back(std::move(point));
            }

            /* 3: create a multipoint */
            auto out = factory->createMultiPoint(std::move(points));
            out->setSRID(geom->getSRID());
            return out.release();

        });
    }

    int GEOSOrientationIndex_r(GEOSContextHandle_t extHandle,
                               double Ax, double Ay, double Bx, double By, double Px, double Py)
    {
        return execute(extHandle, 2, [&]() {
            Coordinate A(Ax, Ay);
            Coordinate B(Bx, By);
            Coordinate P(Px, Py);
            return geos::algorithm::Orientation::index(A, B, P);
        });
    }

    GEOSGeometry*
    GEOSSharedPaths_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* g2)
    {
        using geos::operation::sharedpaths::SharedPathsOp;

        if(nullptr == extHandle) {
            return nullptr;
        }
        GEOSContextHandleInternal_t* handle =
            reinterpret_cast<GEOSContextHandleInternal_t*>(extHandle);
        if(handle->initialized == 0) {
            return nullptr;
        }

        SharedPathsOp::PathList forw, back;
        try {
            const auto inputGeom1 = convertToLineIfNeeded(handle, g1);
            const auto inputGeom2 = convertToLineIfNeeded(handle, g2);

            SharedPathsOp::sharedPathsOp(*inputGeom1, *inputGeom2, forw, back);
            // Result will be a MultiLineString of line segments.
            // Geometry::getCurved() will pass it through unmodified.
        }
        catch(const std::exception& e) {
            SharedPathsOp::clearEdges(forw);
            SharedPathsOp::clearEdges(back);
            handle->ERROR_MESSAGE("%s", e.what());
            return nullptr;
        }
        catch(...) {
            SharedPathsOp::clearEdges(forw);
            SharedPathsOp::clearEdges(back);
            handle->ERROR_MESSAGE("Unknown exception thrown");
            return nullptr;
        }

        // Now forw and back have the geoms we want to use to construct
        // our output GeometryCollections...

        const Geometry* geom1 = to_cpp(g1);
        const GeometryFactory* factory = geom1->getFactory();
        std::size_t count;

        std::vector<std::unique_ptr<Geometry>> out1;
        count = forw.size();
        out1.reserve(count);
        for(std::size_t i = 0; i < count; ++i) {
            out1.emplace_back(forw[i]);
        }
        std::unique_ptr<Geometry> out1g(
            factory->createMultiLineString(std::move(out1))
        );

        std::vector<std::unique_ptr<Geometry>> out2;
        count = back.size();
        out2.reserve(count);
        for(std::size_t i = 0; i < count; ++i) {
            out2.emplace_back(back[i]);
        }
        std::unique_ptr<Geometry> out2g(
            factory->createMultiLineString(std::move(out2))
        );

        std::vector<std::unique_ptr<Geometry>> out;
        out.reserve(2);
        out.push_back(std::move(out1g));
        out.push_back(std::move(out2g));

        std::unique_ptr<Geometry> outg(
            factory->createGeometryCollection(std::move(out))
        );

        outg->setSRID(geom1->getSRID());
        return to_capi(outg.release());
    }

    GEOSGeometry*
    GEOSSnap_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1,
               const GEOSGeometry* g2, double tolerance)
    {
        return execute(extHandle, [&]() {
            geos::operation::overlay::snap::GeometrySnapper snapper(*to_cpp(g1));
            std::unique_ptr<Geometry> ret = snapper.snapTo(*to_cpp(g2), tolerance);
            ret->setSRID(to_cpp(g1)->getSRID());
            return ret.release();
        });
    }

    GEOSBufferParams*
    GEOSBufferParams_create_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            return new BufferParameters();
        });
    }

    void
    GEOSBufferParams_destroy_r(GEOSContextHandle_t extHandle, GEOSBufferParams* p)
    {
        (void)extHandle;
        delete to_cpp(p);
    }

    int
    GEOSBufferParams_setEndCapStyle_r(GEOSContextHandle_t extHandle,
                                      GEOSBufferParams* p, int style)
    {
        return execute(extHandle, 0, [&]() {
            if(style > BufferParameters::CAP_SQUARE) {
                throw IllegalArgumentException("Invalid buffer endCap style");
            }
            to_cpp(p)->setEndCapStyle(static_cast<BufferParameters::EndCapStyle>(style));
            return 1;
        });
    }

    int
    GEOSBufferParams_setJoinStyle_r(GEOSContextHandle_t extHandle,
                                    GEOSBufferParams* p, int style)
    {
        return execute(extHandle, 0, [&]() {
            if(style > BufferParameters::JOIN_BEVEL) {
                throw IllegalArgumentException("Invalid buffer join style");
            }
            to_cpp(p)->setJoinStyle(static_cast<BufferParameters::JoinStyle>(style));

            return 1;
        });
    }

    int
    GEOSBufferParams_setMitreLimit_r(GEOSContextHandle_t extHandle,
                                     GEOSBufferParams* p, double limit)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(p)->setMitreLimit(limit);
            return 1;
        });
    }

    int
    GEOSBufferParams_setQuadrantSegments_r(GEOSContextHandle_t extHandle,
                                           GEOSBufferParams* p, int segs)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(p)->setQuadrantSegments(segs);
            return 1;
        });
    }

    int
    GEOSBufferParams_setSingleSided_r(GEOSContextHandle_t extHandle,
                                      GEOSBufferParams* p, int ss)
    {
        return execute(extHandle, 0, [&]() {
            to_cpp(p)->setSingleSided((ss != 0));
            return 1;
        });
    }

    GEOSGeometry*
    GEOSBufferWithParams_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSBufferParams* bp, double width)
    {
        using geos::operation::buffer::BufferOp;

        return execute(extHandle, [&]() {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            BufferOp op(inputGeom, *to_cpp(bp));
            std::unique_ptr<Geometry> g3 = op.getResultGeometry(width);
            g3->setSRID(to_cpp(g1)->getSRID());
            return g3.release();
        });
    }

    GEOSGeometry*
    GEOSDelaunayTriangulation_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, double tolerance, int onlyEdges)
    {
        using geos::triangulate::DelaunayTriangulationBuilder;

        return execute(extHandle, [&]() -> Geometry* {
            const Geometry* geom = to_cpp(g1);
            DelaunayTriangulationBuilder builder;
            builder.setTolerance(tolerance);
            builder.setSites(*geom);

            if(onlyEdges) {
                Geometry* out = builder.getEdges(*geom->getFactory()).release();
                out->setSRID(geom->getSRID());
                return out;
            }
            else {
                Geometry* out = builder.getTriangles(*geom->getFactory()).release();
                out->setSRID(geom->getSRID());
                return out;
            }
        });
    }

    GEOSGeometry*
    GEOSConstrainedDelaunayTriangulation_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1)
    {
        using geos::triangulate::polygon::ConstrainedDelaunayTriangulator;

        return execute(extHandle, [&]() -> Geometry* {
            const auto inputGeom = convertToLineIfNeeded(extHandle, g1);

            return ConstrainedDelaunayTriangulator::triangulate(inputGeom).release();
        });
    }

    GEOSGeometry*
    GEOSVoronoiDiagram_r(GEOSContextHandle_t extHandle, const GEOSGeometry* g1, const GEOSGeometry* env, double tolerance,
                         int flags)
    {
        using geos::triangulate::VoronoiDiagramBuilder;

        return execute(extHandle, [&]() -> Geometry* {
            const Geometry* geom = to_cpp(g1);
            VoronoiDiagramBuilder builder;
            builder.setSites(*geom);
            builder.setTolerance(tolerance);
            builder.setOrdered(flags & GEOS_VORONOI_PRESERVE_ORDER);
            std::unique_ptr<Geometry> out;
            if(env) {
                builder.setClipEnvelope(to_cpp(env)->getEnvelopeInternal());
            }
            if(flags & GEOS_VORONOI_ONLY_EDGES) {
                out = builder.getDiagramEdges(*geom->getFactory());
            }
            else {
                out = builder.getDiagram(*geom->getFactory());
            }

            out->setSRID(geom->getSRID());
            return out.release();
        });
    }

    int
    GEOSSegmentIntersection_r(GEOSContextHandle_t extHandle,
                              double ax0, double ay0, double ax1, double ay1,
                              double bx0, double by0, double bx1, double by1,
                              double* cx, double* cy)
    {
        return execute(extHandle, 0, [&]() {
            geos::geom::LineSegment a(ax0, ay0, ax1, ay1);
            geos::geom::LineSegment b(bx0, by0, bx1, by1);
            geos::geom::Coordinate isect = a.intersection(b);

            if(isect.isNull()) {
                return -1;
            }

            *cx = isect.x;
            *cy = isect.y;

            return 1;
        });
    }

    int
    GEOSCoverageIsValid_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* input,
        double gapWidth,
        GEOSGeometry** invalidEdges)
    {
        using geos::coverage::CoverageValidator;

        return execute(extHandle, 2, [&]() {
            const auto linearized = convertToLineIfNeeded(extHandle, input);

            const GeometryCollection* col = dynamic_cast<const GeometryCollection*>(linearized.get());
            if (!col)
                throw geos::util::IllegalArgumentException("input is not a collection");

            // Initialize to nullptr
            if (invalidEdges) *invalidEdges = nullptr;

            std::vector<const Geometry*> coverage;
            for (const auto& g : *col) {
                coverage.push_back(g.get());
            }

            CoverageValidator cov(coverage);
            cov.setGapWidth(gapWidth);
            std::vector<std::unique_ptr<Geometry>> invalid = cov.validate();
            bool hasInvalid = CoverageValidator::hasInvalidResult(invalid);

            if (invalidEdges) {
                const GeometryFactory* gf = to_cpp(input)->getFactory();
                for (auto& g : invalid) {
                    // Replace nullptr with 'MULTILINESTRING EMPTY'
                    if (g == nullptr) {
                        auto empty = gf->createEmpty(1);
                        g.reset(empty.release());
                    }
                }
                auto r = gf->createGeometryCollection(std::move(invalid));
                *invalidEdges = to_capi(r.release());
            }

            return hasInvalid ? 0 : 1;
        });
    }

    GEOSGeometry*
    GEOSCoverageSimplifyVW_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* input,
        double tolerance,
        int preserveBoundary) {

        using geos::coverage::CoverageSimplifier;

        return convertCurvesAndExecute<Interruptible, ReportsProgress>(extHandle, input, [&](const Geometry* linearized) -> std::unique_ptr<Geometry> {
            const GeometryCollection* col = dynamic_cast<const GeometryCollection*>(linearized);
            if (!col)
                return nullptr;

            std::vector<const Geometry*> coverage;
            for (const auto& g : *col) {
                coverage.push_back(g.get());
            }
            CoverageSimplifier cov(coverage);
            std::vector<std::unique_ptr<Geometry>> simple;
            if (preserveBoundary == 1) {
                simple = cov.simplifyInner(tolerance, &extHandle->progressFunction);
            }
            else if (preserveBoundary == 0) {
                simple = cov.simplify(tolerance, &extHandle->progressFunction);
            }
            else return nullptr;

            const GeometryFactory* gf = to_cpp(input)->getFactory();
            return gf->createGeometryCollection(std::move(simple));
        });
    }


/************************************************************************
 * Coverage Cleaner
 */

    GEOSCoverageCleanParams*
    GEOSCoverageCleanParams_create_r(GEOSContextHandle_t extHandle)
    {
        return execute(extHandle, [&]() {
            GEOSCoverageCleanParams* p = new GEOSCoverageCleanParams();
            p->overlapMergeStrategy = geos::coverage::CoverageCleaner::MERGE_LONGEST_BORDER;
            p->snappingDistance = -1.0;
            p->gapMaximumWidth = 0.0;
            return p;
        });
    }

    void
    GEOSCoverageCleanParams_destroy_r(GEOSContextHandle_t extHandle,
        GEOSCoverageCleanParams* params)
    {
        (void)extHandle;
        delete params;
    }

    int
    GEOSCoverageCleanParams_setSnappingDistance_r(GEOSContextHandle_t extHandle,
        GEOSCoverageCleanParams* params, double snappingDistance)
    {
        return execute(extHandle, 0, [&]() {
            params->snappingDistance = snappingDistance;
            return 1;
        });
    }

    int
    GEOSCoverageCleanParams_setGapMaximumWidth_r(GEOSContextHandle_t extHandle,
        GEOSCoverageCleanParams* params, double gapMaximumWidth)
    {
        return execute(extHandle, 0, [&]() {
            params->gapMaximumWidth = gapMaximumWidth;
            return 1;
        });
    }

    int
    GEOSCoverageCleanParams_setOverlapMergeStrategy_r(GEOSContextHandle_t extHandle,
        GEOSCoverageCleanParams* params, int overlapMergeStrategy)
    {
        return execute(extHandle, 0, [&]() {
            if (   overlapMergeStrategy != geos::coverage::CoverageCleaner::MERGE_LONGEST_BORDER
                && overlapMergeStrategy != geos::coverage::CoverageCleaner::MERGE_MAX_AREA
                && overlapMergeStrategy != geos::coverage::CoverageCleaner::MERGE_MIN_AREA
                && overlapMergeStrategy != geos::coverage::CoverageCleaner::MERGE_MIN_INDEX)
            {
                extHandle->ERROR_MESSAGE("GEOSCoverageCleanParams_setOverlapMergeStrategy: Invalid overlapMergeStrategy");
                return 0;
            }
            params->overlapMergeStrategy = overlapMergeStrategy;
            return 1;
        });
    }

    GEOSGeometry *
    GEOSCoverageCleanWithParams_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* input,
        const GEOSCoverageCleanParams* params)
    {
        using geos::coverage::CoverageCleaner;

        return convertCurvesAndExecute(extHandle, input, [params](const Geometry* linearized) -> std::unique_ptr<Geometry> {
            const GeometryCollection* col = dynamic_cast<const GeometryCollection*>(linearized);
            if (!col)
                return nullptr;

            std::vector<const Geometry*> coverage;
            for (const auto& g : *col) {
                coverage.push_back(g.get());
            }
            geos::coverage::CoverageCleaner c(coverage);
            if (params) {
                c.setSnappingDistance(params->snappingDistance);
                c.setGapMaximumWidth(params->gapMaximumWidth);
                c.setOverlapMergeStrategy(params->overlapMergeStrategy);
            }
            c.clean();

            auto cleanCov = c.getResult();
            const GeometryFactory* gf = linearized->getFactory();
            return gf->createGeometryCollection(std::move(cleanCov));
        });
    }

    GEOSGeometry *
    GEOSCoverageClean_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* input)
    {
        return GEOSCoverageCleanWithParams_r(extHandle, input, nullptr);
    }

    GEOSGeometry *
    GEOSCoverageEdges_r(GEOSContextHandle_t extHandle,
        const GEOSGeometry* input,
        int edgetype)
    {
        using geos::coverage::CoverageEdges;

        return execute(extHandle, [&]() -> Geometry* {
            return CoverageEdges::GetEdges(to_cpp(input), edgetype).release();
        });
    }

} /* extern "C" */
