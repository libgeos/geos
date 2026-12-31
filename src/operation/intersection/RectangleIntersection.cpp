/**********************************************************************
 *
 * GEOS - Geometry Engine Open Source
 * http://geos.osgeo.org
 *
 * Copyright (C) 2014 Mika Heiskanen <mika.heiskanen@fmi.fi>
 *
 * This is free software; you can redistribute and/or modify it under
 * the terms of the GNU Lesser General Public Licence as published
 * by the Free Software Foundation.
 * See the COPYING file for more information.
 *
 **********************************************************************/

#include <geos/algorithm/PointLocation.h>
#include <geos/algorithm/Orientation.h>
#include <geos/operation/intersection/RectangleIntersection.h>
#include <geos/operation/intersection/Rectangle.h>
#include <geos/operation/intersection/RectangleIntersectionBuilder.h>
#include <geos/operation/overlayng/ElevationModel.h>
#include <geos/operation/predicate/RectangleIntersects.h>
#include <geos/geom/GeometryFactory.h>
#include <geos/geom/CoordinateSequence.h>
#include <geos/geom/Polygon.h>
#include <geos/geom/MultiPolygon.h>
#include <geos/geom/Point.h>
#include <geos/geom/Geometry.h>
#include <geos/geom/LineString.h>
#include <geos/geom/LinearRing.h>
#include <geos/geom/Location.h>
#include <geos/math/DD.h>
#include <geos/util/IllegalArgumentException.h>
#include <geos/util/UnsupportedOperationException.h>
#include <geos/util.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <list>
#include <stdexcept>
#include <vector>

using geos::operation::intersection::Rectangle;
using geos::operation::intersection::RectangleIntersectionBuilder;
using geos::operation::overlayng::ElevationModel;
using namespace geos::geom;
using namespace geos::algorithm;
namespace geos {
namespace operation { // geos::operation
namespace intersection { // geos::operation::intersection

namespace {

/**
 * \brief Test if two coordinates are different
 */
inline bool
different(double x1, double y1, double x2, double y2)
{
    return !(x1 == x2 && y1 == y2);
}

/**
 * \brief Calculate a line intersection point
 *
 * Note:
 *   - Calling this with x1,y1 and x2,y2 swapped cuts the other end of the line
 *   - Calling this with x and y swapped cuts in y-direction instead
 *   - Calling with 1<->2 and x<->y swapped works too
 */
inline void
clip_one_edge(double& x1, double& y1, double& z1, double x2, double y2, double z2, double limit)
{
    if(x2 == limit) {
        y1 = y2;
        x1 = x2;
        z1 = z2;
    }

    if(x1 != x2) {
        double fraction = (limit - x1) / (x2 - x1);
        y1 += (y2 - y1) * fraction;
        z1 += (z2 - z1) * fraction;
        x1 = limit;
    }
}

/**
 * \brief Start point is outside, endpoint is definitely inside
 *
 * Note: Even though one might think using >= etc operators would produce
 *       the same result, that is not the case. We rely on the fact
 *       that nothing is clipped unless the point is truly outside the
 *       rectangle! Without this handling lines ending on the edges of
 *       the rectangle would be very difficult.
 */
void
clip_to_edges(double& x1, double& y1, double& z1,
              double x2, double y2, double z2,
              const Rectangle& rect)
{
    if(x1 < rect.xmin()) {
        clip_one_edge(x1, y1, z1, x2, y2, z2, rect.xmin());
    }
    else if(x1 > rect.xmax()) {
        clip_one_edge(x1, y1, z1, x2, y2, z2, rect.xmax());
    }

    if(y1 < rect.ymin()) {
        clip_one_edge(y1, x1, z1, y2, x2, z2, rect.ymin());
    }
    else if(y1 > rect.ymax()) {
        clip_one_edge(y1, x1, z1, y2, x2, z2, rect.ymax());
    }
}

/**
 * \brief Minimal exact unsigned integer (little-endian base 2^32) for certified
 *        orientation and correctly rounded linear interpolation.
 */
struct ExactUint {
    std::vector<uint32_t> d;

    void
    trim()
    {
        while(!d.empty() && d.back() == 0) {
            d.pop_back();
        }
    }

    bool
    isZero() const
    {
        return d.empty();
    }

    static ExactUint
    fromU64(uint64_t v)
    {
        ExactUint r;
        if(v != 0) {
            r.d.push_back(static_cast<uint32_t>(v));
            uint32_t hi = static_cast<uint32_t>(v >> 32);
            if(hi != 0) {
                r.d.push_back(hi);
            }
        }
        return r;
    }

    static int
    cmp(const ExactUint& a, const ExactUint& b)
    {
        if(a.d.size() != b.d.size()) {
            return a.d.size() < b.d.size() ? -1 : 1;
        }
        for(std::size_t i = a.d.size(); i-- > 0;) {
            if(a.d[i] != b.d[i]) {
                return a.d[i] < b.d[i] ? -1 : 1;
            }
        }
        return 0;
    }

    void
    shl(int bits)
    {
        if(isZero() || bits <= 0) {
            return;
        }
        const std::size_t wordShift = static_cast<std::size_t>(bits / 32);
        const int bitShift = bits % 32;
        if(bitShift == 0) {
            d.insert(d.begin(), wordShift, 0u);
            return;
        }
        std::vector<uint32_t> out(d.size() + wordShift + 1, 0u);
        uint32_t carry = 0;
        for(std::size_t i = 0; i < d.size(); ++i) {
            uint64_t v = (static_cast<uint64_t>(d[i]) << bitShift) | carry;
            out[i + wordShift] = static_cast<uint32_t>(v);
            carry = static_cast<uint32_t>(v >> 32);
        }
        out[d.size() + wordShift] = carry;
        d = std::move(out);
        trim();
    }

    void
    shr1()
    {
        uint32_t carry = 0;
        for(std::size_t i = d.size(); i-- > 0;) {
            uint32_t nextCarry = d[i] & 1u;
            d[i] = (d[i] >> 1) | (carry << 31);
            carry = nextCarry;
        }
        trim();
    }

    int
    bitLength() const
    {
        if(isZero()) {
            return 0;
        }
        uint32_t top = d.back();
        int bits = static_cast<int>((d.size() - 1) * 32);
        while(top != 0) {
            top >>= 1;
            ++bits;
        }
        return bits;
    }

    static ExactUint
    add(const ExactUint& a, const ExactUint& b)
    {
        const std::size_t n = std::max(a.d.size(), b.d.size());
        ExactUint r;
        r.d.resize(n, 0u);
        uint64_t carry = 0;
        for(std::size_t i = 0; i < n; ++i) {
            uint64_t av = i < a.d.size() ? a.d[i] : 0u;
            uint64_t bv = i < b.d.size() ? b.d[i] : 0u;
            uint64_t s = av + bv + carry;
            r.d[i] = static_cast<uint32_t>(s);
            carry = s >> 32;
        }
        if(carry != 0) {
            r.d.push_back(static_cast<uint32_t>(carry));
        }
        return r;
    }

    static ExactUint
    sub(const ExactUint& a, const ExactUint& b)
    {
        ExactUint r;
        r.d.resize(a.d.size(), 0u);
        int64_t borrow = 0;
        for(std::size_t i = 0; i < a.d.size(); ++i) {
            int64_t av = a.d[i];
            int64_t bv = i < b.d.size() ? b.d[i] : 0;
            int64_t diff = av - bv - borrow;
            if(diff < 0) {
                diff += (int64_t{1} << 32);
                borrow = 1;
            }
            else {
                borrow = 0;
            }
            r.d[i] = static_cast<uint32_t>(diff);
        }
        r.trim();
        return r;
    }

    static ExactUint
    mul(const ExactUint& a, const ExactUint& b)
    {
        if(a.isZero() || b.isZero()) {
            return {};
        }
        ExactUint r;
        r.d.assign(a.d.size() + b.d.size(), 0u);
        for(std::size_t i = 0; i < a.d.size(); ++i) {
            uint64_t carry = 0;
            for(std::size_t j = 0; j < b.d.size(); ++j) {
                uint64_t cur = static_cast<uint64_t>(a.d[i]) * b.d[j] + r.d[i + j] + carry;
                r.d[i + j] = static_cast<uint32_t>(cur);
                carry = cur >> 32;
            }
            r.d[i + b.d.size()] += static_cast<uint32_t>(carry);
        }
        r.trim();
        return r;
    }
};

struct ExactDyadic {
    int sign = 0;
    ExactUint mag;
    int exp = 0;

    static ExactDyadic
    fromDouble(double x)
    {
        if(x == 0.0) {
            return {};
        }
        int e = 0;
        double f = std::frexp(std::abs(x), &e);
        uint64_t m = static_cast<uint64_t>(std::ldexp(f, 53));
        return {x < 0.0 ? -1 : 1, ExactUint::fromU64(m), e - 53};
    }

    static int
    cmp(const ExactDyadic& a, const ExactDyadic& b)
    {
        if(a.sign != b.sign) {
            return a.sign < b.sign ? -1 : 1;
        }
        if(a.sign == 0) {
            return 0;
        }
        const int aTop = a.mag.bitLength() + a.exp;
        const int bTop = b.mag.bitLength() + b.exp;
        if(aTop != bTop) {
            int magCmp = aTop < bTop ? -1 : 1;
            return a.sign < 0 ? -magCmp : magCmp;
        }
        ExactUint am = a.mag;
        ExactUint bm = b.mag;
        if(a.exp > b.exp) {
            am.shl(a.exp - b.exp);
        }
        else if(b.exp > a.exp) {
            bm.shl(b.exp - a.exp);
        }
        int magCmp = ExactUint::cmp(am, bm);
        return a.sign < 0 ? -magCmp : magCmp;
    }

    static ExactDyadic
    add(const ExactDyadic& a, const ExactDyadic& b)
    {
        if(a.sign == 0) {
            return b;
        }
        if(b.sign == 0) {
            return a;
        }
        ExactUint am = a.mag;
        ExactUint bm = b.mag;
        int e = std::min(a.exp, b.exp);
        if(a.exp > e) {
            am.shl(a.exp - e);
        }
        else if(b.exp > e) {
            bm.shl(b.exp - e);
        }
        if(a.sign == b.sign) {
            return {a.sign, ExactUint::add(am, bm), e};
        }
        int c = ExactUint::cmp(am, bm);
        if(c == 0) {
            return {};
        }
        if(c > 0) {
            return {a.sign, ExactUint::sub(am, bm), e};
        }
        return {b.sign, ExactUint::sub(bm, am), e};
    }

    static ExactDyadic
    sub(const ExactDyadic& a, const ExactDyadic& b)
    {
        ExactDyadic negB = b;
        negB.sign = -negB.sign;
        return add(a, negB);
    }

    static ExactDyadic
    mul(const ExactDyadic& a, const ExactDyadic& b)
    {
        if(a.sign == 0 || b.sign == 0) {
            return {};
        }
        return {a.sign * b.sign, ExactUint::mul(a.mag, b.mag), a.exp + b.exp};
    }

    static double
    divToDouble(const ExactDyadic& num, const ExactDyadic& den)
    {
        if(num.sign == 0) {
            return 0.0;
        }
        const int outSign = num.sign * den.sign;
        const int expDiff = num.exp - den.exp;
        const int bitDiff = num.mag.bitLength() - den.mag.bitLength();
        ExactUint ca = num.mag;
        ExactUint cb = den.mag;
        if(bitDiff >= 0) {
            cb.shl(bitDiff);
        }
        else {
            ca.shl(-bitDiff);
        }
        const int p = bitDiff + expDiff - (ExactUint::cmp(ca, cb) < 0 ? 1 : 0);
        if(p >= 1024) {
            double inf = std::numeric_limits<double>::infinity();
            return outSign < 0 ? -inf : inf;
        }
        if(p < -1075) {
            return outSign < 0 ? -0.0 : 0.0;
        }

        const int targetExp = std::max(p - 52, -1074);
        const int shift = expDiff - targetExp;
        ExactUint n = num.mag;
        ExactUint d = den.mag;
        if(shift >= 0) {
            n.shl(shift);
        }
        else {
            d.shl(-shift);
        }

        const int h = std::max(0, p - targetExp);
        ExactUint divisor = d;
        divisor.shl(h);
        uint64_t q = 0;
        for(int bit = h; bit >= 0; --bit) {
            if(ExactUint::cmp(n, divisor) >= 0) {
                n = ExactUint::sub(n, divisor);
                q |= (uint64_t{1} << bit);
            }
            if(bit > 0) {
                divisor.shr1();
            }
        }
        n.shl(1);
        const int halfCmp = ExactUint::cmp(n, d);
        if(halfCmp > 0 || (halfCmp == 0 && (q & 1u) != 0u)) {
            ++q;
        }
        double result = std::ldexp(static_cast<double>(q), targetExp);
        return outSign < 0 ? -result : result;
    }
};

/**
 * \brief Certified fast orientation filter; returns 2 when exact fallback is needed.
 */
int
orientation_fast(const Coordinate& a, const Coordinate& b, double cx, double cy)
{
    const double dx1 = b.x - a.x;
    const double dy1 = b.y - a.y;
    const double dx2 = cx - a.x;
    const double dy2 = cy - a.y;
    constexpr double lo = 1e-140;
    constexpr double hi = 1e140;
    auto inRange = [](double v) {
        const double av = std::abs(v);
        return av == 0.0 || (av >= lo && av <= hi);
    };
    if(!inRange(dx1) || !inRange(dy1) || !inRange(dx2) || !inRange(dy2)) {
        return 2;
    }
    const double detLeft = dx1 * dy2;
    const double detRight = dy1 * dx2;
    const double detSum = std::abs(detLeft) + std::abs(detRight);
    if(detSum <= 1e-290 || !std::isfinite(detSum)) {
        return 2;
    }
    const double det = detLeft - detRight;
    // IEEE 754 absolute error of fl(fl(dx1*dy2) - fl(dy1*dx2)) is < 4*u*detSum.
    if(std::abs(det) > 4.0 * std::numeric_limits<double>::epsilon() * detSum) {
        return det > 0.0 ? 1 : -1;
    }
    return 2;
}

/**
 * \brief Exact orientation sign of (a, b, c) for finite IEEE 754 coordinates.
 */
int
exact_orientation_from_segment(const ExactDyadic& ax, const ExactDyadic& ay,
                               const ExactDyadic& dx1, const ExactDyadic& dy1,
                               double cx, double cy)
{
    const ExactDyadic dx2 = ExactDyadic::sub(ExactDyadic::fromDouble(cx), ax);
    const ExactDyadic dy2 = ExactDyadic::sub(ExactDyadic::fromDouble(cy), ay);
    return ExactDyadic::cmp(ExactDyadic::mul(dx1, dy2), ExactDyadic::mul(dy1, dx2));
}

/**
 * \brief Correctly rounded linear interpolation of va..vb at limit along [a, b].
 */
double
interpolate_linear(double a, double b, double limit, double va, double vb)
{
    if(va == vb) {
        return (va == 0.0 && std::signbit(va) != std::signbit(vb)) ? 0.0 : va;
    }
    if(limit == a) {
        return va;
    }
    if(limit == b) {
        return vb;
    }
    if(!std::isfinite(va) || !std::isfinite(vb)) {
        return va + ((limit - a) / (b - a)) * (vb - va);
    }

    // Zero-allocation certified double-double fast path: accept hi only when
    // all intermediates are well within normal exponent range, cancellation is
    // small, and the residual is safely away from a halfway rounding tie.
    constexpr double lo = 1e-130;
    constexpr double hi = 1e130;
    auto inRange = [](double v) {
        const double av = std::abs(v);
        return av == 0.0 || (av >= lo && av <= hi);
    };
    if(inRange(a) && inRange(b) && inRange(limit) && inRange(va) && inRange(vb)) {
        using geos::math::DD;
        const DD d1 = DD(b) - DD(limit);
        const DD d2 = DD(limit) - DD(a);
        const DD den = DD(b) - DD(a);
        // Ensure every subtraction is exact in DD (either zero operand or exponent span well below 106 bits).
        auto exactSub = [](double x, double y, double dhi) {
            if(x == 0.0 || y == 0.0) {
                return true;
            }
            const double ax = std::abs(x);
            const double ay = std::abs(y);
            return ax <= 1e14 * ay && ay <= 1e14 * ax && (ax + ay) <= 1e14 * std::abs(dhi);
        };
        const bool exactSubs =
            exactSub(b, limit, d1.doubleValue()) &&
            exactSub(limit, a, d2.doubleValue()) &&
            exactSub(b, a, den.doubleValue());
        if(exactSubs && std::abs(den.doubleValue()) >= 1e-130) {
            const DD t1 = DD(va) * d1;
            const DD t2 = DD(vb) * d2;
            const DD num = t1 + t2;
            const double tSum = std::abs(t1.doubleValue()) + std::abs(t2.doubleValue());
            const double numHi = std::abs(num.doubleValue());
            if(numHi >= 1e-260 && tSum <= 1024.0 * numHi) {
                const DD q = num / den;
                const double qHi = q.doubleValue();
                if(std::isfinite(qHi) && std::abs(qHi) >= 1e-290 && std::abs(qHi) <= 1e290) {
                    const double qLo = (q - DD(qHi)).doubleValue();
                    const double next = std::nextafter(qHi, qLo >= 0.0 ?
                                                       std::numeric_limits<double>::infinity() :
                                                       -std::numeric_limits<double>::infinity());
                    const double halfUlp = 0.5 * std::abs(next - qHi);
                    // Exact DD error is < 2^-40 * halfUlp; keep 1e-3 margin away from halfway ties.
                    if(std::abs(qLo) <= 0.999 * halfUlp) {
                        return qHi;
                    }
                }
            }
        }
    }

    const ExactDyadic ea = ExactDyadic::fromDouble(a);
    const ExactDyadic eb = ExactDyadic::fromDouble(b);
    const ExactDyadic el = ExactDyadic::fromDouble(limit);
    const ExactDyadic num = ExactDyadic::add(
        ExactDyadic::mul(ExactDyadic::fromDouble(va), ExactDyadic::sub(eb, el)),
        ExactDyadic::mul(ExactDyadic::fromDouble(vb), ExactDyadic::sub(el, ea)));
    const ExactDyadic den = ExactDyadic::sub(eb, ea);
    return ExactDyadic::divToDouble(num, den);
}

/**
 * \brief Intersect a non-axis-aligned segment's exterior endpoint with rect.
 *
 * Precondition: the segment has been proven by exact orientation tests to
 * intersect the interior of the clipped finite box, and out is strictly
 * outside rect.
 */
void
clip_outside_endpoint(const Coordinate& out, const Coordinate& other,
                      const Rectangle& rect,
                      int o0, int o1, int o2, int o3,
                      double& ox, double& oy, double& oz)
{
    if(out.x < rect.xmin() && o0 * o3 <= 0) {
        ox = rect.xmin();
        if(o3 == 0) {
            oy = rect.ymax();
        }
        else if(o0 == 0) {
            oy = rect.ymin();
        }
        else {
            oy = std::clamp(interpolate_linear(out.x, other.x, rect.xmin(), out.y, other.y),
                            rect.ymin(), rect.ymax());
        }
        oz = interpolate_linear(out.x, other.x, rect.xmin(), out.z, other.z);
    }
    else if(out.x > rect.xmax() && o1 * o2 <= 0) {
        ox = rect.xmax();
        if(o2 == 0) {
            oy = rect.ymax();
        }
        else if(o1 == 0) {
            oy = rect.ymin();
        }
        else {
            oy = std::clamp(interpolate_linear(out.x, other.x, rect.xmax(), out.y, other.y),
                            rect.ymin(), rect.ymax());
        }
        oz = interpolate_linear(out.x, other.x, rect.xmax(), out.z, other.z);
    }
    else if(out.y < rect.ymin() && o0 * o1 <= 0) {
        oy = rect.ymin();
        if(o0 == 0) {
            ox = rect.xmin();
        }
        else if(o1 == 0) {
            ox = rect.xmax();
        }
        else {
            ox = std::clamp(interpolate_linear(out.y, other.y, rect.ymin(), out.x, other.x),
                            rect.xmin(), rect.xmax());
        }
        oz = interpolate_linear(out.y, other.y, rect.ymin(), out.z, other.z);
    }
    else {
        oy = rect.ymax();
        if(o3 == 0) {
            ox = rect.xmin();
        }
        else if(o2 == 0) {
            ox = rect.xmax();
        }
        else {
            ox = std::clamp(interpolate_linear(out.y, other.y, rect.ymax(), out.x, other.x),
                            rect.xmin(), rect.xmax());
        }
        oz = interpolate_linear(out.y, other.y, rect.ymax(), out.z, other.z);
    }
}

/**
 * \brief Clip segment (a, b) to rect while keeping positive-length boundary segments.
 *
 * Axis-aligned segments are clipped by interval clamping. Non-axis-aligned
 * segments are classified against the four finite corners using exact dyadic
 * orientation predicates and clipped with correctly rounded interpolation so
 * exterior or corner-grazing segments cannot produce boundary lines and valid
 * crossings are preserved across extreme coordinate ranges.
 */
bool
clip_segment_boundary(const Coordinate& a, const Coordinate& b, const Rectangle& rect,
                      double& sx, double& sy, double& sz,
                      double& ex, double& ey, double& ez)
{
    if(!a.isValid() || !b.isValid()) {
        throw util::IllegalArgumentException("Non-finite coordinate in rectangle clipping");
    }

    if(a.y == b.y) {
        if(a.y < rect.ymin() || a.y > rect.ymax()) {
            return false;
        }
        sx = std::clamp(a.x, rect.xmin(), rect.xmax());
        ex = std::clamp(b.x, rect.xmin(), rect.xmax());
        if(sx == ex) {
            return false;
        }
        sy = a.y;
        ey = b.y;
        sz = (sx == a.x) ? a.z : interpolate_linear(a.x, b.x, sx, a.z, b.z);
        ez = (ex == b.x) ? b.z : interpolate_linear(a.x, b.x, ex, a.z, b.z);
        return true;
    }

    if(a.x == b.x) {
        if(a.x < rect.xmin() || a.x > rect.xmax()) {
            return false;
        }
        sy = std::clamp(a.y, rect.ymin(), rect.ymax());
        ey = std::clamp(b.y, rect.ymin(), rect.ymax());
        if(sy == ey) {
            return false;
        }
        sx = a.x;
        ex = b.x;
        sz = (sy == a.y) ? a.z : interpolate_linear(a.y, b.y, sy, a.z, b.z);
        ez = (ey == b.y) ? b.z : interpolate_linear(a.y, b.y, ey, a.z, b.z);
        return true;
    }

    // A non-axis-aligned segment can intersect a degenerate rectangle in at most one point.
    if(rect.xmin() == rect.xmax() || rect.ymin() == rect.ymax()) {
        return false;
    }

    // For non-axis-aligned segments, touching a boundary half-plane line can only
    // be disjoint or an isolated point contact.
    if((a.x <= rect.xmin() && b.x <= rect.xmin()) ||
            (a.x >= rect.xmax() && b.x >= rect.xmax()) ||
            (a.y <= rect.ymin() && b.y <= rect.ymin()) ||
            (a.y >= rect.ymax() && b.y >= rect.ymax())) {
        return false;
    }

    // Replace any infinite rectangle bound with the segment extent so corner
    // orientation tests remain finite without changing the segment intersection.
    const double cxmin = std::isfinite(rect.xmin()) ? rect.xmin() : std::min(a.x, b.x);
    const double cxmax = std::isfinite(rect.xmax()) ? rect.xmax() : std::max(a.x, b.x);
    const double cymin = std::isfinite(rect.ymin()) ? rect.ymin() : std::min(a.y, b.y);
    const double cymax = std::isfinite(rect.ymax()) ? rect.ymax() : std::max(a.y, b.y);

    bool haveExact = false;
    ExactDyadic ax, ay, dx1, dy1;
    auto orientCorner = [&](double cx, double cy) {
        int o = orientation_fast(a, b, cx, cy);
        if(o != 2) {
            return o;
        }
        if(!haveExact) {
            ax = ExactDyadic::fromDouble(a.x);
            ay = ExactDyadic::fromDouble(a.y);
            dx1 = ExactDyadic::sub(ExactDyadic::fromDouble(b.x), ax);
            dy1 = ExactDyadic::sub(ExactDyadic::fromDouble(b.y), ay);
            haveExact = true;
        }
        return exact_orientation_from_segment(ax, ay, dx1, dy1, cx, cy);
    };

    const int o0 = orientCorner(cxmin, cymin);
    const int o1 = orientCorner(cxmax, cymin);
    const int o2 = orientCorner(cxmax, cymax);
    const int o3 = orientCorner(cxmin, cymax);
    const bool hasPos = (o0 > 0 || o1 > 0 || o2 > 0 || o3 > 0);
    const bool hasNeg = (o0 < 0 || o1 < 0 || o2 < 0 || o3 < 0);
    if(!hasPos || !hasNeg) {
        return false;
    }

    if(rect.position(a.x, a.y) == Rectangle::Outside) {
        clip_outside_endpoint(a, b, rect, o0, o1, o2, o3, sx, sy, sz);
    }
    else {
        sx = a.x;
        sy = a.y;
        sz = a.z;
    }

    if(rect.position(b.x, b.y) == Rectangle::Outside) {
        clip_outside_endpoint(b, a, rect, o0, o1, o2, o3, ex, ey, ez);
    }
    else {
        ex = b.x;
        ey = b.y;
        ez = b.z;
    }

    return different(sx, sy, ex, ey);
}

} // namespace


/**
 * \brief Clip  geometry
 *
 * Here outGeom may also be a MultiPoint
 */

void
RectangleIntersection::clip_point(const geom::Point* g,
                                  RectangleIntersectionBuilder& parts,
                                  const Rectangle& rect)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    double x = g->getX();
    double y = g->getY();

    if(rect.position(x, y) == Rectangle::Inside) {
        parts.add(g->clone().release());
    }
}

bool
RectangleIntersection::clip_linestring_parts(const geom::LineString* gi,
        RectangleIntersectionBuilder& parts,
        const Rectangle& rect,
        bool keep_boundary)
{
    auto n = gi->getNumPoints();

    if(gi == nullptr || n < 1) {
        return false;
    }

    const bool hasZ = gi->hasZ();

    // For shorthand code

    std::vector<Coordinate> cs;
    gi->getCoordinatesRO()->toVector(cs);
    //const geom::CoordinateSequence &cs = *(gi->getCoordinatesRO());

    if(keep_boundary) {
        for(const auto& c : cs) {
            if(!c.isValid()) {
                throw util::IllegalArgumentException("Non-finite coordinate in rectangle clipping");
            }
        }
    }

    // Keep a record of the point where a line segment entered
    // the rectangle. If the boolean is set, we must insert
    // the point to the beginning of the linestring which then
    // continues inside the rectangle.

    double x0 = 0;
    double y0 = 0;
    double z0 = 0;
    bool add_start = false;

    // Start iterating

    std::size_t i = 0;

    while(i < n) {
        // Establish initial position

        double x = cs[i].x;
        double y = cs[i].y;
        double z = cs[i].z;
        Rectangle::Position pos = rect.position(x, y);

        if(pos == Rectangle::Outside) {
            // Skip points as fast as possible until something has to be checked
            // in more detail.

            ++i;	// we already know it is outside

            if(x < rect.xmin())
                while(i < n && cs[i].x < rect.xmin()) {
                    ++i;
                }

            else if(x > rect.xmax())
                while(i < n && cs[i].x > rect.xmax()) {
                    ++i;
                }

            else if(y < rect.ymin())
                while(i < n && cs[i].y < rect.ymin()) {
                    ++i;
                }

            else if(y > rect.ymax())
                while(i < n && cs[i].y > rect.ymax()) {
                    ++i;
                }

            if(i >= n) {
                return false;
            }

            // Establish new position
            x = cs[i].x;
            y = cs[i].y;
            z = cs[i].z;
            pos = rect.position(x, y);

            // Handle all possible cases
            if(keep_boundary) {
                double sx = 0.0;
                double sy = 0.0;
                double sz = 0.0;
                double ex = 0.0;
                double ey = 0.0;
                double ez = 0.0;
                if(!clip_segment_boundary(cs[i - 1], cs[i], rect, sx, sy, sz, ex, ey, ez)) {
                    continue;
                }

                if(pos == Rectangle::Outside) {
                    // From Outside to Outside. Emit segment spanning the rectangle or an edge.
                    auto coords = detail::make_unique<geom::CoordinateSequence>(2u, hasZ, false);
                    coords->setAt(Coordinate(sx, sy, sz), 0);
                    coords->setAt(Coordinate(ex, ey, ez), 1);
                    auto line = _gf->createLineString(std::move(coords));
                    parts.add(line.release());
                    // Continue main loop outside the rect
                }
                else {
                    // From Outside to Inside or Edge with a positive-length clipped segment.
                    x0 = sx;
                    y0 = sy;
                    z0 = sz;
                    add_start = true;
                }
            }
            else {
                x0 = cs[i - 1].x;
                y0 = cs[i - 1].y;
                z0 = cs[i - 1].z;
                clip_to_edges(x0, y0, z0, x, y, z, rect);

                if(pos == Rectangle::Inside) {
                    add_start = true;	// x0,y0 must have clipped the rectangle
                    // Main loop will enter the Inside/Edge section
                }
                else if(pos == Rectangle::Outside) {
                    // From Outside to Outside. We need to check whether
                    // we created a line segment inside the box. In any
                    // case, we will continue the main loop after this
                    // which will then enter the Outside section.

                    // Clip the other end too
                    clip_to_edges(x, y, z, x0, y0, z0, rect);

                    Rectangle::Position prev_pos = rect.position(x0, y0);
                    pos = rect.position(x, y);

                    if(different(x0, y0, x, y) &&		// discard corners etc
                            Rectangle::onEdge(prev_pos) &&		// discard if does not intersect rect
                            Rectangle::onEdge(pos) &&
                            !Rectangle::onSameEdge(prev_pos, pos)	// discard if travels along edge
                      ) {
                        auto coords = detail::make_unique<geom::CoordinateSequence>(2u, hasZ, false);
                        coords->setAt(Coordinate(x0, y0, z0), 0);
                        coords->setAt(Coordinate(x, y, z), 1);
                        auto line = _gf->createLineString(std::move(coords));
                        parts.add(line.release());
                    }

                    // Continue main loop outside the rect
                }
                else {
                    // From outside to edge. If the edge we hit first when
                    // following the line is not the edge we end at, then
                    // clearly we must go through the rectangle and hence
                    // a start point must be set.

                    Rectangle::Position newpos = rect.position(x0, y0);
                    if(!Rectangle::onSameEdge(pos, newpos)) {
                        add_start = true;
                    }
                    else {
                        // we ignore the travel along the edge and continue
                        // the main loop at the last edge point
                    }
                }
            }
        }

        else {
            // The point is now strictly inside or on the edge.
            // Keep iterating until the end or the point goes
            // outside. We may have to output partial linestrings
            // while iterating until we go strictly outside

            auto start_index = i;			// 1st valid original point
            if(keep_boundary && Rectangle::onEdge(pos) && !add_start) {
                // A repeated boundary point is still only a point contact.
                while(i + 1 < n && !different(x, y, cs[i + 1].x, cs[i + 1].y)) {
                    ++i;
                }
            }
            auto segment_start = i;
            bool go_outside = false;

            while(!go_outside && ++i < n) {
                x = cs[i].x;
                y = cs[i].y;
                z = cs[i].z;

                Rectangle::Position prev_pos = pos;
                pos = rect.position(x, y);

                if(pos == Rectangle::Inside) {
                    // Just keep going
                }
                else if(pos == Rectangle::Outside) {
                    go_outside = true;

                    bool add_end = false;
                    if(keep_boundary) {
                        double sx = 0.0;
                        double sy = 0.0;
                        double sz = 0.0;
                        double ex = 0.0;
                        double ey = 0.0;
                        double ez = 0.0;
                        add_end = clip_segment_boundary(cs[i - 1], cs[i], rect, sx, sy, sz, ex, ey, ez);
                        if(add_end) {
                            x = ex;
                            y = ey;
                            z = ez;
                        }
                    }
                    else {
                        // Clip the outside point to edges
                        clip_to_edges(x, y, z, cs[i - 1].x, cs[i - 1].y, cs[i - 1].z, rect);
                        pos = rect.position(x, y);

                        // Does the line exit through the inside of the box?
                        add_end = (different(x, y, cs[i].x, cs[i].y) &&
                                   !Rectangle::onSameEdge(prev_pos, pos));
                    }

                    // Output a LineString if it at least one segment long

                    if((keep_boundary ? segment_start : start_index) < i - 1 || add_start || add_end) {
                        auto coords = detail::make_unique<CoordinateSequence>(0u, hasZ, false);
                        if(add_start) {
                            coords->add(Coordinate(x0, y0, z0));
                            add_start = false;
                        }
                        //line->addSubLineString(&g, start_index, i-1);
                        coords->add(cs.begin() + static_cast<long>(start_index),
                                    cs.begin() + static_cast<long>(i));

                        if(add_end) {
                            coords->add(Coordinate(x, y, z));
                        }

                        auto line = _gf->createLineString(std::move(coords));
                        parts.add(line.release());
                    }
                    // And continue main loop on the outside
                }
                else {
                    // on same edge?
                    if(!keep_boundary && Rectangle::onSameEdge(prev_pos, pos)) {
                        // Nothing to output if we haven't been elsewhere
                        if(start_index < i - 1 || add_start) {
                            auto coords = detail::make_unique<CoordinateSequence>(0u, hasZ, false);
                            //geom::LineString * line = new geom::LineString();
                            if(add_start) {
                                //line->addPoint(x0,y0);
                                coords->add(Coordinate(x0, y0, z0));
                                add_start = false;
                            }
                            //line->addSubLineString(&g, start_index, i-1);
                            coords->add(cs.begin() + static_cast<long>(start_index),
                                        cs.begin() + static_cast<long>(i));

                            auto line = _gf->createLineString(std::move(coords));
                            parts.add(line.release());
                        }
                        start_index = i;
                    }
                }
            }

            // Clone a fully covered input, unless it only touches the boundary at one point.
            if(start_index == 0 && i >= n && (!keep_boundary || segment_start < i - 1)) {
                return true;
            }

            // Flush the last line segment if data ended.
            if(!go_outside && ((keep_boundary ? segment_start : start_index) < i - 1 || add_start)) {
                auto coords = detail::make_unique<CoordinateSequence>(0u, hasZ, false);
                //geom::LineString * line = new geom::LineString();
                if(add_start) {
                    //line->addPoint(x0,y0);
                    coords->add(Coordinate(x0, y0, z0));
                    add_start = false;
                }
                //line->addSubLineString(&g, start_index, i-1);
                coords->add(cs.begin() + static_cast<long>(start_index),
                            cs.begin() + static_cast<long>(i));

                auto line = _gf->createLineString(std::move(coords));
                parts.add(line.release());
            }

        }
    }

    return false;

}

/**
 * \brief Clip polygon, do not close clipped ones
 */

void
RectangleIntersection::clip_polygon_to_linestrings(const geom::Polygon* g,
        RectangleIntersectionBuilder& toParts,
        const Rectangle& rect)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    // Clip the exterior first to see what's going on

    RectangleIntersectionBuilder parts(*_gf);

    // If everything was in, just clone the original

    if(clip_linestring_parts(g->getExteriorRing(), parts, rect, false)) {
        toParts.add(g->clone().release());
        return;
    }

    // Now, if parts is empty, our rectangle may be inside the polygon
    // If not, holes are outside too

    if(parts.empty()) {
        // We could now check whether the rectangle is inside the outer
        // ring to avoid checking the holes. However, if holes are much
        // smaller than the exterior ring just checking the holes
        // separately could be faster.

        if(g->getNumInteriorRing() == 0) {
            return;
        }

    }
    else {
        // The exterior must have been clipped into linestrings.
        // Move them to the actual parts collector, clearing parts.

        parts.reconnect();
        parts.release(toParts);
    }

    // Handle the holes now:
    // - Clipped ones become linestrings
    // - Intact ones become new polygons without holes

    for(std::size_t i = 0, n = g->getNumInteriorRing(); i < n; ++i) {
        if(clip_linestring_parts(g->getInteriorRingN(i), parts, rect, false)) {
            // clones
            auto hole =g->getInteriorRingN(i)->clone();
            // becomes exterior
            Polygon* poly = _gf->createPolygon(std::move(hole)).release();
            toParts.add(poly);
        }
        else if(!parts.empty()) {
            parts.reconnect();
            parts.release(toParts);
        }
    }
}

/**
 * \brief Clip polygon, close clipped ones
 */

void
RectangleIntersection::clip_polygon_to_polygons(const geom::Polygon* g,
        RectangleIntersectionBuilder& toParts,
        const Rectangle& rect)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    // Clip the exterior first to see what's going on

    RectangleIntersectionBuilder parts(*_gf);

    // If everything was in, just clone the original

    const LineString* shell = g->getExteriorRing();
    if(clip_linestring_parts(shell, parts, rect, false)) {
        toParts.add(g->clone().release());
        return;
    }

    // If there were no intersections, the outer ring might be
    // completely outside.

    using geos::algorithm::Orientation;
    if(parts.empty()) {
        Coordinate rectCenter(rect.xmin(), rect.ymin());
        rectCenter.x += (rect.xmax() - rect.xmin()) / 2;
        rectCenter.y += (rect.ymax() - rect.ymin()) / 2;
        if(PointLocation::locateInRing(rectCenter,
                                       *g->getExteriorRing()->getCoordinatesRO())
                != Location::INTERIOR) {
            return;
        }
    }
    else {
        // TODO: make CCW checking part of clip_linestring_parts ?
        if(Orientation::isCCW(shell->getCoordinatesRO())) {
            parts.reverseLines();
        }
    }

    // Must do this to make sure all end points are on the edges

    parts.reconnect();

    // Handle the holes now:
    // - Clipped ones become part of the exterior
    // - Intact ones become holes in new polygons formed by exterior parts


    for(std::size_t i = 0, n = g->getNumInteriorRing(); i < n; ++i) {
        RectangleIntersectionBuilder holeparts(*_gf);
        const LinearRing* hole = g->getInteriorRingN(i);
        if(clip_linestring_parts(hole, holeparts, rect, false)) {
            // becomes exterior
            auto cloned = hole->clone();
            Polygon* poly = _gf->createPolygon(std::move(cloned)).release();
            parts.add(poly);
        }
        else {
            if(!holeparts.empty()) {
                // TODO: make CCW checking part of clip_linestring_parts ?
                if(! Orientation::isCCW(hole->getCoordinatesRO())) {
                    holeparts.reverseLines();
                }
                holeparts.reconnect();
                holeparts.release(parts);
            }
            else {

                Coordinate rectCenter(rect.xmin(), rect.ymin());
                rectCenter.x += (rect.xmax() - rect.xmin()) / 2;
                rectCenter.y += (rect.ymax() - rect.ymin()) / 2;
                if(PointLocation::isInRing(rectCenter,
                                           g->getInteriorRingN(i)->getCoordinatesRO())) {
                    // Completely inside the hole
                    return;
                }
            }
        }
    }

    parts.reconnectPolygons(rect);
    parts.release(toParts);
}

/**
 * \brief Clip  geometry
 */

void
RectangleIntersection::clip_polygon(const geom::Polygon* g,
                                    RectangleIntersectionBuilder& parts,
                                    const Rectangle& rect,
                                    bool keep_polygons)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    if(keep_polygons) {
        clip_polygon_to_polygons(g, parts, rect);
    }
    else {
        clip_polygon_to_linestrings(g, parts, rect);
    }
}

/**
 * \brief Clip geometry
 */

void
RectangleIntersection::clip_linestring(const geom::LineString* g,
                                       RectangleIntersectionBuilder& parts,
                                       const Rectangle& rect,
                                       bool keep_boundary)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    // If everything was in, just clone the original

    if(clip_linestring_parts(g, parts, rect, keep_boundary)) {
        parts.add(g->clone().release());
    }

}

void
RectangleIntersection::clip_multipoint(const geom::MultiPoint* g,
                                       RectangleIntersectionBuilder& parts,
                                       const Rectangle& rect)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }
    for(std::size_t i = 0, n = g->getNumGeometries(); i < n; ++i) {
        clip_point(g->getGeometryN(i), parts, rect);
    }
}

void
RectangleIntersection::clip_multilinestring(const geom::MultiLineString* g,
        RectangleIntersectionBuilder& parts,
        const Rectangle& rect,
        bool keep_boundary)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    for(std::size_t i = 0, n = g->getNumGeometries(); i < n; ++i) {
        clip_linestring(g->getGeometryN(i), parts, rect, keep_boundary);
    }
}

void
RectangleIntersection::clip_multipolygon(const geom::MultiPolygon* g,
        RectangleIntersectionBuilder& parts,
        const Rectangle& rect,
        bool keep_polygons)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    for(std::size_t i = 0, n = g->getNumGeometries(); i < n; ++i) {
        clip_polygon(g->getGeometryN(i), parts, rect, keep_polygons);
    }
}

void
RectangleIntersection::clip_geometrycollection(
    const geom::GeometryCollection* g,
    RectangleIntersectionBuilder& parts,
    const Rectangle& rect,
    bool keep_polygons)
{
    if(g == nullptr || g->isEmpty()) {
        return;
    }

    for(std::size_t i = 0, n = g->getNumGeometries(); i < n; ++i) {
        clip_geom(g->getGeometryN(i),
                  parts, rect, keep_polygons);
    }
}

void
RectangleIntersection::clip_geom(const geom::Geometry* g,
                                 RectangleIntersectionBuilder& parts,
                                 const Rectangle& rect,
                                 bool keep_polygons)
{
    if(const Point* p1 = dynamic_cast<const geom::Point*>(g)) {
        return clip_point(p1, parts, rect);
    }
    else if(const MultiPoint* p2 = dynamic_cast<const geom::MultiPoint*>(g)) {
        return clip_multipoint(p2, parts, rect);
    }
    else if(const LineString* p3 = dynamic_cast<const geom::LineString*>(g)) {
        // Only ordinary clipping keeps line segments on the rectangle boundary.
        const bool keep_boundary = keep_polygons;
        return clip_linestring(p3, parts, rect, keep_boundary);
    }
    else if(const MultiLineString* p4 = dynamic_cast<const geom::MultiLineString*>(g)) {
        const bool keep_boundary = keep_polygons;
        return clip_multilinestring(p4, parts, rect, keep_boundary);
    }
    else if(const Polygon* p5 = dynamic_cast<const geom::Polygon*>(g)) {
        return clip_polygon(p5, parts, rect, keep_polygons);
    }
    else if(const MultiPolygon* p6 = dynamic_cast<const geom::MultiPolygon*>(g)) {
        return clip_multipolygon(p6, parts, rect, keep_polygons);
    }
    else if(const GeometryCollection* p7 = dynamic_cast<const geom::GeometryCollection*>(g)) {
        return clip_geometrycollection(p7, parts, rect, keep_polygons);
    }
    else {
        throw util::UnsupportedOperationException("Encountered an unknown geometry component when clipping polygons");
    }
}

/* public static */
std::unique_ptr<geom::Geometry>
RectangleIntersection::clipBoundary(const geom::Geometry& g, const Rectangle& rect)
{
    RectangleIntersection ri(g, rect);
    return ri.clipBoundary();
}

std::unique_ptr<geom::Geometry>
RectangleIntersection::clipBoundary()
{
    RectangleIntersectionBuilder parts(*_gf);

    bool keep_polygons = false;
    clip_geom(&_geom, parts, _rect, keep_polygons);

    return parts.build();
}

/* public static */
std::unique_ptr<geom::Geometry>
RectangleIntersection::clip(const geom::Geometry& g, const Rectangle& rect)
{
    RectangleIntersection ri(g, rect);
    std::unique_ptr<geom::Geometry> result = ri.clip();

    if (g.hasZ()) {
        std::unique_ptr<ElevationModel> elevModel = ElevationModel::create(g);
        elevModel->populateZ(*result);
    }

    return result;
}

std::unique_ptr<geom::Geometry>
RectangleIntersection::clip()
{
    RectangleIntersectionBuilder parts(*_gf);

    bool keep_polygons = true;
    clip_geom(&_geom, parts, _rect, keep_polygons);

    return parts.build();
}

RectangleIntersection::RectangleIntersection(const geom::Geometry& geom, const Rectangle& rect)
    : _geom(geom), _rect(rect),
      _gf(geom.getFactory())
{
}

} // namespace geos::operation::intersection
} // namespace geos::operation
} // namespace geos
