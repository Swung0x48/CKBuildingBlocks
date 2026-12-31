#include "../../tests/BehaviorTest.h"

#include <math.h>

float noise3(CKContext *, const VxVector &);

static bool TestNoise(CKContext *&first, CKContext *second)
{
    first->SetRandomSeed(10);
    second->SetRandomSeed(10);
    const VxVector point(.125f, .75f, 1.25f);
    const float a = noise3(first, point);
    const float b = noise3(second, point);
    CHECK_BEHAVIOR(isfinite(a) && a == b);

    // The legacy table draws six values per entry and shuffles 255 times.
    second->SetRandomSeed(10);
    for (int i = 0; i < 256 * 6 + 255; ++i)
        second->Random();
    CHECK_BEHAVIOR(first->Random() == second->Random());

    second->SetRandomSeed(1);
    noise3(second, VxVector(.25f, .5f, .75f));
    CHECK_BEHAVIOR(second->Random() == 41);

    const CKERROR closed = CKCloseContext(first);
    first = NULL;
    CHECK_BEHAVIOR(closed == CK_OK);
    CHECK_BEHAVIOR(noise3(second, point) == b);
    CHECK_BEHAVIOR(CKCreateContext(&first, NULL, 0, 0) == CK_OK && first);
    first->SetRandomSeed(10);
    CHECK_BEHAVIOR(noise3(first, point) == a);
    return true;
}

static bool TestNoiseContexts(CKContext *&context)
{
    return CheckContextPair(context, TestNoise);
}

int main()
{
    return RunBehaviorTest(TestNoiseContexts);
}
