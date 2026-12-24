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

#include <geos/geom/Envelope.h>
#include <geos/geom/Geometry.h>
#include <geos/noding/SegmentString.h>
#include <geos/operation/relateng/EdgeSegmentIntersector.h>
#include <geos/operation/relateng/EdgeSetIntersector.h>
#include <geos/operation/relateng/EdgeSegmentOverlapAction.h>
#include <geos/index/chain/MonotoneChain.h>
#include <geos/index/chain/MonotoneChainBuilder.h>
#include <geos/util/Interrupt.h>


using geos::geom::Geometry;
using geos::geom::Envelope;
using geos::noding::SegmentString;
using geos::index::chain::MonotoneChain;
using geos::index::chain::MonotoneChainBuilder;


namespace geos {      // geos
namespace operation { // geos.operation
namespace relateng {  // geos.operation.relateng


/* private */
void
EdgeSetIntersector::addMonotoneChains(const SegmentString* segStr, const Envelope* envelope, std::vector<MonotoneChain>& chains)
{
    std::vector<MonotoneChain> segChains;
    MonotoneChainBuilder::getChains(segStr->getCoordinates().get(), const_cast<SegmentString*>(segStr), segChains);

    for (MonotoneChain& mc : segChains) {
        if (envelope == nullptr || envelope->intersects(mc.getEnvelope())) {
            chains.push_back(mc);
        }
    }
}

/* private static */
std::vector<MonotoneChain>
EdgeSetIntersector::createMonotoneChains(const std::vector<const SegmentString*>& segStrings,
    const Envelope* envelope)
{
    std::vector<MonotoneChain> chains;
    for (const SegmentString* ss : segStrings) {
        addMonotoneChains(ss, envelope, chains);
    }
    return chains;
}


/* private */
std::vector<const MonotoneChain *>
EdgeSetIntersector::extractChains(const std::vector<MonotoneChain> &chains, const Envelope* env)
{
    std::vector<const MonotoneChain*> chainsInEnv;
    for (const MonotoneChain& mc : chains) {
        if (env == nullptr || env->intersects(mc.getEnvelope())) {
            chainsInEnv.push_back(&mc);
        }
    }
    return chainsInEnv;
}

void
EdgeSetIntersector::process(std::vector<const SegmentString*>& edgesB, const Envelope* constraintEnv, EdgeSegmentIntersector& intersector)
{
    /**
     * It can happen that no chains from a geometry intersect the constraint envelope.
     * If so there is no interaction between the geometry edges,
     * and processing can be skipped.
     */
    auto chainsAExtract = extractChains(monoChainsA, constraintEnv);
    if (chainsAExtract.empty()) {
        return;
    }

    auto chainsB = createMonotoneChains(edgesB, constraintEnv);
    if (chainsB.empty()) {
        return;
    }

    std::vector<const MonotoneChain*> chainsBoth;
    chainsBoth.insert(chainsBoth.end(), chainsAExtract.begin(), chainsAExtract.end());
    for (const auto& chain : chainsB) {
        chainsBoth.push_back(&chain);
    }

    process(chainsBoth, intersector);
}


/* public */
void
EdgeSetIntersector::process(const std::vector<const MonotoneChain*>& monoChains, EdgeSegmentIntersector& intersector)
{
    TemplateSTRtree<const MonotoneChain*> index(10);
    for (const auto* mc : monoChains) {
        index.insert(mc->getEnvelope(), mc);
    }

    EdgeSegmentOverlapAction overlapAction(intersector);

    // Replaces JTS implementation that manually iterates on the
    // monoChains with the automatic queryPairs method in TemplateSTRTree
    index.queryPairs([this, &overlapAction, &intersector](const MonotoneChain* queryChain, const MonotoneChain* testChain) {

        if (overlapCounter++ % 100000 == 0)
            GEOS_CHECK_FOR_INTERRUPTS();

        testChain->computeOverlaps(queryChain, &overlapAction);

        return !intersector.isDone();
    });
}



} // namespace geos.operation.overlayng
} // namespace geos.operation
} // namespace geos


