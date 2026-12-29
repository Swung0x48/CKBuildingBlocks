#include "../../tests/PositionBehaviorTest.h"

CKERROR CreateSetDynamicPositionProto(CKBehaviorPrototype **prototype);
int SetDynamicPosition(const CKBehaviorContext &call);

static bool CheckDynamicPosition(CKBehaviorContext &call, CK3dEntity *target, CK3dEntity *object)
{
    const VxVector goal(1.0f, -4.0f, 9.0f);
    object->SetPosition(&goal);
    float parameters[] = {7.0f, 3.0f, 11.0f, 0.5f, 0.25f, 0.75f, 0.0f, 0.5f, -0.25f};
    for (int i = 0; i < 9; ++i)
        CHECK_BEHAVIOR(call.Behavior->GetInputParameter(i + 1)->GetRealSource()->SetValue(&parameters[i]) == CK_OK);

    // Rounding the time step before multiplying by 7 changes X on the first update.
    call.DeltaTime = 4.16666651f;
    CHECK_BEHAVIOR(SetDynamicPosition(call) == CKBR_ACTIVATENEXTFRAME);
    const VxVector expected[] = {
        VxVector(0.0291666668f, -0.0562500022f, 0.423958331f),
        VxVector(0.0720659718f, -0.125859380f, 1.14645398f),
        VxVector(0.120580368f, -0.197938487f, 2.05973816f),
        VxVector(0.170487300f, -0.269734025f, 3.07425499f),
        VxVector(0.219634891f, -0.340561241f, 4.11819744f),
        VxVector(0.266969323f, -0.410261035f, 5.13636208f)
    };
    for (int frame = 0; frame < 6; ++frame)
    {
        CHECK_BEHAVIOR(SetDynamicPosition(call) == CKBR_ACTIVATENEXTFRAME);
        VxVector position;
        target->GetPosition(&position);
        for (int i = 0; i < 3; ++i)
            CHECK_BEHAVIOR(position[i] == expected[frame][i]);
    }
    return true;
}

int main()
{
    return RunPositionBehaviorTest(CreateSetDynamicPositionProto, CheckDynamicPosition);
}
