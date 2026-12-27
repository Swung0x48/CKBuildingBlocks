/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
//
//		              TT Extra
//
/////////////////////////////////////////////////////
/////////////////////////////////////////////////////
#include "CKAll.h"
#include "VxScalar.h"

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
    proto->DeclareLocalParameter("Smallballlist", CKPGUID_POINTER);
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

struct SmallBall
{
    SmallBall *next;
    CK3dEntity *ball;
    VxVector position;
    float force;
    bool flag;

    SmallBall(SmallBall *n, CK3dEntity *b, const VxVector &pos, float f, bool init)
        : next(n), ball(b), position(pos), force(f), flag(init) {}
};

const char *indices[] = {"1", "2", "3", "4", "5", "6", "7", "8", "9"};
static const int kMaxSmallBallCount = sizeof(indices) / sizeof(indices[0]);

// The arithmetic of the original DLL, operation by operation. The paths of the
// small balls decide when each one is collected.
static VxScalar Difference(VxScalarContext &arithmetic, float first, float second)
{
    return VxScalarSubtract(arithmetic, VxScalarLoad(arithmetic, first), VxScalarLoad(arithmetic, second));
}

static VxScalar Product(VxScalarContext &arithmetic, float first, float second)
{
    return VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, first), VxScalarLoad(arithmetic, second));
}

// 0x10002360: compares (dz^2 + dy^2) + dx^2 without storing it. A NaN counts as within.
static bool IsWithinSquare(VxScalarContext &arithmetic, const VxVector &first, const VxVector &second, float limit)
{
    const VxScalar x = Difference(arithmetic, second.x, first.x);
    const VxScalar y = Difference(arithmetic, second.y, first.y);
    const VxScalar z = Difference(arithmetic, second.z, first.z);
    const VxScalar square = VxScalarAdd(arithmetic,
                                        VxScalarAdd(arithmetic, VxScalarMultiply(arithmetic, z, z),
                                                    VxScalarMultiply(arithmetic, y, y)),
                                        VxScalarMultiply(arithmetic, x, x));
    return VxScalarCompare(arithmetic, square, VxScalarLoad(arithmetic, limit)) != VXSCALAR_GREATER;
}

// 0x100026C6: the rotation of small ball i while idle.
static void GetIdleRotation(VxMatrix &rotation, int i, float angle)
{
    static const float axes[6][3] = {{0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 1.0f},     {1.0f, 0.0f, 0.0f},
                                     {0.5f, 0.5f, 0.707f}, {0.707f, -0.707f, 0.0f}, {-0.5f, -0.5f, 0.707f}};
    if (i >= 6)
        i = 0;
    VxVector axis(axes[i][0], axes[i][1], axes[i][2]);
#if VXMATH_ENABLE_X87_EMULATION
    // The original VxMath.dll normalizes with rsqrtss, whose result depends on the CPU vendor.
    // These are the scales of an Intel CPU.
    axis *= i < 3 ? 0.999755859375f : 1.000244140625f;
    vx_x87_matrix_from_rotation(&rotation[0][0], &axis.x, angle);
#else
    Vx3DMatrixFromRotation(rotation, axis, angle);
#endif
}

// 0x10002768: rotates the position and puts it back at distance 2 from the center.
static VxVector RotateIdlePosition(VxScalarContext &arithmetic, const VxVector &position, const VxMatrix &rotation)
{
    VxVector result;
    for (int i = 0; i < 3; ++i) // each operation of Vx3DRotateVector is stored
    {
        const float x = VxScalarStore(arithmetic, Product(arithmetic, position.x, rotation[0][i]));
        const float y = VxScalarStore(arithmetic, Product(arithmetic, position.y, rotation[1][i]));
        const float z = VxScalarStore(arithmetic, Product(arithmetic, position.z, rotation[2][i]));
        const float sum = VxScalarStore(
            arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, x), VxScalarLoad(arithmetic, y)));
        result[i] = VxScalarStore(
            arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, sum), VxScalarLoad(arithmetic, z)));
    }

    const VxScalar square = VxScalarAdd(arithmetic,
                                        VxScalarAdd(arithmetic, Product(arithmetic, result.z, result.z),
                                                    Product(arithmetic, result.y, result.y)),
                                        Product(arithmetic, result.x, result.x));
    const VxScalar length = VxScalarSquareRoot(arithmetic, square);
    const VxScalarRelation relation = VxScalarCompare(arithmetic, length, VxScalarLoad(arithmetic, 2.0f));
    if (relation == VXSCALAR_EQUAL || relation == VXSCALAR_UNORDERED)
        return result;

    // The halves of x and y are stored before they are doubled, the half of z is not.
    const VxScalar inverse = VxScalarDivide(arithmetic, VxScalarLoad(arithmetic, 1.0f), length);
    const float x =
        VxScalarStore(arithmetic, VxScalarMultiply(arithmetic, inverse, VxScalarLoad(arithmetic, result.x)));
    const float y =
        VxScalarStore(arithmetic, VxScalarMultiply(arithmetic, VxScalarLoad(arithmetic, result.y), inverse));
    const VxScalar z = VxScalarMultiply(arithmetic, inverse, VxScalarLoad(arithmetic, result.z));
    result.x =
        VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, x), VxScalarLoad(arithmetic, x)));
    result.y =
        VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarLoad(arithmetic, y), VxScalarLoad(arithmetic, y)));
    result.z = VxScalarStore(arithmetic, VxScalarAdd(arithmetic, z, z));
    return result;
}

// 0x100029A5: ((position - oldPosition) * damping + away * force) + position.
static float FlyAway(VxScalarContext &arithmetic, float position, float oldPosition, const VxScalar &away,
                     float damping, float force)
{
    const VxScalar momentum = VxScalarMultiply(arithmetic, Difference(arithmetic, position, oldPosition),
                                               VxScalarLoad(arithmetic, damping));
    const VxScalar push = VxScalarMultiply(arithmetic, away, VxScalarLoad(arithmetic, force));
    return VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarAdd(arithmetic, momentum, push),
                                                 VxScalarLoad(arithmetic, position)));
}

// 0x10002D35: (((target - position) * force) * time + (position - oldPosition) * damping) + position.
static float FollowBall(VxScalarContext &arithmetic, float target, float position, float oldPosition, float force,
                        float time, float damping)
{
    const VxScalar pull = VxScalarMultiply(arithmetic,
                                           VxScalarMultiply(arithmetic, Difference(arithmetic, target, position),
                                                            VxScalarLoad(arithmetic, force)),
                                           VxScalarLoad(arithmetic, time));
    const VxScalar momentum = VxScalarMultiply(arithmetic, Difference(arithmetic, position, oldPosition),
                                               VxScalarLoad(arithmetic, damping));
    return VxScalarStore(arithmetic, VxScalarAdd(arithmetic, VxScalarAdd(arithmetic, pull, momentum),
                                                 VxScalarLoad(arithmetic, position)));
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

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
    if (smallBalls)
    {
        CKScene *scene = context->GetCurrentScene();
        if (!scene)
            return CKBR_PARAMETERERROR;

        SmallBall *cur = smallBalls;
        SmallBall *next = NULL;
        do
        {
            CK3dEntity *child = cur->ball->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("4Script not found %s", child->GetName());
            }

            child = cur->ball->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("5Script not found %s", child->GetName());
            }

            cur->ball->Show();

            next = smallBalls->next;
            delete smallBalls;
            cur = next;
            smallBalls = next;
        } while (next);

        beh->SetLocalParameterValue(SMALLBALL_LIST, &smallBalls, sizeof(SmallBall *));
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

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);

    if (status == EXTRA_NONE)
    {
        if (smallBalls)
        {
            smallBalls = NULL;
            beh->SetLocalParameterValue(SMALLBALL_LIST, &smallBalls, sizeof(SmallBall *));
        }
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
    if (smallBallCount > kMaxSmallBallCount)
        smallBallCount = kMaxSmallBallCount;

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

    SmallBall *prev = NULL;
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
        SmallBall *current = new SmallBall(NULL, ball, pos, force, true);
        if (i == 0)
            smallBalls = current;

        script->Activate(FALSE, FALSE);

        if (prev)
            prev->next = current;
        prev = current;
    }

    beh->SetLocalParameterValue(SMALLBALL_LIST, &smallBalls, sizeof(SmallBall *));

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

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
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

    for (SmallBall *node = smallBalls; node != NULL; node = node->next)
    {
        CK3dEntity *child = node->ball->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->Activate(script, TRUE);
            else
                context->OutputToConsoleEx("8Script not found %s", child->GetName());
        }

        node->ball->Show();

        child = node->ball->GetChild(0);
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

int ExecuteExtraOnIdle(const CKBehaviorContext &behcontext)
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

    VxScalarContext arithmetic;
    VxScalarInitContext(arithmetic);
    if (!IsWithinSquare(arithmetic, ballPos, targetPos, activationDistance))
    {
        float rotationSpeed;
        beh->GetInputParameterValue(ROTATION_SPEED, &rotationSpeed);

        float timeValue;
        beh->GetLocalParameterValue(TIME_VALUE, &timeValue);
        rotationSpeed *= timeValue;

        SmallBall *smallBalls = NULL;
        beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
        if (!smallBalls)
            return CKBR_PARAMETERERROR;

        VxVector pos;
        VxMatrix mat;

        int i = 0;
        for (SmallBall *node = smallBalls; node != NULL; node = node->next)
        {
            node->ball->GetPosition(&pos, target);
            GetIdleRotation(mat, i++, rotationSpeed);
            const VxVector newPos = RotateIdlePosition(arithmetic, pos, mat);
            node->ball->SetPosition(&newPos, target);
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

        SmallBall *smallBalls = NULL;
        beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
        if (!smallBalls)
            return CKBR_PARAMETERERROR;

        for (SmallBall *node = smallBalls; node != NULL; node = node->next)
            node->ball->GetPosition(&node->position);

        CKBOOL activated = TRUE;
        beh->SetOutputParameterValue(0, &activated);
        beh->ActivateOutput(ACTIVATED);
        ballPos.y -= 2.1f;
        beh->SetLocalParameterValue(AWAY_POSITION_SAVE, &ballPos);
    }

    return CKBR_OK;
}

int ExecuteExtraOnActivated(const CKBehaviorContext &behcontext)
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

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
    if (!smallBalls)
        return CKBR_PARAMETERERROR;

    VxScalarContext arithmetic;
    VxScalarInitContext(arithmetic);

    VxVector pos;
    for (SmallBall *node = smallBalls; node != NULL; node = node->next)
    {
        VxVector oldPos = node->position;

        node->ball->GetPosition(&pos);
        node->position = pos;

        // The distances from awayPos are stored for y and z, not for x.
        const VxScalar awayX = Difference(arithmetic, pos.x, awayPos.x);
        const float awayY = VxScalarStore(arithmetic, Difference(arithmetic, pos.y, awayPos.y));
        const float awayZ = VxScalarStore(arithmetic, Difference(arithmetic, pos.z, awayPos.z));

        const VxVector newPos(
            FlyAway(arithmetic, pos.x, oldPos.x, awayX, awayDamping, awayForce),
            FlyAway(arithmetic, pos.y, oldPos.y, VxScalarLoad(arithmetic, awayY), awayDamping, awayForce),
            FlyAway(arithmetic, pos.z, oldPos.z, VxScalarLoad(arithmetic, awayZ), awayDamping, awayForce));
        node->ball->SetPosition(&newPos);
    }

    return CKBR_OK;
}

int ExecuteExtraOnHit(const CKBehaviorContext &behcontext)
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

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
    if (!smallBalls)
        return CKBR_PARAMETERERROR;

    CKScene *scene = context->GetCurrentScene();
    if (!scene)
        return CKBR_PARAMETERERROR;

    float timeValue;
    beh->GetLocalParameterValue(TIME_VALUE, &timeValue);

    VxScalarContext arithmetic;
    VxScalarInitContext(arithmetic);

    VxVector pos;
    int activatedBallCount = 0;
    int i = 0;
    for (SmallBall *node = smallBalls; node != NULL; node = node->next, ++i)
    {
        if (!node->flag)
            continue;

        node->ball->GetPosition(&pos);

        float collDistance = 2.0f;
        beh->GetInputParameterValue(EXTRA_POINTS_COLLDISTANCE, &collDistance);
        if (IsWithinSquare(arithmetic, pos, ballPos, collDistance))
        {
            ++activatedBallCount;
            node->flag = false;
            --ballCount;
            beh->SetLocalParameterValue(BALL_COUNTER, &ballCount);
            CK3dEntity *child = node->ball->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("17Script not found %s", child->GetName());
            }

            child = node->ball->GetChild(0);
            if (child)
            {
                CKBehavior *script = child->GetScript(0);
                if (script)
                    scene->DeActivate(script);
                else
                    context->OutputToConsoleEx("18Script not found %s", child->GetName());
            }

            node->ball->Show(CKHIDE);

            CKGroup *hitFrameGroup = (CKGroup *)beh->GetInputParameterObject(HIT_FRAME_GROUP);
            if (hitFrameGroup)
            {
                CK3dEntity *hitFrame = (CK3dEntity *)hitFrameGroup->GetObject(i);
                if (hitFrame)
                {
                    VxVector position;
                    node->ball->GetPosition(&position);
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
            VxVector oldPos = node->position;
            node->position = pos;

            const VxVector newPos(
                FollowBall(arithmetic, ballPos.x, pos.x, oldPos.x, node->force, timeValue, damping),
                FollowBall(arithmetic, ballPos.y, pos.y, oldPos.y, node->force, timeValue, damping),
                FollowBall(arithmetic, ballPos.z, pos.z, oldPos.z, node->force, timeValue, damping));
            node->ball->SetPosition(&newPos);
        }
    }

    if (activatedBallCount > 0)
    {
        beh->SetOutputParameterValue(0, &activatedBallCount);
        beh->ActivateOutput(HIT);
    }

    return CKBR_OK;
}

int ExecuteExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;

    ExtraState status;
    beh->GetLocalParameterValue(STATUS, &status);

    int ret = CKBR_OK;
    switch (status)
    {
    case EXTRA_IDLE:
        ret = ExecuteExtraOnIdle(behcontext);
        break;
    case EXTRA_ACTIVATED:
        ret = ExecuteExtraOnActivated(behcontext);
        break;
    case EXTRA_HIT:
        ret = ExecuteExtraOnHit(behcontext);
        break;
    default:
        break;
    }

    if (ret != CKBR_OK)
        return CKBR_PARAMETERERROR;
    return ret;
}

int DeactivateExtra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

    SmallBall *smallBalls = NULL;
    beh->GetLocalParameterValue(SMALLBALL_LIST, &smallBalls);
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

    for (SmallBall *node = smallBalls; node != NULL; node = node->next)
    {
        CK3dEntity *child = node->ball->GetChild(0);
        if (child)
        {
            CKBehavior *script = child->GetScript(0);
            if (script)
                scene->DeActivate(script);
            else
                context->OutputToConsoleEx("11Script not found %s", child->GetName());
        }

        node->ball->Show(CKHIDE);

        child = node->ball->GetChild(0);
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

int Extra(const CKBehaviorContext &behcontext)
{
    CKBehavior *beh = behcontext.Behavior;
    CKContext *context = behcontext.Context;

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
        if (!initialized)
        {
            context->OutputToConsole("Extra isn't initialized yet, this could slow all down.", FALSE);
            if (InitializeExtra(behcontext) != CKBR_OK)
            {
                context->OutputToConsole("Couldn't initialize the Extra.");
                return CKBR_PARAMETERERROR;
            }
            initialized = TRUE;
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
            if (!initialized)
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

    if (ExecuteExtra(behcontext) != CKBR_OK)
    {
        context->OutputToConsole("Couldn't execute the Extra.");
        return CKBR_PARAMETERERROR;
    }

    return CKBR_ACTIVATENEXTFRAME;
}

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
        SmallBall *smallBalls = NULL;
        beh->SetLocalParameterValue(SMALLBALL_LIST, &smallBalls, sizeof(SmallBall *));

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
