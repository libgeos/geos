/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (c) 2024-2026 Martin Davis
 * Copyright (C) 2024 Paul Ramsey <pramsey@cleverelephant.ca>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#pragma once


#include <geos/index/strtree/TemplateSTRtree.h>
#include <geos/index/chain/MonotoneChain.h>
#include <geos/export.h>


// Forward declarations
namespace geos {
namespace geom {
    class Geometry;
    class Envelope;
}
namespace noding {
    class SegmentString;
}
namespace operation {
namespace relateng {
    class RelateSegmentString;
    class EdgeSegmentIntersector;
}
}
}

namespace geos {      // geos.
namespace operation { // geos.operation
namespace relateng { // geos.operation.relateng

/**
 * An edge intersector which extracts monotone chains from two geometries,
 * and intersects all segments they contain
 * (except pairs of identical segments from a single geometry).
 * In order to detect self-intersections,
 * segments are evaluated for intersection even if they are in the same geometry,
 *
 * The primary geometry chains are cached to allow them to be reused
 * for multiple intersection processes.
 * This improves performance for large primary geometries.
 */
class GEOS_DLL EdgeSetIntersector {
    using Envelope = geos::geom::Envelope;
    using Geometry = geos::geom::Geometry;
    template <typename ItemType>
    using TemplateSTRtree = geos::index::strtree::TemplateSTRtree<ItemType>;
    using MonotoneChain = geos::index::chain::MonotoneChain;
    using SegmentString = geos::noding::SegmentString;
    using EdgeSegmentIntersector = geos::operation::relateng::EdgeSegmentIntersector;

private:

    // Members
    std::vector<MonotoneChain> monoChainsA;
    std::size_t overlapCounter = 0;


    // Methods

    static std::size_t addMonotoneChains(const SegmentString* segStr,
        std::size_t chainId,
        const Envelope* env,
        std::vector<MonotoneChain>& chains);

    static std::vector<MonotoneChain> createMonotoneChains(std::vector<const SegmentString*>& edges) {
        return createMonotoneChains(edges, 0, nullptr);
    }

    static std::vector<MonotoneChain> createMonotoneChains(std::vector<const SegmentString*>& segStrings,
        std::size_t chainId,
        const Envelope* env);

    static std::vector<const MonotoneChain *> extractChains(const std::vector<MonotoneChain> &chains, const Envelope *env);

public:

    explicit EdgeSetIntersector(
        std::vector<const SegmentString*>& edgesA)
            : monoChainsA(createMonotoneChains(edgesA))
        {};

    /**
     * Intersects all the segments in the primary geometry
     * and the segments in a secondary geometry.
     * Segments are evaluated for intersection even if they are in the same geometry,
     * in order to detect self-intersections.
     *
     * @param edgesB the segment strings for the secondary geometry
     * @param constraintEnv the envelope of intersection between the two geometries, or null
     * @param intersector the segment intersector used to report intersections
     */
    void process(std::vector<const SegmentString*>& edgesB, const Envelope* constraintEnv, EdgeSegmentIntersector& intersector);

    void process(const std::vector<const MonotoneChain*>& monoChains, EdgeSegmentIntersector& intersector);


};

} // namespace geos.operation.relateng
} // namespace geos.operation
} // namespace geos

