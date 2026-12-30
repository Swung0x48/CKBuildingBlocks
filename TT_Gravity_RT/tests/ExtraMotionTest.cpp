#include "../../tests/PositionBehaviorTest.h"

#include <math.h>
#include <string.h>

CKERROR CreateExtraProto(CKBehaviorPrototype **prototype);
int Extra(const CKBehaviorContext &call);

static bool CheckExtra(CKBehaviorContext &call, CK3dEntity *target, CK3dEntity *ball)
{
    CKContext *context = call.Context;
    CKLevel *level = CKLevel::Cast(context->CreateObject(CKCID_LEVEL));
    CHECK_BEHAVIOR(level);
    context->SetCurrentLevel(level);
    CHECK_BEHAVIOR(context->GetCurrentScene());
    CKBehavior *behavior = call.Behavior;
    int count = 7;
    CKBOOL flying = TRUE;
    CHECK_BEHAVIOR(behavior->GetInputParameter(1)->GetRealSource()->SetValue(&count) == CK_OK);
    CHECK_BEHAVIOR(behavior->GetInputParameter(12)->GetRealSource()->SetValue(&flying) == CK_OK);
    float parameters[] = {1.0f, 1.0f, 0.0f, 2.0f, 0.5f, 0.5f, 0.5f, 0.0f, 1000.0f};
    for (int i = 0; i < 9; ++i)
        CHECK_BEHAVIOR(behavior->GetInputParameter(i + 2)->GetRealSource()->SetValue(&parameters[i]) == CK_OK);

    CK3dEntity *points[8];
    const VxVector orbit(3.0f, 4.0f, 0.0f);
    for (int i = 0; i <= count; ++i)
    {
        char name[] = "Extra_Points_0Ball0";
        name[18] = (char)('0' + i);
        points[i] = CK3dEntity::Cast(context->CreateObject(CKCID_3DOBJECT, name));
        CK3dEntity *frame = CK3dEntity::Cast(context->CreateObject(CKCID_3DOBJECT, "Frame"));
        CKBehavior *script = CKBehavior::Cast(context->CreateObject(CKCID_BEHAVIOR));
        CHECK_BEHAVIOR(points[i] && frame && script);
        CHECK_BEHAVIOR(points[i]->SetParent(target) && frame->SetParent(points[i]));
        script->SetType(CKBEHAVIORTYPE_SCRIPT);
        CHECK_BEHAVIOR(frame->AddScript(script) == CK_OK);
        points[i]->SetPosition(&orbit);
    }

    // The squared distance exceeds 1 but would round to 1 in a float.
    call.DeltaTime = 500.0f;
    VxVector position(1.0f, 1.0f / 8192.0f, 0.0f);
    ball->SetPosition(&position);
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);
    CHECK_BEHAVIOR(!behavior->IsOutputActive(0));
    points[1]->GetPosition(&position);
    CHECK_BEHAVIOR(position.x == 1.2f && position.y == 1.6f && position.z == 0.0f);

    float speed = 1.0f;
    CHECK_BEHAVIOR(behavior->GetInputParameter(4)->GetRealSource()->SetValue(&speed) == CK_OK);
    // Track each orbit independently, including the repeated last axis.
    const VxVector axes[] = {
        VxVector(0, 1, 0), VxVector(0, 0, 1), VxVector(1, 0, 0),
        VxVector(0.5f, 0.5f, 0.707f), VxVector(0.707f, -0.707f, 0),
        VxVector(-0.5f, -0.5f, 0.707f), VxVector(-0.5f, -0.5f, 0.707f)
    };
    VxMatrix rotation[7];
    VxVector expected[7];
    for (int i = 0; i < count; ++i)
    {
        Vx3DMatrixFromRotation(rotation[i], axes[i], 0.5f);
        expected[i] = position;
    }
    for (int frame = 0; frame < 64; ++frame)
    {
        CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);
        CHECK_BEHAVIOR(!behavior->IsOutputActive(0));
        for (int i = 0; i < count; ++i)
        {
            const VxVector p = Rotate(rotation[i], expected[i]);
            const double x = p.x, y = p.y, z = p.z;
            const double scale = 2.0 / sqrt(z * z + y * y + x * x);
            expected[i].Set((float)(x * scale), (float)(y * scale), (float)(z * scale));
            points[i + 1]->GetPosition(&position);
            CHECK_BEHAVIOR(position == expected[i]);
        }
    }

    // At distance 2 + 2^-23 only X retains the half ulp through the addition.
    const float start = 1.0f + 1.0f / 8388608.0f;
    position.Set(start, start, start);
    for (int i = 1; i <= count; ++i)
        points[i]->SetPosition(&position);
    // An unordered distance comparison activates the extra as well.
    const unsigned invalid = 0x7fc00000u;
    float radius;
    memcpy(&radius, &invalid, sizeof(radius));
    CHECK_BEHAVIOR(behavior->GetInputParameter(2)->GetRealSource()->SetValue(&radius) == CK_OK);
    position.Set(-1.0f, 4.1f, -1.0f);
    ball->SetPosition(&position);
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME && behavior->IsOutputActive(0));
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);
    points[1]->GetPosition(&position);
    CHECK_BEHAVIOR(position.x == 3.0f + 1.0f / 4194304.0f && position.y == 3.0f && position.z == 3.0f);
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);

    position.Set(11.0f, 3.0f, 3.0f);
    ball->SetPosition(&position);
    const float x[] = {6.0f, 8.75f, 10.6875f, 11.734375f, 12.07421875f, 11.9755859375f};
    const float yz[] = {4.0f, 4.25f, 4.0625f, 3.703125f, 3.34765625f, 3.0830078125f};
    for (int frame = 0; frame < 6; ++frame)
    {
        CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);
        CHECK_BEHAVIOR(!behavior->IsOutputActive(1));
        points[1]->GetPosition(&position);
        CHECK_BEHAVIOR(position.x == x[frame] && position.y == yz[frame] && position.z == yz[frame]);
    }

    // Hit is tested before motion. Ready follows on the next execution.
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME);
    CHECK_BEHAVIOR(behavior->IsOutputActive(1) && !behavior->IsOutputActive(2));
    int hits = 0;
    behavior->GetOutputParameterValue(0, &hits);
    CHECK_BEHAVIOR(hits == count);
    CHECK_BEHAVIOR(Extra(call) == CKBR_ACTIVATENEXTFRAME && behavior->IsOutputActive(2));
    return true;
}

int main()
{
    return RunPositionBehaviorTest(CreateExtraProto, CheckExtra);
}
