/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <benchmark/benchmark.h>

#include <BenchmarkUtils.h>
#include <geos/constants.h>
#include <geos/geom/Coordinate.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/LineString.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/MultiLineString.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/Polygon.h>
#include <geos/simplify/DouglasPeuckerSimplifier.h>
#include <geos/simplify/TopologyPreservingSimplifier.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <memory>
#include <random>
#include <vector>

using geos::MATH_PI;
using geos::geom::CoordinateSequence;
using geos::geom::CoordinateXY;
using geos::geom::Geometry;
using geos::geom::GeometryFactory;
using geos::geom::LineString;
using geos::geom::LinearRing;
using geos::geom::Polygon;
using geos::simplify::DouglasPeuckerSimplifier;
using geos::simplify::TopologyPreservingSimplifier;

namespace {

// A simplification tolerance for contours, in metres. Every input is generated
// in metres and simplified at this tolerance times its scale.
constexpr double TOLERANCE = 0.113;

// Inputs are generated in metres around the origin, then scaled and shifted.
struct Placement {
    double scale;
    double x0;
    double y0;

    CoordinateXY place(double x, double y) const
    {
        return CoordinateXY(x0 + scale * x, y0 + scale * y);
    }
};

// Offsets as large as UTM coordinates.
const Placement METRES{1.0, 500000.0, 5000000.0};

// About one metre in degrees of latitude, at a longitude and latitude in the
// range of real data.
const Placement DEGREES{0.000009, -93.5, 46.0};

using Path = std::vector<CoordinateXY>;

// A closed line around a circle of radius r, shaped like a contour: the radius
// wanders by 8 waves 2 to 40 m long with a combined RMS of 0.18 m, plus 0.01 m
// of noise, and vertex steps are log-normal around 0.45 m. Each wave has a
// whole number of cycles around the circle, so the line closes smoothly.
Path createContourRing(double r, std::mt19937& rng)
{
    const double circumference = 2 * MATH_PI * r;
    std::uniform_real_distribution<> unit(0, 1);
    std::uniform_real_distribution<> noise(-0.01, 0.01);
    std::lognormal_distribution<> step(std::log(0.45), 0.3);

    constexpr int nWaves = 8;
    // A sum of n unit sinusoids with independent phases has an RMS of sqrt(n / 2).
    const double amplitude = 0.18 / std::sqrt(nWaves / 2.0);
    double k[nWaves];
    double phase[nWaves];
    for (int i = 0; i < nWaves; i++) {
        double wavelength = 2.0 * std::pow(20.0, unit(rng));
        double cycles = std::max(1.0, std::round(circumference / wavelength));
        k[i] = 2 * MATH_PI * cycles / circumference;
        phase[i] = 2 * MATH_PI * unit(rng);
    }

    double start = 2 * MATH_PI * unit(rng);
    Path ring;
    for (double t = 0; t < circumference; t += step(rng)) {
        double offset = noise(rng);
        for (int i = 0; i < nWaves; i++) {
            offset += amplitude * std::sin(k[i] * t + phase[i]);
        }
        double a = start + t / r;
        ring.emplace_back((r + offset) * std::cos(a), (r + offset) * std::sin(a));
    }
    ring.push_back(ring.front());
    return ring;
}

// Thins a path by Douglas-Peucker, as contour production does, so vertices are
// sparse where a line runs straight.
Path thin(const Path& path, double tolerance)
{
    const auto& gfact = *GeometryFactory::getDefaultInstance();
    auto seq = std::make_unique<CoordinateSequence>(CoordinateSequence::XY(0));
    for (const auto& c : path) {
        seq->add(c);
    }
    auto thinned = DouglasPeuckerSimplifier::simplify(gfact.createLineString(std::move(seq)).get(), tolerance);
    auto coords = thinned->getCoordinates();
    Path result;
    for (std::size_t i = 0; i < coords->size(); i++) {
        result.push_back(coords->getAt<CoordinateXY>(i));
    }
    return result;
}

// Cuts a path into up to `split` pieces of about equal vertex count. Neighbouring
// pieces share an endpoint, so the collection stays noded.
std::vector<std::unique_ptr<LineString>> createPieces(const Path& path, std::size_t split, const Placement& at)
{
    const auto& gfact = *GeometryFactory::getDefaultInstance();
    std::size_t nSegs = path.size() - 1;
    std::size_t nPieces = std::min(split, nSegs);
    std::vector<std::unique_ptr<LineString>> pieces;
    for (std::size_t j = 0; j < nPieces; j++) {
        std::size_t from = nSegs * j / nPieces;
        std::size_t to = nSegs * (j + 1) / nPieces;
        auto seq = std::make_unique<CoordinateSequence>(CoordinateSequence::XY(0));
        for (std::size_t i = from; i <= to; i++) {
            seq->add(at.place(path[i].x, path[i].y));
        }
        pieces.push_back(gfact.createLineString(std::move(seq)));
    }
    return pieces;
}

// Nested closed lines 1.5 m apart, shaped like contours and each cut into
// `split` pieces, so the component count grows while the vertex count stays
// fixed. Thinned at 0.018 m and left whole, the lines keep about 39 percent of
// their vertices at TOLERANCE, close to the 38 percent published contours keep;
// pieces keep more, since every piece keeps its endpoints. The lines never
// cross: the radial offset is at most 0.73 m, under half the spacing.
std::unique_ptr<Geometry>
createContours(std::size_t nLines, std::size_t split, const Placement& at)
{
    std::mt19937 rng(1);
    std::vector<std::unique_ptr<LineString>> lines;
    for (std::size_t i = 0; i < nLines; i++) {
        Path ring = thin(createContourRing(50.0 + 1.5 * static_cast<double>(i), rng), 0.018);
        for (auto& piece : createPieces(ring, split, at)) {
            lines.push_back(std::move(piece));
        }
    }
    return GeometryFactory::getDefaultInstance()->createMultiLineString(std::move(lines));
}

// A circle of radius r with vertices about 1 m apart and 0.02 m of radial
// noise, starting at a random angle.
std::unique_ptr<LinearRing>
createNoisyRing(double r, std::mt19937& rng, const Placement& at)
{
    std::uniform_real_distribution<> unit(0, 1);
    std::uniform_real_distribution<> noise(-0.02, 0.02);
    auto n = std::max<std::size_t>(16, static_cast<std::size_t>(std::lround(2 * MATH_PI * r)));
    double start = 2 * MATH_PI * unit(rng);
    auto seq = std::make_unique<CoordinateSequence>(CoordinateSequence::XY(0));
    for (std::size_t i = 0; i < n; i++) {
        double a = start + 2 * MATH_PI * static_cast<double>(i) / static_cast<double>(n);
        double rr = r + noise(rng);
        seq->add(at.place(rr * std::cos(a), rr * std::sin(a)));
    }
    seq->closeRing();
    return GeometryFactory::getDefaultInstance()->createLinearRing(std::move(seq));
}

// Concentric polygons 0.4 m apart, each a shell with one hole and each inside
// the hole of the next, so rings nest as deep as valid polygons allow. A
// section's envelope meets the envelope of every ring enclosing it.
std::unique_ptr<Geometry>
createAnnuli(std::size_t nPolygons, const Placement& at)
{
    const auto& gfact = *GeometryFactory::getDefaultInstance();
    std::mt19937 rng(1);
    std::vector<std::unique_ptr<Polygon>> polygons;
    for (std::size_t i = 0; i < nPolygons; i++) {
        double r = 10.0 + 0.4 * static_cast<double>(i);
        auto shell = createNoisyRing(r, rng, at);
        std::vector<std::unique_ptr<LinearRing>> holes;
        holes.push_back(createNoisyRing(r - 0.2, rng, at));
        polygons.push_back(gfact.createPolygon(std::move(shell), std::move(holes)));
    }
    return gfact.createMultiPolygon(std::move(polygons));
}

void simplifyAll(benchmark::State& state, const Geometry& input, double tolerance)
{
    for (auto _ : state) {
        auto result = TopologyPreservingSimplifier::simplify(&input, tolerance);
    }
    state.counters["components"] = static_cast<double>(input.getNumGeometries());
    state.counters["vertices"] = static_cast<double>(input.getNumPoints());
}

}

static void BM_Contours(benchmark::State& state, const Placement& at)
{
    auto input = createContours(50, static_cast<std::size_t>(state.range(0)), at);
    simplifyAll(state, *input, TOLERANCE * at.scale);
}

static void BM_ConcentricAnnuli(benchmark::State& state)
{
    auto input = createAnnuli(static_cast<std::size_t>(state.range(0)), METRES);
    simplifyAll(state, *input, TOLERANCE);
}

static void BM_SmallPolygon(benchmark::State& state)
{
    auto input = geos::benchmark::createSineStar(METRES.place(0, 0), 20.0, 200);
    simplifyAll(state, *input, TOLERANCE);
}

// The argument is the number of pieces each of the 50 lines is cut into.
BENCHMARK_CAPTURE(BM_Contours, metres, METRES)->RangeMultiplier(4)->Range(1, 256)->Unit(benchmark::kMillisecond);
BENCHMARK_CAPTURE(BM_Contours, degrees, DEGREES)->RangeMultiplier(4)->Range(1, 256)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_ConcentricAnnuli)->Arg(100)->Arg(200)->Arg(400)->Unit(benchmark::kMillisecond);
BENCHMARK(BM_SmallPolygon)->Unit(benchmark::kMicrosecond);

BENCHMARK_MAIN();
