// Compare the rounding interval with the scalar store boundary. An
// undecidable store or comparison uses the original VxScalar expression.
// These expressions only return the stored value. Their temporary scalar
// contexts are private, so exception flags are not an output.
//
// 64 bits. The registers are rounded to 2^-64 and only stores round to a float. Rounding to a float is monotone, so if
// both ends of an interval around the register round to one float, the store gives that float. In the bounds u = 2^-53;
// the x87's own errors, 2^-64 each, are lost in the margins. No double overflows or underflows here: the inputs are
// floats, and three of them multiplied stay between 2^-450 and 2^390.
// 24 bits. A float operation is the register's operation unless the exponent leaves the float's range.
//
// The kernels never make a NaN of their own: whatever meets a NaN is refused.
//
#include "BlockScalar.h"
#include <cfloat>
#include <cmath>
#if defined(_M_X64) || defined(__x86_64__)
#include <xmmintrin.h>
#elif defined(_M_ARM64)
#include <intrin.h>
#endif
#if defined(_MSC_VER)
#pragma fp_contract(off)
#endif

namespace
{
// ---- The kernels at 64 bits: true if `out` is proved ----------------------------------------------------------------

// The store of (t + s) + p, t and s being products that went through at most three roundings each, and two more here:
// off by at most 5.01 u (|t| + |s| + |p|), and u more for r - b and r + b themselves. b allows 8 u.
// A zero's sign is only sure if every term is zero. An infinity or a NaN makes an end a NaN, which equals nothing.
inline bool StoreSum(double t, double s, double p, float &out)
{
    const double r = t + s + p, b = (std::fabs(t) + std::fabs(s) + std::fabs(p)) * 0x1p-50;
    const float low = float(r - b), high = float(r + b);
    out = low;
    return (low == high) & ((low != 0) | (b == 0));
}

bool Follow64(const X87Follow &in, VxVector &out)
{
    const double cof = double(in.time) * 0.001f;   // 48 bits: exact, in the register too
    bool proved = true;
    for (int i = 0; i < 3; ++i)
    {
        const double w = cof * in.force[i];        // off by u, and u for each end: 4 u are allowed
        const float force = float(w);
        proved &= float(w * (1 - 0x1p-51)) == float(w * (1 + 0x1p-51));
        proved &= StoreSum((double(in.position[i]) - in.offset[i]) * force, double(in.delta[i]) * in.damping[i], in.target[i], out[i]);
    }
    return proved;
}

bool Orbit64(const VxVector &position, const VxMatrix &rotation, VxVector &out)
{
    // Every product of two floats is exact in the register, and a sum of two floats rounded to 64 bits and then to 24 is
    // the sum rounded once (64 >= 2 * 24 + 2): the turn is float arithmetic. Opposite infinities would give a NaN of
    // another sign, but then the length is a NaN too.
    float n[3];
    for (int c = 0; c < 3; ++c)
        n[c] = position.x * rotation[0][c] + position.y * rotation[1][c] + position.z * rotation[2][c];
    const double x = n[0], y = n[1], z = n[2], r = 1 / std::sqrt(z * z + y * y + x * x);
    // The sum is off by 2 u, its root by u + u, the quotient and the product by u more each: 4.01 u, and u for each end;
    // 8 u are allowed. z is doubled before the store, x and y after it: the same unless h is denormal.
    // The game leaves n alone where the length is exactly 2. So does this: h is n / 2 then, which is a float, or a
    // halfway case, which the interval refuses.
    const double h[3] = {r * x, r * y, r * z * 2};
    bool proved = true;
    for (int c = 0; c < 3; ++c)
    {
        const float low = float(h[c] * (1 - 0x1p-50)), high = float(h[c] * (1 + 0x1p-50));
        proved &= low == high;
        out[c] = c < 2 ? low + low : low;
    }
    return proved;
}

bool FlyAway64(const X87Flight &in, VxVector &out)
{
    bool proved = true;
    for (int i = 0; i < 3; ++i)
    {
        const double p = in.position[i];
        double away = p - in.other[i];
        if (i > 0)
            away = in.position[i] - in.other[i];   // a sum of two floats: stored, it is the float sum, see Orbit64
        proved &= StoreSum((p - in.previous[i]) * in.damping, away * in.force, p, out[i]);
    }
    return proved;
}

bool Chase64(const X87Flight &in, VxVector &out)
{
    bool proved = true;
    for (int i = 0; i < 3; ++i)
    {
        const double p = in.position[i];
        proved &= StoreSum((in.other[i] - p) * in.force * in.time, (p - in.previous[i]) * in.damping, p, out[i]);
    }
    return proved;
}

// Nothing is stored: the register itself is compared. All terms are positive, so the sum is off by at most 5.01 u of
// itself (the difference counts twice, the square, two sums), and u for each end; 8 u are allowed. If the limit is not
// inside the interval, the register is on the same side of it. A distance exactly on the limit is refused, except zero.
bool Within64(const VxVector &a, const VxVector &b, float square, bool &out)
{
    const double x = double(b.x) - a.x, y = double(b.y) - a.y, z = double(b.z) - a.z, d = z * z + y * y + x * x;
    out = d * (1 + 0x1p-50) <= square;
    return out | (d * (1 - 0x1p-50) > square);
}

// ---- The kernels at 24 bits -----------------------------------------------------------------------------------------

// Is p = a * b the register's product? A denormal has fewer bits than the register, and the least normal float may be
// one rounded up. (Sums need no test at the bottom: down there they are exact.) An infinity is left to the caller.
inline bool Fine(float p, float a, float b) { return (std::fabs(p) > FLT_MIN) | ((p == 0) & ((a == 0) | (b == 0))); }

// Nothing overflowed: an infinity or a NaN stays one through sums and products up to the result, here and in Orbit24's sum.
inline bool Finite(float v) { return std::fabs(v) <= FLT_MAX; }

bool Follow24(const X87Follow &in, VxVector &out)
{
    const float cof = in.time * 0.001f;
    bool proved = Fine(cof, in.time, 0.001f);
    for (int i = 0; i < 3; ++i)
    {
        const float force = cof * in.force[i], e = in.position[i] - in.offset[i], t = e * force, s = in.delta[i] * in.damping[i];
        out[i] = t + s + in.target[i];
        proved &= Fine(force, cof, in.force[i]) & Fine(t, e, force) & Fine(s, in.delta[i], in.damping[i]) & Finite(out[i]);
    }
    return proved;
}

bool Orbit24(const VxVector &position, const VxMatrix &rotation, VxVector &out)
{
#if defined(_M_X64) || (defined(__x86_64__) && !defined(__FMA__))
    // The three columns are independent. Keep the scalar order within each
    // column and in the length, including the two additions after the squares.
    const __m128 px = _mm_set1_ps(position.x), py = _mm_set1_ps(position.y), pz = _mm_set1_ps(position.z);
    const __m128 rx = _mm_loadu_ps(&rotation[0][0]);
    const __m128 ry = _mm_loadu_ps(&rotation[1][0]);
    const __m128 rz = _mm_loadu_ps(&rotation[2][0]);
    const __m128 x = _mm_mul_ps(px, rx), y = _mm_mul_ps(py, ry), z = _mm_mul_ps(pz, rz);
    const __m128 n = _mm_add_ps(_mm_add_ps(x, y), z);
    const __m128 squares = _mm_mul_ps(n, n);
    float values[4];
    _mm_storeu_ps(values, squares);
    const float sum = values[2] + values[1] + values[0];
    const __m128 r = _mm_set1_ps(1 / std::sqrt(sum));
    const __m128 h = _mm_mul_ps(r, n);
    _mm_storeu_ps(values, _mm_add_ps(h, h));
    out = VxVector(values[0], values[1], values[2]);

    // Fine for the same five products per column. Ignore the fourth lane.
    const auto fine = [](__m128 p, __m128 a, __m128 b) {
        const __m128 zero = _mm_setzero_ps();
        const __m128 normal = _mm_cmpgt_ps(_mm_andnot_ps(_mm_set1_ps(-0.0f), p), _mm_set1_ps(FLT_MIN));
        const __m128 exactZero = _mm_and_ps(_mm_cmpeq_ps(p, zero), _mm_or_ps(_mm_cmpeq_ps(a, zero), _mm_cmpeq_ps(b, zero)));
        return _mm_or_ps(normal, exactZero);
    };
    const __m128 xy = _mm_and_ps(fine(x, px, rx), fine(y, py, ry));
    const __m128 length = _mm_and_ps(fine(squares, n, n), fine(h, r, n));
    const __m128 proved = _mm_and_ps(_mm_and_ps(xy, fine(z, pz, rz)), length);
    return Finite(sum) && (_mm_movemask_ps(proved) & 7) == 7;
#else
    float n[3];
    bool proved = true;
    for (int c = 0; c < 3; ++c)
    {
        const float x = position.x * rotation[0][c], y = position.y * rotation[1][c], z = position.z * rotation[2][c];
        n[c] = x + y + z;
        proved &= Fine(x, position.x, rotation[0][c]) & Fine(y, position.y, rotation[1][c]) & Fine(z, position.z, rotation[2][c]);
    }
    const float x = n[0] * n[0], y = n[1] * n[1], z = n[2] * n[2], sum = z + y + x, r = 1 / std::sqrt(sum);
    proved &= Fine(x, n[0], n[0]) & Fine(y, n[1], n[1]) & Fine(z, n[2], n[2]) & Finite(sum);   // 1 / infinity would hide it
    for (int c = 0; c < 3; ++c)   // length 2: r * n is n / 2, exact or denormal
    {
        const float h = r * n[c];
        proved &= Fine(h, r, n[c]);
        out[c] = h + h;
    }
    return proved;
#endif
}

bool FlyAway24(const X87Flight &in, VxVector &out)   // the stored difference is the register's
{
    bool proved = true;
    for (int i = 0; i < 3; ++i)
    {
        const float p = in.position[i], e = p - in.previous[i], away = p - in.other[i], t = e * in.damping, s = away * in.force;
        out[i] = t + s + p;
        proved &= Fine(t, e, in.damping) & Fine(s, away, in.force) & Finite(out[i]);
    }
    return proved;
}

bool Chase24(const X87Flight &in, VxVector &out)
{
    bool proved = true;
    for (int i = 0; i < 3; ++i)
    {
        const float p = in.position[i], e = in.other[i] - p, w = e * in.force, t = w * in.time;
        const float g = p - in.previous[i], s = g * in.damping;
        out[i] = t + s + p;
        proved &= Fine(w, e, in.force) & Fine(t, w, in.time) & Fine(s, g, in.damping) & Finite(out[i]);
    }
    return proved;
}

// The compared number is the register's, so a distance exactly on the limit is decided too. An overflow does no harm: the
// register is beyond every finite float, as infinity is. A NaN in the points is refused; a NaN limit is within, as in the model.
bool Within24(const VxVector &a, const VxVector &b, float square, bool &out)
{
    const float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, x = dx * dx, y = dy * dy, z = dz * dz, d = z + y + x;
    out = !(d > square);
    return Fine(x, dx, dx) & Fine(y, dy, dy) & Fine(z, dz, dz);
}

// ---- Which one ------------------------------------------------------------------------------------------------------

// Does this thread round to nearest, keep denormals and trap nothing? The host decides that, so it is read every time.
inline bool PlainThread()
{
#if defined(_M_X64) || defined(__x86_64__)
    return (_mm_getcsr() & 0xffc0) == 0x1f80;          // MXCSR: flush to zero, rounding, all masked, denormals are zeros
#elif defined(_M_ARM64)
    return (_ReadStatusReg(ARM64_FPCR) & 0x1c09f07) == 0;
#elif defined(__aarch64__)
#if defined(__clang__)
    const auto fpcr = __builtin_arm_rsr64("fpcr");
#else
    const auto fpcr = __builtin_aarch64_get_fpcr();
#endif
    return (fpcr & 0x1c09f07) == 0;                    // FPCR: flush to zero, rounding, traps; the other ways of Arm's FEAT_AFP
#else
    return false;
#endif
}

// Read the control once. A successful check needs no scalar context.
class MovementControl
{
public:
    int Precision() const
    {
#if VXMATH_ENABLE_X87_EMULATION && defined(X87_KERNELS) && FLT_EVAL_METHOD == 0 && !defined(__FAST_MATH__)
        // Only nearest rounding with explicit 24- or 64-bit precision.
        switch (m_Word & 0x0f00)
        {
        case 0x0000: return PlainThread() ? 24 : 0;
        case 0x0300: return PlainThread() ? 64 : 0;
        }
#endif
        return 0;
    }

    VxScalarContext Scalar() const
    {
        VxScalarContext context;
#if VXMATH_ENABLE_X87_EMULATION
        VxFloatInitContext(context, m_Word);
#else
        VxScalarInitContext(context);
#endif
        return context;
    }

private:
#if VXMATH_ENABLE_X87_EMULATION
    const XWORD m_Word = VxGetFPUControlWord();
#endif
};
}

VxVector X87FollowStep(const X87Follow &in)
{
    VxVector out;
    const MovementControl control;
    const int bits = control.Precision();
    if (bits && (bits == 64 ? Follow64(in, out) : Follow24(in, out)))
        return out;
    VxScalarContext context = control.Scalar();
    return BlockScalar::Follow(context, in);
}

VxVector X87OrbitStep(const VxVector &position, const VxMatrix &rotation)
{
    VxVector out;
    const MovementControl control;
    const int bits = control.Precision();
    if (bits && (bits == 64 ? Orbit64(position, rotation, out) : Orbit24(position, rotation, out)))
        return out;
    VxScalarContext context = control.Scalar();
    return BlockScalar::RotateIdlePosition(context, position, rotation);
}

VxVector X87FlyAwayStep(const X87Flight &in)
{
    VxVector out;
    const MovementControl control;
    const int bits = control.Precision();
    if (bits && (bits == 64 ? FlyAway64(in, out) : FlyAway24(in, out)))
        return out;
    VxScalarContext context = control.Scalar();
    return BlockScalar::Flight(context, in);
}

VxVector X87ChaseStep(const X87Flight &in)
{
    VxVector out;
    const MovementControl control;
    const int bits = control.Precision();
    if (bits && (bits == 64 ? Chase64(in, out) : Chase24(in, out)))
        return out;
    VxScalarContext context = control.Scalar();
    return BlockScalar::Chase(context, in);
}

bool X87WithinSquare(const VxVector &a, const VxVector &b, float square)
{
    bool out;
    const MovementControl control;
    const int bits = control.Precision();
    if (bits && (bits == 64 ? Within64(a, b, square, out) : Within24(a, b, square, out)))
        return out;
    VxScalarContext context = control.Scalar();
    return BlockScalar::IsWithinSquare(context, a, b, square);
}
