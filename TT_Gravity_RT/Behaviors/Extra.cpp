/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		              TT Extra
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "VxScalar.h"
#include "ExtraState.h"
#include "../../X87Kernels/Movement.h"

#define TERRATOOLS_GUID CKGUID(0x56495254, 0x4f4f4c53)

CKObjectDeclaration *FillBehaviorExtraDecl();
CKERROR CreateExtraProto(CKBehaviorPrototype **pproto);
int Extra(const CKBehaviorContext &behcontext);
CKERROR ExtraCallBack(const CKBehaviorContext &behcontext);

CKObjectDeclaration *FillBehaviorExtraDecl()
{
    CKObjectDeclaration *od = CreateCKObjectDeclaration("TT Extra");
    od->SetDescription("Manages the Powerball extras.");
    od->SetCategory("TT Gravity");
    od->SetType(CKDLL_BEHAVIORPROTOTYPE);
    od->SetGuid(CKGUID(0x36106bd9, 0x51813906));
    od->SetAuthorGuid(TERRATOOLS_GUID);
    od->SetAuthorName("Terratools");
    od->SetVersion(0x00010000);
    od->SetCreationFunction(CreateExtraProto);
    od->SetCompatibleClassId(CKCID_3DENTITY);
    return od;
}

CKERROR CreateExtraProto(CKBehaviorPrototype **pproto)
{
    CKBehaviorPrototype *proto = CreateCKBehaviorPrototype("TT Extra");
    if (!proto) return CKERR_OUTOFMEMORY;

    proto->DeclareInput("On");
    proto->DeclareInput("Off");
    proto->DeclareInput("Initialize");

    proto->DeclareOutput("Activated");
    proto->DeclareOutput("Hit");
    proto->DeclareOutput("Ready");

    proto->DeclareInParameter("Ball", CKPGUID_3DENTITY);
    proto->DeclareInParameter("Number of Smallballs", CKPGUID_INT, "6");
    proto->DeclareInParameter("Activationdistance", CKPGUID_FLOAT, "2");
    proto->DeclareInParameter("Extra_Points CollDistance", CKPGUID_FLOAT, "2");
    proto->DeclareInParameter("Rotationspeed", CKPGUID_FLOAT, "5");
    proto->DeclareInParameter("Awayforce", CKPGUID_FLOAT, "50");
    proto->DeclareInParameter("Awaydamping", CKPGUID_FLOAT, "0.5");
    proto->DeclareInParameter("Force", CKPGUID_FLOAT, "0.06");
    proto->DeclareInParameter("Damping", CKPGUID_FLOAT, "0.9");
    proto->DeclareInParameter("Forcewidth", CKPGUID_FLOAT, "0.06");
    proto->DeclareInParameter("Flyawaytime", CKPGUID_FLOAT, "1000.0");
    proto->DeclareInParameter("Hitframegroup", CKPGUID_GROUP);
    proto->DeclareInParameter("Flying Extra?", CKPGUID_BOOL, "FALSE");
    proto->DeclareInParameter("Exactness Framedelay", CKPGUID_INT, "2");

    proto->DeclareOutParameter("Current Hits", CKPGUID_INT, "0");

    proto->DeclareLocalParameter("Activationstatus", CKPGUID_BOOL, "FALSE");
    proto->DeclareLocalParameter("Smallballlist", CKPGUID_VOIDBUF);
    proto->DeclareLocalParameter("Shadowobject", CKPGUID_3DENTITY);
    proto->DeclareLocalParameter("Centerobject", CKPGUID_3DENTITY);
    proto->DeclareLocalParameter("Status", CKPGUID_INT, "-1");
    proto->DeclareLocalParameter("Initialized", CKPGUID_BOOL, "FALSE");
    proto->DeclareLocalParameter("Timecounter", CKPGUID_FLOAT, "0");
    proto->DeclareLocalParameter("Ballcounter", CKPGUID_INT, "0");
    proto->DeclareLocalParameter("Timevalue", CKPGUID_FLOAT, "0");
    proto->DeclareLocalParameter("Next Check", CKPGUID_INT, "0");
    proto->DeclareLocalParameter("Away Positionsave", CKPGUID_VECTOR);

    proto->DeclareSetting("Exactness?", CKPGUID_BOOL, "TRUE");

    proto->SetFlags(CK_BEHAVIORPROTOTYPE_NORMAL);
    proto->SetFunction(Extra);

    proto->SetBehaviorFlags(CKBEHAVIOR_TARGETABLE);
    proto->SetBehaviorCallbackFct(ExtraCallBack);

    *pproto = proto;
    return CK_OK;
}

#define ON 0
#define OFF 1
#define INITIALIZE 2

#define ACTIVATED 0
#define HIT 1
#define READY 2

#define BALL 0
#define NUM_SMALLBALLS 1
#define ACTIVATION_DISTANCE 2
#define EXTRA_POINTS_COLLDISTANCE 3
#define ROTATION_SPEED 4
#define AWAY_FORCE 5
#define AWAY_DAMPING 6
#define FORCE 7
#define DAMPING 8
#define FORCE_WIDTH 9
#define FLYAWAY_TIME 10
#define HIT_FRAME_GROUP 11
#define FLYING_EXTRA 12
#define EXACTNESS_FRAME_DELAY 13
#define CURRENT_HITS 14

#define ACTIVATION_STATUS 0
#define SMALLBALL_LIST 1
#define SHADOW_OBJECT 2
#define CENTER_OBJECT 3
#define STATUS 4
#define INITIALIZED 5
#define TIME_COUNTER 6
#define BALL_COUNTER 7
#define TIME_VALUE 8
#define NEXT_CHECK 9
#define AWAY_POSITION_SAVE 10
#define EXACTNESS 11

typedef enum ExtraState
{
    EXTRA_IDLE = 0,
    EXTRA_ACTIVATED = 1,
    EXTRA_HIT = 2,
    EXTRA_END = 3,
    EXTRA_NONE = -1
} ExtraState;

#ifdef RECK2_SITE
// A site runs only with all inputs off. Its operand follows the current buffer
// through parameter moves and resizes.
static TTExtra::SmallBalls *GetSmallBalls(CKBehavior *beh)
{
    reck2::blocks::BufferLocal local;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &local);
    if (local.size != sizeof(TTExtra::SmallBalls))
        return nullptr;
    auto *data = static_cast<TTExtra::SmallBalls *>(local.data);
    return data && data->Valid(local.owner) ? data : nullptr;
}
#else
static TTExtra::SmallBalls *GetSmallBalls(CKBehavior *beh)
{
    return TTExtra::SmallBalls::Get(beh->GetLocalParameter(SMALLBALL_LIST), beh->GetID());
}

const char *indices[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
static_assert(sizeof(indices) / sizeof(indices[0]) == TTExtra::SmallBalls::Capacity);

static VxScalar Difference(VxScalarContext &arithmetic, float first, float second)
{
    return VxScalarSubtract(arithmetic, VxScalarLoad(arithmetic, first), VxScalarLoad(arithmetic, second));
}

CK3dEntity *GetChildOfTarget(int prefixLength, const char *name, CK3dEntity *target)
{
    if (!target || !name || name[0] == '\0')
        return NULL;

    CK3dEntity *result = NULL;

    const CKDWORD length = (int)strlen(name);
    const int count = target->GetChildrenCount();
    for (int i = 0; i < count; ++i)
    {
        CK3dEntity *child = target->GetChild(i);
        CKSTRING childName = child->GetName();
        if (!childName)
            continue;
        if ((int)strlen(childName) <= prefixLength)
            continue;
        childName += prefixLength;
        if (strncmp(name, childName, length) == 0)
        {
            result = child;
            break;
        }
    }

    return result;
}

int DestroyExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    auto *smallBalls = GetSmallBalls(beh);
    if (smallBalls)
    {
        CKScene *scene = context->GetCurrentScene();
        if (!scene)
            return CKBR_PARAMETERERROR;

        for (int i = 0; i < smallBalls->count; ++i)
        {
            auto *entity = smallBalls->items[i].Resolve(context);
            if (!entity)
                continue;
            CK3dEntity *child = entity->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("4Script not found %s", child->GetName());
            }

            child = entity->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("5Script not found %s", child->GetName());
            }

            entity->Show();
        }
        TTExtra::SmallBalls::Set(beh->GetLocalParameter(SMALLBALL_LIST), {});
    }

    return CKBR_OK;
}

int ResetExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    if (DestroyExtra(behcontext) != CKBR_OK)
        return CKBR_PARAMETERERROR;

    CKBOOL initialized = FALSE;
    beh->SetLocalParameterValue(INITIALIZED, &initialized);

    ExtraState status = EXTRA_NONE;
    beh->SetLocalParameterValue(STATUS, &status);

    return CKBR_OK;
}

int InitializeExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    CKScene *scene = context->GetCurrentScene();
    if (!scene)
        return CKBR_PARAMETERERROR;

    ExtraState status;
    beh->GetLocalParameterValue(STATUS, &status);

    auto *smallBalls = GetSmallBalls(beh);

    if (status == EXTRA_NONE)
    {
        if (smallBalls)
            TTExtra::SmallBalls::Set(beh->GetLocalParameter(SMALLBALL_LIST), {});
    }
    else if (status == EXTRA_ACTIVATED)
    {
        if (ResetExtra(behcontext) != CKBR_OK)
            return CKBR_PARAMETERERROR;
    }
    else if (smallBalls)
    {
        return CKBR_OK;
    }

    int smallBallCount;
    beh->GetInputParameterValue(NUM_SMALLBALLS, &smallBallCount);
    if (smallBallCount <= 0)
        smallBallCount = 1;
    if (smallBallCount > TTExtra::SmallBalls::Capacity)
        smallBallCount = TTExtra::SmallBalls::Capacity;

    beh->SetLocalParameterValue(BALL_COUNTER, &smallBallCount);

    CK3dEntity *target = (CK3dEntity *)beh->GetTarget();
    if (!target)
        return CKBR_OWNERERROR;

    CKBOOL flyingExtra;
    beh->GetInputParameterValue(FLYING_EXTRA, &flyingExtra);

    CK3dEntity *floor = GetChildOfTarget(14, "Floor", target);
    CK3dEntity *ball0 = GetChildOfTarget(14, "Ball0", target);

    if (!flyingExtra && !floor)
    {
        context->OutputToConsole("There is no Floorglowobject in hirachy!", FALSE);
        if (!ball0)
            context->OutputToConsole("There is no Centerbillboard in hirachy!", FALSE);
        return CKBR_PARAMETERERROR;
    }

    if (!ball0)
    {
        if (!floor)
            context->OutputToConsole("There is no Floorglowobject in hirachy!", FALSE);
        context->OutputToConsole("There is no Centerbillboard in hirachy!", FALSE);
        return CKBR_PARAMETERERROR;
    }

    beh->SetLocalParameterObject(SHADOW_OBJECT, floor);
    beh->SetLocalParameterObject(CENTER_OBJECT, ball0);

    if (floor)
    {
        scene->DeActivate(floor);
        floor->Show(CKHIDE);
    }

    CK3dEntity *child = ball0->GetChild(0);
    if (!child)
    {
        context->OutputToConsole("There is no Frame at Centerbillboard.", FALSE);
        return CKBR_PARAMETERERROR;
    }
    CKBehavior *script = child->GetScript(0);
    if (!script)
    {
        context->OutputToConsole("There is no Script at Centerbillboard frame.", FALSE);
        return CKBR_PARAMETERERROR;
    }
    scene->DeActivate(script);
    ball0->Show(CKHIDE);

    float force;
    float forceWidth;
    beh->GetInputParameterValue(FORCE, &force);
    beh->GetInputParameterValue(FORCE_WIDTH, &forceWidth);

    // 0x10001C95: every step is stored.
    VxScalarContext arithmetic;
    VxScalarInitContext(arithmetic);
    forceWidth = VxScalarStore(arithmetic, VxScalarDivide(arithmetic, VxScalarLoad(arithmetic, forceWidth),
                                                          VxScalarLoad(arithmetic, (int32_t)smallBallCount)));
    force = VxScalarStore(arithmetic, Difference(arithmetic, force, forceWidth));

    TTExtra::SmallBalls balls{};
    balls.owner = beh->GetID();
    balls.count = smallBallCount;
    for (int i = 0; i < smallBallCount; ++i)
    {
        CK3dEntity *ball = GetChildOfTarget(18, indices[i], target);
        if (!ball)
        {
            context->OutputToConsole("Missing one or more Billboards.", FALSE);
            return CKBR_PARAMETERERROR;
        }

        child = ball->GetChild(0);
        if (!child)
        {
            context->OutputToConsole("There is no Frame at one of the Billboards.", FALSE);
            return CKBR_PARAMETERERROR;
        }

        script = child->GetScript(0);
        if (!script)
        {
            context->OutputToConsole("There is no Script at one of the Billboardframes.", FALSE);
            return CKBR_PARAMETERERROR;
        }

        scene->DeActivate(script);
        ball->Show(CKHIDE);

        VxVector pos;
        ball->GetPosition(&pos);

        force = VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, forceWidth),
                                                      VxScalarLoad(arithmetic, force)));
        auto &item = balls.items[i];
        const CKObjectHandle handle = context->GetObjectHandle(ball->GetID());
        item.ball = handle.Id;
        item.lifetime = handle.Lifetime;
        item.position = pos;
        item.force = force;
        item.flag = TRUE;

        script->Activate(FALSE, FALSE);
    }

    TTExtra::SmallBalls::Set(beh->GetLocalParameter(SMALLBALL_LIST), balls);

    float flyawayTime;
    beh->GetInputParameterValue(FLYAWAY_TIME, &flyawayTime);
    beh->SetLocalParameterValue(TIME_COUNTER, &flyawayTime);

    CKBOOL initialized = TRUE;
    beh->SetLocalParameterValue(INITIALIZED, &initialized);

    status = EXTRA_IDLE;
    beh->SetLocalParameterValue(STATUS, &status);

    return CKBR_OK;
}

int ActivateExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    auto *smallBalls = GetSmallBalls(beh);
    if (!smallBalls)
        return CKBR_PARAMETERERROR;

    CKScene *scene = context->GetCurrentScene();
    if (!scene)
        return CKBR_PARAMETERERROR;

    CKBOOL flyingExtra;
    beh->GetInputParameterValue(FLYING_EXTRA, &flyingExtra);
    CK3dEntity *shadowObject = (CK3dEntity *)beh->GetLocalParameterObject(SHADOW_OBJECT);
    CK3dEntity *centerObject = (CK3dEntity *)beh->GetLocalParameterObject(CENTER_OBJECT);

    if (centerObject)
        centerObject->Show();

    if (shadowObject && !flyingExtra)
        shadowObject->Show();

    for (int i = 0; i < smallBalls->count; ++i)
    {
        auto *entity = smallBalls->items[i].Resolve(context);
        if (!entity)
            return CKBR_PARAMETERERROR;
        CK3dEntity *child = entity->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->Activate(script, TRUE);
            else
                context->OutputToConsoleEx("8Script not found %s", child->GetName());
        }

        entity->Show();

        child = entity->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->Activate(script, TRUE);
            else
                context->OutputToConsoleEx("8Script not found %s", child->GetName());
        }
    }

    return CKBR_OK;
}

#endif

static ::CKContext *BallContext(CKContext *context)
{
#ifdef RECK2_SITE
    return context->real;
#else
    return context;
#endif
}

int ExecuteExtraOnIdle(const CKBehaviorContext &behcontext, TTExtra::SmallBalls &smallBalls)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    CK3dEntity *target = (CK3dEntity *)beh->GetTarget();
    if (!target)
        return CKBR_OWNERERROR;

    CK3dEntity *ball = (CK3dEntity *)beh->GetInputParameterObject(BALL);
    if (!ball)
        return CKBR_PARAMETERERROR;

    VxVector ballPos;
    ball->GetPosition(&ballPos);

    float activationDistance;
    beh->GetInputParameterValue(ACTIVATION_DISTANCE, &activationDistance);
    activationDistance = activationDistance * activationDistance;

    VxVector targetPos;
    target->GetPosition(&targetPos);

    TTMovementStep movement;
    if (!movement.Within(ballPos, targetPos, activationDistance))
    {
        float rotationSpeed;
        beh->GetInputParameterValue(ROTATION_SPEED, &rotationSpeed);

        float timeValue;
        beh->GetLocalParameterValue(TIME_VALUE, &timeValue);
        rotationSpeed *= timeValue;
        const XWORD control = VxGetFPUControlWord();

        VxVector pos;

        for (int i = 0; i < smallBalls.count; ++i)
        {
            auto &node = smallBalls.items[i];
            auto *entity = node.Resolve(BallContext(context));
            if (!entity)
                return CKBR_PARAMETERERROR;
            entity->GetPosition(&pos, target);
            const VxMatrix &mat = node.rotation.Get(i, rotationSpeed, control);
            const VxVector newPos = movement.Orbit(pos, mat);
            entity->SetPosition(&newPos, target);
        }
    }
    else
    {
        ExtraState status = EXTRA_ACTIVATED;
        beh->SetLocalParameterValue(STATUS, &status);

        CKBOOL flyingExtra;
        beh->GetInputParameterValue(FLYING_EXTRA, &flyingExtra);

        CK3dEntity *shadowObject = (CK3dEntity *)beh->GetLocalParameterObject(SHADOW_OBJECT);
        CK3dEntity *centerObject = (CK3dEntity *)beh->GetLocalParameterObject(CENTER_OBJECT);

        CKScene *scene = context->GetCurrentScene();
        if (!scene)
            return CKBR_PARAMETERERROR;

        if (shadowObject && !flyingExtra)
            shadowObject->Show(CKHIDE);

        if (centerObject)
        {
            CK3dEntity *child = centerObject->GetChild(0);
            CKBehavior *script = NULL;
            if (child)
            {
                script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("14Script not found %s", child->GetName());
            }
            centerObject->Show(CKHIDE);

            child = centerObject->GetChild(0);
            if (child)
            {
                script = child->GetScript(0);
                child->Show();
                if (script)
                    scene->Activate(script, TRUE);
                else
                    context->OutputToConsoleEx("15Script not found %s", child->GetName());
            }
        }

        for (int i = 0; i < smallBalls.count; ++i)
        {
            auto &node = smallBalls.items[i];
            auto *entity = node.Resolve(BallContext(context));
            if (!entity)
                return CKBR_PARAMETERERROR;
            entity->GetPosition(&node.position);
        }

        CKBOOL activated = TRUE;
        beh->SetOutputParameterValue(0, &activated);
        beh->ActivateOutput(ACTIVATED);
        ballPos.y -= 2.1f;
        beh->SetLocalParameterValue(AWAY_POSITION_SAVE, &ballPos);
    }

    return CKBR_OK;
}

int ExecuteExtraOnActivated(const CKBehaviorContext &behcontext, TTExtra::SmallBalls &smallBalls)
{
    CKBehavior *beh = behcontext.Behavior;

    VxVector awayPos;
    beh->GetLocalParameterValue(AWAY_POSITION_SAVE, &awayPos);
    awayPos.y -= 3.0f;

    float timeCount;
    beh->GetLocalParameterValue(TIME_COUNTER, &timeCount);
    timeCount -= behcontext.DeltaTime;

    if (!(timeCount > 0.0f)) // the original goes on only if greater: a NaN ends it
    {
        ExtraState status = EXTRA_HIT;
        beh->SetLocalParameterValue(STATUS, &status);
        return CKBR_OK;
    }

    beh->SetLocalParameterValue(TIME_COUNTER, &timeCount);

    float awayForce;
    beh->GetInputParameterValue(AWAY_FORCE, &awayForce);

    float awayDamping;
    beh->GetInputParameterValue(AWAY_DAMPING, &awayDamping);

    float timeValue;
    beh->GetLocalParameterValue(TIME_VALUE, &timeValue);
    awayForce *= timeValue;

    TTMovementStep movement;
    VxVector pos;
    for (int i = 0; i < smallBalls.count; ++i)
    {
        auto &node = smallBalls.items[i];
        auto *entity = node.Resolve(BallContext(behcontext.Context));
        if (!entity)
            return CKBR_PARAMETERERROR;
        VxVector oldPos = node.position;

        entity->GetPosition(&pos);
        node.position = pos;

        const VxVector newPos = movement.Flight({pos, oldPos, awayPos, awayDamping, awayForce, 0.0f});
        entity->SetPosition(&newPos);
    }

    return CKBR_OK;
}

int ExecuteExtraOnHit(const CKBehaviorContext &behcontext, TTExtra::SmallBalls &smallBalls)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    int ballCount;
    beh->GetLocalParameterValue(BALL_COUNTER, &ballCount);
    if (ballCount <= 0)
    {
        ExtraState status = EXTRA_END;
        beh->SetLocalParameterValue(STATUS, &status);
        beh->ActivateOutput(READY);
        return CKBR_OK;
    }

    CK3dEntity *ball = (CK3dEntity *)beh->GetInputParameterObject(BALL);
    if (!ball)
        return CKBR_PARAMETERERROR;

    VxVector ballPos;
    ball->GetPosition(&ballPos);

    float damping;
    beh->GetInputParameterValue(DAMPING, &damping);

    CKScene *scene = context->GetCurrentScene();
    if (!scene)
        return CKBR_PARAMETERERROR;

    float timeValue;
    beh->GetLocalParameterValue(TIME_VALUE, &timeValue);

    TTMovementStep movement;
    VxVector pos;
    int activatedBallCount = 0;
    for (int i = 0; i < smallBalls.count; ++i)
    {
        auto &node = smallBalls.items[i];
        if (!node.flag)
            continue;
        auto *entity = node.Resolve(BallContext(context));
        if (!entity)
            return CKBR_PARAMETERERROR;

        entity->GetPosition(&pos);

        float collDistance = 2.0f;
        beh->GetInputParameterValue(EXTRA_POINTS_COLLDISTANCE, &collDistance);
        if (movement.Within(pos, ballPos, collDistance))
        {
            ++activatedBallCount;
            node.flag = FALSE;
            --ballCount;
            beh->SetLocalParameterValue(BALL_COUNTER, &ballCount);
            CK3dEntity *child = entity->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("17Script not found %s", child->GetName());
            }

            child = entity->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("18Script not found %s", child->GetName());
            }

            entity->Show(CKHIDE);

            CKGroup *hitFrameGroup = (CKGroup *)beh->GetInputParameterObject(HIT_FRAME_GROUP);
            if (hitFrameGroup)
            {
                CK3dEntity *hitFrame = (CK3dEntity *)hitFrameGroup->GetObject(i);
                if (hitFrame)
                {
                    VxVector position;
                    entity->GetPosition(&position);
                    hitFrame->SetPosition(&position);

                    CKBehavior *script = hitFrame->GetScript(0);
                    if (script)
                        scene->Activate(script, TRUE);
                    else
                        context->OutputToConsoleEx("19Script not found %s", hitFrame->GetName());
                }
            }
        }
        else
        {
            VxVector oldPos = node.position;
            node.position = pos;

            const VxVector newPos = movement.Chase({pos, oldPos, ballPos, damping, node.force, timeValue});
            entity->SetPosition(&newPos);
        }
    }

    if (activatedBallCount > 0)
    {
        beh->SetOutputParameterValue(0, &activatedBallCount);
        beh->ActivateOutput(HIT);
    }

    return CKBR_OK;
}

int ExecuteExtra(const CKBehaviorContext &behcontext, TTExtra::SmallBalls &smallBalls)
{
    CKBehavior *beh = behcontext.Behavior;

    ExtraState status;
    beh->GetLocalParameterValue(STATUS, &status);

    int ret = CKBR_OK;
    switch (status)
    {
    case EXTRA_IDLE:
        ret = ExecuteExtraOnIdle(behcontext, smallBalls);
        break;
    case EXTRA_ACTIVATED:
        ret = ExecuteExtraOnActivated(behcontext, smallBalls);
        break;
    case EXTRA_HIT:
        ret = ExecuteExtraOnHit(behcontext, smallBalls);
        break;
    default:
        break;
    }

    if (ret != CKBR_OK)
        return CKBR_PARAMETERERROR;
    return ret;
}

#ifndef RECK2_SITE
int DeactivateExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    auto *smallBalls = GetSmallBalls(beh);
    if (!smallBalls)
        return CKBR_PARAMETERERROR;

    CKScene *scene = context->GetCurrentScene();
    if (!scene)
        return CKBR_PARAMETERERROR;

    CKBOOL flyingExtra;
    beh->GetInputParameterValue(FLYING_EXTRA, &flyingExtra);
    CK3dEntity *shadowObject = (CK3dEntity *)beh->GetLocalParameterObject(SHADOW_OBJECT);
    CK3dEntity *centerObject = (CK3dEntity *)beh->GetLocalParameterObject(CENTER_OBJECT);

    if (centerObject)
    {
        CK3dEntity *child = centerObject->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->DeActivate(script);
            else
                context->OutputToConsoleEx("9Script not found %s", child->GetName());
        }
        centerObject->Show(CKHIDE);
    }

    if (shadowObject && !flyingExtra)
        shadowObject->Show(CKHIDE);

    for (int i = 0; i < smallBalls->count; ++i)
    {
        auto *entity = smallBalls->items[i].Resolve(context);
        if (!entity)
            return CKBR_PARAMETERERROR;
        CK3dEntity *child = entity->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->DeActivate(script);
            else
                context->OutputToConsoleEx("11Script not found %s", child->GetName());
        }

        entity->Show(CKHIDE);

        child = entity->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->DeActivate(script);
            else
                context->OutputToConsoleEx("12Script not found %s", child->GetName());
        }

        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->DeActivate(script);
            else
                context->OutputToConsoleEx("13Script not found %s", child->GetName());
        }
    }

    return CKBR_OK;
}

#endif

int Extra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

#ifdef RECK2_SITE
    CKBOOL activationStatus = FALSE, initialized = FALSE, exactness;
    float timeValue;
    beh->GetLocalParameterValue(INITIALIZED, &initialized);
    beh->GetLocalParameterValue(ACTIVATION_STATUS, &activationStatus);
    if (!activationStatus || !initialized)
        return CKBR_ACTIVATENEXTFRAME;
#else
    CKBOOL activationStatus = FALSE;
    if (beh->IsInputActive(OFF))
    {
        beh->ActivateInput(OFF, FALSE);
        beh->SetLocalParameterValue(ACTIVATION_STATUS, &activationStatus);
        DeactivateExtra(behcontext);
        return CKBR_OK;
    }

    CKBOOL initialized;
    beh->GetLocalParameterValue(INITIALIZED, &initialized);

    CKBOOL exactness;
    int exactnessFrameDelay;
    float timeValue;

    if (beh->IsInputActive(ON))
    {
        beh->ActivateInput(ON, FALSE);
        if (!initialized || !GetSmallBalls(beh))
        {
            context->OutputToConsole("Extra isn't initialized yet, this could slow all down.", FALSE);
            if (InitializeExtra(behcontext) != CKBR_OK)
            {
                context->OutputToConsole("Couldn't initialize the Extra.");
                return CKBR_PARAMETERERROR;
            }
        }

        activationStatus = TRUE;
        beh->SetLocalParameterValue(ACTIVATION_STATUS, &activationStatus);

        timeValue = behcontext.DeltaTime * 0.001f;
        beh->SetLocalParameterValue(TIME_VALUE, &timeValue);

        beh->GetLocalParameterValue(EXACTNESS, &exactness);
        if (exactness)
        {
            beh->GetInputParameterValue(EXACTNESS_FRAME_DELAY, &exactnessFrameDelay);
            beh->SetLocalParameterValue(NEXT_CHECK, &exactnessFrameDelay);
        }

        if (ActivateExtra(behcontext) != CKBR_OK)
        {
            context->OutputToConsole("Couldn't activate the Extra.");
            return CKBR_PARAMETERERROR;
        }
    }
    else
    {
        if (beh->IsInputActive(INITIALIZE))
        {
            beh->ActivateInput(INITIALIZE, FALSE);
            if (!initialized || !GetSmallBalls(beh))
            {
                if (InitializeExtra(behcontext) != CKBR_OK)
                {
                    context->OutputToConsole("Couldn't initialize the Extra.");
                    return CKBR_PARAMETERERROR;
                }
                return CKBR_OK;
            }
        }
        else
        {
            beh->GetLocalParameterValue(ACTIVATION_STATUS, &activationStatus);
        }

        if (!activationStatus || !initialized)
            return CKBR_ACTIVATENEXTFRAME;
    }

#endif
    auto *smallBalls = GetSmallBalls(beh);
    if (!smallBalls)
        return CKBR_ACTIVATENEXTFRAME;

    beh->GetLocalParameterValue(EXACTNESS, &exactness);
    if (exactness)
    {
        int nextCheck = 0;
        beh->GetLocalParameterValue(NEXT_CHECK, &nextCheck);
        --nextCheck;
        if (nextCheck == 0)
        {
            timeValue = behcontext.DeltaTime * 0.001f;
            beh->SetLocalParameterValue(TIME_VALUE, &timeValue);
            beh->GetInputParameterValue(EXACTNESS_FRAME_DELAY, &nextCheck);
        }
        beh->SetLocalParameterValue(NEXT_CHECK, &nextCheck);
    }

    if (ExecuteExtra(behcontext, *smallBalls) != CKBR_OK)
    {
        context->OutputToConsole("Couldn't execute the Extra.");
        return CKBR_PARAMETERERROR;
    }

    return CKBR_ACTIVATENEXTFRAME;
}

#ifndef RECK2_SITE
CKERROR ExtraCallBack(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    switch (behcontext.CallbackMessage)
    {
    case CKM_BEHAVIORDELETE:
    case CKM_BEHAVIORDETACH:
    case CKM_BEHAVIORRESET:
    case CKM_BEHAVIORDEACTIVATESCRIPT:
    {
        CKBOOL initialized;
        beh->GetLocalParameterValue(INITIALIZED, &initialized);
        if (initialized)
            ResetExtra(behcontext);
    }
    break;
    case CKM_BEHAVIORATTACH:
    case CKM_BEHAVIORLOAD:
    {
        TTExtra::SmallBalls::Set(beh->GetLocalParameter(SMALLBALL_LIST), {});

        CKBOOL initialized = FALSE;
        beh->SetLocalParameterValue(INITIALIZED, &initialized);

        ExtraState status = EXTRA_NONE;
        beh->SetLocalParameterValue(STATUS, &status);

        CKBOOL activationStatus = FALSE;
        beh->SetLocalParameterValue(ACTIVATION_STATUS, &activationStatus);
    }
    break;
    case CKM_BEHAVIORSETTINGSEDITED:
    {
        CKBOOL exactness;
        beh->GetLocalParameterValue(EXACTNESS, &exactness);
        int inParamCount = beh->GetInputParameterCount();
        if (exactness)
        {
            if (inParamCount < 14)
                beh->CreateInputParameter("Exactness Framedelay", CKPGUID_INT);
        }
        else if (inParamCount == 14)
        {
            CKParameterIn *param = beh->RemoveInputParameter(13);
            CKDestroyObject(param);
        }
    }
    break;
    default:
        break;
    }

    return CKBR_OK;
}
#endif
