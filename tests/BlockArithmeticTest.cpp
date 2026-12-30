#include "VxMath.h"
#include "../CheckedMovement.h"

#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

#if CKBB_CHECK_MOVEMENT
static bool Same(float a, float b)
{
    return std::memcmp(&a, &b, sizeof(float)) == 0;
}

// Check every accepted result, including signed zeros. Count which
// expressions were exercised so a disabled shortcut cannot pass silently.
static bool Check(const VxVector &a, const VxVector &b, const VxVector &old,
                  float force, float time, float drag, unsigned &used)
{
    const MovementContext math;
    bool within;
    if (math.TryWithin(a, b, force, within))
    {
        used |= 1;
        const auto x = math.Load(b.x) - a.x, y = math.Load(b.y) - a.y, z = math.Load(b.z) - a.z;
        if (within != !(z * z + y * y + x * x > force))
            return false;
    }

    VxVector result;
    if (math.TryRadius(a, result))
    {
        used |= 2;
        const auto x = math.Load(a.x), y = math.Load(a.y), z = math.Load(a.z);
        const auto length = (z * z + y * y + x * x).SquareRoot();
        for (int i = 0; i < 3; ++i)
        {
            auto half = (1.0f / length) * a[i];
            if (i != 2)
                half = math.Load(half.ToFloat());
            if (!Same(result[i], length == 2.0f ? a[i] : (half + half).ToFloat()))
                return false;
        }
    }

    if (math.TryFlyAway(a, old, b, drag, force, result))
    {
        used |= 4;
        for (int i = 0; i < 3; ++i)
        {
            const auto p = math.Load(a[i]);
            auto distance = p - b[i];
            if (i != 0)
                distance = math.Load(distance.ToFloat());
            if (!Same(result[i], ((p - old[i]) * drag + distance * force + p).ToFloat()))
                return false;
        }
    }

    float value;
    if (math.TryFollow(b.x, a.x, old.x, force, time, drag, value))
    {
        used |= 8;
        const auto p = math.Load(a.x);
        if (!Same(value, ((b.x - p) * force * time + (p - old.x) * drag + p).ToFloat()))
            return false;
    }
    if (math.TryDynamic(time, a.x, b.x, old.x, force, a.y, drag, value))
    {
        used |= 16;
        const float scaled = (math.Load(time) * 0.001f * force).ToFloat();
        if (!Same(value, ((math.Load(b.x) - old.x) * scaled + math.Load(a.y) * drag + a.x).ToFloat()))
            return false;
    }
    return true;
}

static bool Run(XWORD word)
{
    VxSetFPUControlWord(word);
    unsigned used = 0;
    std::mt19937 random(31);
    auto next = [&]() { return (int(random() % 65537) - 32768) * 0.001f; };
    for (int i = 0; i < 4096; ++i)
    {
        const VxVector a{next(), next(), next()}, b{next(), next(), next()}, old{next(), next(), next()};
        const float force = next(), time = next(), drag = next();
        if (!Check(a, b, old, force, time, drag, used))
        {
            std::fprintf(stderr, "Random case %d failed\n", i);
            return false;
        }
    }
    using F = std::numeric_limits<float>;
    for (float x : {0.0f, -0.0f, 2.0f, 0x1p-24f, 0x1p24f, F::denorm_min(), (F::min)(), (F::max)(),
                    F::infinity(), F::quiet_NaN()})
    {
        if (!Check({x, -0.0f, 0}, {0, 0, 0}, {-x, x, x}, x, x, x, used))
            return false;
    }
    if (word != 0x007f && word != 0x037f)
        return used == 0;
    if (word == 0x037f)
    {
        // An exact threshold and a halfway store both require fallback.
        const MovementContext math;
        bool within;
        float value;
        if (math.TryWithin({1, 0, 0}, {0, 0, 0}, 1, within) ||
            math.TryFollow(1, 1, 0, 0, 1, 0x1p-24f, value))
            return false;
    }
#if (defined(_M_X64) || defined(__x86_64__)) && !defined(__FAST_MATH__) && !defined(_M_FP_FAST)
    if ((_mm_getcsr() & 0xffc0) == 0x1f80 && FLT_EVAL_METHOD == 0)
        return used == 31;
#endif
    return true;
}
#endif

int main()
{
#if !CKBB_CHECK_MOVEMENT
    return 77;
#else
    const XWORD saved = VxGetFPUControlWord();
    for (XWORD word : {0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f})
    {
        if (!Run(word))
        {
            VxSetFPUControlWord(saved);
            std::fprintf(stderr, "Movement mismatch at control %04x\n", word);
            return 1;
        }
    }
    VxSetFPUControlWord(saved);
    return 0;
#endif
}
