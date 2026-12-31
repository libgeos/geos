/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2020 Paul Ramsey <pramsey@cleverelephant.ca>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 *********************************************************************/

#include <geos/noding/snapround/HotPixelIndex.h>
#include <geos/index/kdtree/KdTree.h>
#include <geos/index/ItemVisitor.h>
#include <geos/geom/CoordinateSequence.h>

#include <numeric>
#include <random>
#include <algorithm> // for std::min and std::max
#include <cassert>
#include <memory>

using namespace geos::algorithm;
using namespace geos::geom;
using geos::index::kdtree::KdTree;
using geos::index::ItemVisitor;

namespace geos {
namespace noding { // geos.noding
namespace snapround { // geos.noding.snapround

/*public*/
HotPixelIndex::HotPixelIndex(const PrecisionModel* p_pm)
    :
    pm(p_pm),
    scaleFactor(p_pm->getScale()),
    index(new KdTree())
{
}


/*public*/
HotPixel*
HotPixelIndex::addRounded(const CoordinateXYZM& pRound)
{
    HotPixel* hp = find(pRound);

    /**
     * Hot Pixels which are added more than once
     * must have more than one vertex in them
     * and thus must be nodes.
     */

    if (hp != nullptr) {
        hp->setToNode();
        return hp;
    }
    /**
     * A pixel containing the point was not found, so create a new one.
     * It is initially set to NOT be a node
     * (but may become one later on).
     */

    // Store the HotPixel in a std::deque to avoid individually
    // allocating a pile of HotPixels on the heap and to
    // get them freed automatically as the std::deque
    // goes away when this HotPixelIndex is deleted.
    hotPixelQue.emplace_back(pRound, scaleFactor);

    // Pick up a pointer to the most recently added
    // HotPixel.
    hp = &(hotPixelQue.back());

    index->insert(hp->getCoordinate(), hp);
    return hp;
}

// Break up spatially ordered input to avoid an unbalanced KdTree.
// Use the same insertion order on every platform: the first point in a
// pixel supplies its Z and M, and std::shuffle varies by standard library.
static std::vector<std::size_t>
shuffledIndices(std::size_t size)
{
    std::vector<std::size_t> indices(size);
    std::iota(indices.begin(), indices.end(), std::size_t{0});

    std::mt19937_64 engine;
    for (std::size_t i = size; i > 1; --i) {
        // Reject the incomplete final interval before reducing modulo i.
        const auto limit = engine.max() - engine.max() % i;
        auto draw = engine();
        while (draw >= limit) {
            draw = engine();
        }
        std::swap(indices[i - 1], indices[draw % i]);
    }
    return indices;
}

/*public*/
void
HotPixelIndex::add(const CoordinateSequence *pts)
{
    const auto idxs = shuffledIndices(pts->size());

    switch(pts->getCoordinateType()){
        case CoordinateType::XY:    for (auto i : idxs) { add(CoordinateXYZM(pts->getAt<CoordinateXY>(i)));   } break;
        case CoordinateType::XYZ:   for (auto i : idxs) { add(pts->getAt<Coordinate>(i));     } break;
        case CoordinateType::XYM:   for (auto i : idxs) { add(CoordinateXYZM(pts->getAt<CoordinateXYM>(i)));  } break;
        case CoordinateType::XYZM:  for (auto i : idxs) { add(pts->getAt<CoordinateXYZM>(i)); } break;
    }
}

/*public*/
void
HotPixelIndex::add(const std::vector<geom::Coordinate>& pts)
{
    for (auto i : shuffledIndices(pts.size())) {
        add(pts[i]);
    }
}

/*public*/
void
HotPixelIndex::addNodes(const CoordinateSequence* pts)
{
    pts->forEach([this](const auto& coord) -> void {
        HotPixel* hp = this->add(coord);
        hp->setToNode();
    });
}

/*public*/
void
HotPixelIndex::addNodes(const std::vector<geom::Coordinate>& pts)
{
    for (auto pt: pts) {
        HotPixel* hp = add(pt);
        hp->setToNode();
    }
}

/*private*/
HotPixel*
HotPixelIndex::find(const geom::Coordinate& pixelPt)
{
    index::kdtree::KdNode *kdNode = index->query(pixelPt);
    if (kdNode == nullptr) {
        return nullptr;
    }
    return (HotPixel*)(kdNode->getData());
}


/*public*/
void
HotPixelIndex::query(const CoordinateXY& p0, const CoordinateXY& p1, index::kdtree::KdNodeVisitor& visitor)
{
    Envelope queryEnv(p0, p1);
    queryEnv.expandBy(1.0 / scaleFactor);
    index->query(queryEnv, visitor);
}


} // namespace geos.noding.snapround
} // namespace geos.noding
} // namespace geos



