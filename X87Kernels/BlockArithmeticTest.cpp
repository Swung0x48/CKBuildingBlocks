#include "BlockScalar.h"
#include "Movement.h"
#include "VxFPUControlWord.h"

#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

static bool Same(const VxVector &a, const VxVector &b)
{
    return std::memcmp(&a, &b, sizeof(VxVector)) == 0;
}

static bool Check(const VxVector &a, const VxVector &b, float scale)
{
    VxScalarContext context;
    VxScalarInitContext(context);
    VxMatrix matrix = VxMatrix::Identity();
    matrix[1][0] = 0.001f;
    matrix[0][1] = -0.001f;
    const X87Follow follow = {scale, a, b, a, b, b, a};
    const X87Flight flight = {a, b, VxVector(1, -2, 3), 0.9f, scale, 0.016f};
    TTMovementStep step;
    return Same(step.Follow(follow), BlockScalar::Follow(context, follow)) &&
           Same(step.Orbit(a, matrix), BlockScalar::RotateIdlePosition(context, a, matrix)) &&
           Same(step.Flight(flight), BlockScalar::Flight(context, flight)) &&
           Same(step.Chase(flight), BlockScalar::Chase(context, flight)) &&
           step.Within(a, b, scale) == BlockScalar::IsWithinSquare(context, a, b, scale);
}

int main()
{
    using F = std::numeric_limits<float>;
    const XWORD initial = VxGetFPUControlWord();
    for (XWORD word : {0x007f, 0x027f, 0x037f, 0x077f, 0x0b7f, 0x0f7f})
    {
        VxSetFPUControlWord(word);
        std::mt19937 values(31);
        auto next = [&]() { return (static_cast<int>(values() % 65537) - 32768) * 0.001f; };
        for (int i = 0; i < 1024; ++i)
        {
            const VxVector a(next(), next(), next());
            const VxVector b(next(), next(), next());
            if (!Check(a, b, next()))
            {
                std::fprintf(stderr, "Movement mismatch at control %x case %d\n", word, i);
                VxSetFPUControlWord(initial);
                return 1;
            }
        }
        for (float x : {0.0f, -0.0f, 2.0f, F::denorm_min(), F::min(), F::max(), F::infinity(), F::quiet_NaN()})
        {
            if (!Check(VxVector(x, 0, -0.0f), VxVector(0, 0, 0), x))
            {
                std::fprintf(stderr, "Boundary mismatch at control %x for %g\n", word, x);
                VxSetFPUControlWord(initial);
                return 1;
            }
        }
    }
    VxSetFPUControlWord(initial);
    return 0;
}
