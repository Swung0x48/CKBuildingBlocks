#include "../../tests/BehaviorTest.h"
#include "../Behaviors/perlin.h"

#include <math.h>

CKERROR CreateRandomProto(CKBehaviorPrototype **);
int Random(const CKBehaviorContext &);

static bool TestRandom(CKContext *&first, CKContext *second)
{
    first->SetRandomSeed(1);
    second->SetRandomSeed(1);
    const float a = PerlinNoise1D(first, .375f, 2, 2, 3);
    const float b = PerlinNoise1D(second, .375f, 2, 2, 3);
    CHECK_BEHAVIOR(isfinite(a) && a == b);

    // The legacy table draws six values per entry and shuffles 255 times.
    second->SetRandomSeed(1);
    for (int i = 0; i < 256 * 6 + 255; ++i)
        second->Random();
    CHECK_BEHAVIOR(first->Random() == second->Random());

    second->SetRandomSeed(1);
    PerlinNoise1D(second, .25f, 2, 2, 4);
    CHECK_BEHAVIOR(second->Random() == 41);

    const CKERROR closed = CKCloseContext(first);
    first = NULL;
    CHECK_BEHAVIOR(closed == CK_OK);
    CHECK_BEHAVIOR(PerlinNoise1D(second, .375f, 2, 2, 3) == b);
    CHECK_BEHAVIOR(CKCreateContext(&first, NULL, 0, 0) == CK_OK && first);
    first->SetRandomSeed(1);
    CHECK_BEHAVIOR(PerlinNoise1D(first, .375f, 2, 2, 3) == a);

    CKBehaviorPrototype *prototype = NULL;
    CHECK_BEHAVIOR(CreateRandomProto(&prototype) == CK_OK && prototype);
    CKBehavior *behavior = static_cast<CKBehavior *>(first->CreateObject(CKCID_BEHAVIOR, (CKSTRING)"random"));
    const bool ready = behavior && behavior->InitFromPrototype(prototype) == CK_OK;
    delete prototype;
    CHECK_BEHAVIOR(ready && behavior->GetInputParameter(0) && behavior->GetInputParameter(1));

    CKParameterLocal *low = first->CreateCKParameterLocal((CKSTRING)"minimum", CKPGUID_FLOAT);
    CKParameterLocal *high = first->CreateCKParameterLocal((CKSTRING)"maximum", CKPGUID_FLOAT);
    CHECK_BEHAVIOR(low && high);
    const float minimum = -2, maximum = 3;
    CHECK_BEHAVIOR(low->SetValue(&minimum) == CK_OK);
    CHECK_BEHAVIOR(high->SetValue(&maximum) == CK_OK);
    CHECK_BEHAVIOR(behavior->GetInputParameter(0)->SetDirectSource(low) == CK_OK);
    CHECK_BEHAVIOR(behavior->GetInputParameter(1)->SetDirectSource(high) == CK_OK);

    CKBehaviorContext call = {};
    call.Context = first;
    call.Behavior = behavior;
    call.ParameterManager = first->GetParameterManager();
    first->SetRandomSeed(1);
    second->SetRandomSeed(1);
    CHECK_BEHAVIOR(Random(call) == CKBR_OK);
    float result = 0;
    CHECK_BEHAVIOR(behavior->GetOutputParameterValue(0, &result) == CK_OK);
    CHECK_BEHAVIOR(fabsf(result - (-2 + 41 * 5.0f / 32767.0f)) < 1e-6f);
    CHECK_BEHAVIOR(first->Random() == 18467);
    CHECK_BEHAVIOR(second->Random() == 41);
    return true;
}

static bool TestRandomContexts(CKContext *&context)
{
    return CheckContextPair(context, TestRandom);
}

int main()
{
    return RunBehaviorTest(TestRandomContexts);
}
