#ifndef PHYSICS_RT_IPIONMANAGER_H
#define PHYSICS_RT_IPIONMANAGER_H

#include "CKBaseManager.h"
#include "CKAttributeManager.h"
#include "CKContext.h"
#include "XArray.h"
#include "XNHashTable.h"
#include "VxTimeProfiler.h"

#include "ivu_types.hxx"
#include "ivu_string_hash.hxx"
#include "ivp_physics.hxx"
#include "ivp_time.hxx"
#include "ivp_real_object.hxx"
#include "ivp_ball.hxx"
#include "ivp_polygon.hxx"
#include "ivp_material.hxx"
#include "ivp_constraint.hxx"
#include "ivp_phantom.hxx"
#include "ivp_templates.hxx"
#include "ivp_template_constraint.hxx"
#include "ivp_controller_factory.hxx"
#include "ivp_actuator_spring.hxx"
#include "ivp_listener_object.hxx"
#include "ivp_collision_filter.hxx"
#include "ivp_surbuild_ledge_soup.hxx"
#include "ivp_controller_buoyancy.hxx"
#include "ivp_liquid_surface_descript.hxx"

#include "PhysicsCallback.h"
#include "PhysicsContact.h"

#define TERRATOOLS_GUID CKGUID(0x56495254, 0x4f4f4c53)
#define TT_PHYSICS_MANAGER_GUID CKGUID(0x6BED328B, 0x141F5148)

class PhysicsObjectListener;
class PhysicsCollisionListener;
struct PhysicsSurfaceMemo;

class PhysicsCollisionSurface
{
public:
    PhysicsCollisionSurface(IVP_SurfaceManager *surfaceManager = NULL, IVP_Compact_Surface *compactSurface = NULL)
        : m_SurfaceManager(surfaceManager), m_CompactSurface(compactSurface) {}

    IVP_SurfaceManager *m_SurfaceManager;
    IVP_Compact_Surface *m_CompactSurface;
};

class PhysicsPrivateCollisionSurface : public PhysicsCollisionSurface
{
public:
    PhysicsPrivateCollisionSurface(CK_ID owner = 0, IVP_SurfaceManager *surfaceManager = NULL,
                                   IVP_Compact_Surface *compactSurface = NULL)
        : PhysicsCollisionSurface(surfaceManager, compactSurface), m_Owner(owner) {}

    CK_ID m_Owner;
};

class PhysicsMaterialOwner
{
public:
    PhysicsMaterialOwner(CK_ID owner = 0, IVP_Material *material = NULL)
        : m_Owner(owner), m_Material(material) {}

    CK_ID m_Owner;
    IVP_Material *m_Material;
};

class PhysicsObject
{
public:
    PhysicsObject() : m_RealObject(NULL),
                      m_FrictionCount(0), m_FrictionTime(0),
                      m_ContactData(NULL) {}

    ~PhysicsObject()
    {
        if (m_ContactData)
        {
            delete m_ContactData;
            m_ContactData = NULL;
        }
    }

    IVP_Real_Object *m_RealObject;
    int m_FrictionCount;
    IVP_Time m_FrictionTime;
    PhysicsContactData *m_ContactData;
};

typedef XNHashTable<PhysicsObject, CK_ID> PhysicsObjectTable;

class CKIpionManager : public CKBaseManager
{
public:
    explicit CKIpionManager(CKContext *context);
    virtual ~CKIpionManager();

    virtual CKERROR OnCKInit();
    virtual CKERROR OnCKEnd();
    virtual CKERROR OnCKPlay();
    virtual CKERROR OnCKReset();
    virtual CKERROR OnCKPostReset();
    virtual CKERROR PostClearAll();
    virtual CKERROR PostProcess();
    virtual CKERROR SequenceToBeDeleted(CK_ID *iIDs, int iCount);
    virtual CKDWORD GetValidFunctionsMask()
    {
        return CKMANAGER_FUNC_PostProcess |
               CKMANAGER_FUNC_PostClearAll |
               CKMANAGER_FUNC_OnCKInit |
               CKMANAGER_FUNC_OnCKEnd |
               CKMANAGER_FUNC_OnSequenceToBeDeleted |
               CKMANAGER_FUNC_OnCKPlay |
               CKMANAGER_FUNC_OnCKReset |
               CKMANAGER_FUNC_OnCKPostReset;
    }

    virtual void Reset();
    void ResetPhysicsBehaviorHandles();
    void ClearBehaviorCallbacks(CK_ID behaviorID);
    CKBOOL ProcessPendingReset();

    int GetPhysicsObjectCount() const;
    PhysicsObject *GetPhysicsObject(CK3dEntity *entity, CKBOOL logging = FALSE);
    void RemovePhysicsObject(CK3dEntity *entity);

    // BMMO (engine change #19): the parameters of the body being created, for
    // the bridge's object listener to record with the creation event - a
    // rollback that re-creates a body born inside its window needs the recipe
    // the Physicalize block used, and the entity's matrix at that moment.
    // Points at the arguments for the duration of
    // CreatePhysicsObjectOnParameters, null otherwise.
    struct PhysicsCreateParams
    {
        CK3dEntity *target;
        int convexCount;
        CKMesh **convexes;
        int ballCount;
        VxVector *ballPositions;
        float *ballRadii;
        int concaveCount;
        CKMesh **concaves;
        float ballRadius;
        CKSTRING collisionSurface;
        VxVector *shiftMassCenter;
        CKBOOL fixed;
        IVP_Material *material;
        float mass;
        CKSTRING collisionGroup;
        CKBOOL startFrozen;
        CKBOOL enableCollision;
        CKBOOL autoCalcMassCenter;
        float linearSpeedDampening;
        float rotSpeedDampening;
    };
    const PhysicsCreateParams *m_CurrentCreate;

    int CreatePhysicsObjectOnParameters(CK3dEntity *target, int convexCount, CKMesh **convexes,
                                        int ballCount, VxVector *ballPositions, float *ballRadii,
                                        int concaveCount, CKMesh **concaves, float ballRadius,
                                        CKSTRING collisionSurface, VxVector *shiftMassCenter, CKBOOL fixed,
                                        IVP_Material *material, float mass, CKSTRING collisionGroup,
                                        CKBOOL startFrozen, CKBOOL enableCollision, CKBOOL autoCalcMassCenter,
                                        float linearSpeedDampening, float rotSpeedDampening);

    IVP_Ball *CreatePhysicsBall(CKSTRING name, float mass, float ballRadius, IVP_Material *material,
                                float linearSpeedDampening, float rotSpeedDampening, CK3dEntity *entity,
                                CKBOOL startFrozen, CKBOOL fixed, CKSTRING collisionGroup,
                                CKBOOL enableCollision, VxVector *shiftMassCenter);

    IVP_Polygon *CreatePhysicsMultiBall(CKSTRING name, float mass, int ballCount, VxVector *ballPositions,
                                        float *ballRadii, IVP_Material *material,
                                        float linearSpeedDampening, float rotSpeedDampening,
                                        CK3dEntity *target, CKBOOL startFrozen, CKBOOL fixed,
                                        CKSTRING collisionGroup, CKBOOL enableCollision,
                                        VxVector *shiftMassCenter, VxVector *scale);

    IVP_Polygon *CreatePhysicsPolygon(CKSTRING name, float mass, IVP_Material *material,
                                      float linearSpeedDampening, float rotSpeedDampening,
                                      CK3dEntity *target, CKBOOL startFrozen, CKBOOL fixed,
                                      CKSTRING collisionGroup, CKBOOL enableCollision,
                                      IVP_SurfaceManager *surman, VxVector *shiftMassCenter);

    IVP_Constraint *CreateConstraint(const IVP_Template_Constraint *tmpl)
    {
        return IVP_Controller_Factory::create_constraint(m_Environment, tmpl);
    }

    IVP_Actuator_Spring *CreateSpring(IVP_Template_Spring *tmpl)
    {
        return IVP_Controller_Factory::create_spring(m_Environment, tmpl);
    }

    IVP_Environment *GetEnvironment() const { return m_Environment; }
    void CreateEnvironment();
    void DestroyEnvironment(CKBOOL resetBehaviorHandles = TRUE);

    void Simulate(float deltaTime);

    void ResetSimulationClock();

    // The x87 model's game-thread precision back to its start (24 bits until the next hull).  OnCKInit calls it
    // once; a BallanceMMO host calls it at every level load (bridge v35), so every host computes a level's first
    // bodies alike whatever it ran before.  No effect in a build without the x87 model.
    void ResetGamePrecision();

    // BMMO: on while a networked physics session runs, when the engine changes that the retail design cannot make
    // consistent across machines apply (IVP_Environment::bmmo_physics: #5 per-unit movement checks, #7 ball-pair
    // order); off (the default) keeps the original's logic.  Kept on the manager, so an environment made again within
    // a session (Reset) follows it too.  No effect in a build without IVP_PORTABLE_BMMO.
    void SetBmmoPhysics(CKBOOL on);

    IVP_Time GetSimulationTime() const;

    float GetSimulationTimeStep() const;
    void SetSimulationTimeStep(float step);

    void SetDeltaTime(float delta);
    void SetTimeFactor(float factor);

    void GetGravity(VxVector &gravity) const;
    void SetGravity(const VxVector &gravity);

    PhysicsContactManager *GetContactManager() const { return m_ContactManager; }

    IVP_SurfaceManager *GetCollisionSurface(const char *name) const;
    void OwnCollisionSurface(IVP_SurfaceManager *collisionSurface, IVP_Compact_Surface *compactSurface);
    void OwnPrivateCollisionSurface(CK3dEntity *owner, IVP_SurfaceManager *collisionSurface,
                                    IVP_Compact_Surface *compactSurface);
    void AddCollisionSurface(const char *name, IVP_SurfaceManager *collisionSurface,
                             IVP_Compact_Surface *compactSurface);
    // BMMO (engine change #9): forget one named surface, so the next
    // Physicalize compiles it again from the entity as it stands then.  The
    // surface is freed, so no live physics object may still use it.
    CKBOOL RemoveCollisionSurface(const char *name);
    // BMMO (engine change #24, step A2): compile the convex-only surface a
    // Physicalize of `target` with these meshes would want into the memo
    // only (no name, no body).  1 compiled, 0 known already, -1 nothing.
    int RememberConvexSurface(CK3dEntity *target, int convexCount, CKMesh **convexes);

    void DeleteCollisionSurfaces();
    void DeletePrivateCollisionSurface(CK_ID owner);
    void DeletePrivateCollisionSurfaces();
    void ClearCollisionSurfaces();

    void OwnMaterial(CK3dEntity *owner, IVP_Material *material);
    void DeleteMaterial(CK_ID owner);
    void DeleteMaterials();

    void ClearLiquidSurfaces();

    void SetupCollisionDetectID();
    int GetCollisionDetectID(CK3dEntity *entity) const;

    void ResetProfiler();

    static void FillTemplateInfo(IVP_Template_Real_Object *templ, IVP_U_Point *position, IVP_U_Quat *quaternion,
                                 CKSTRING name, float mass, IVP_Material *material,
                                 float linearSpeedDampening, float rotSpeedDampening,
                                 CK3dEntity *target, CKBOOL fixed, CKSTRING collisionGroup,
                                 IVP_U_Matrix *massCenterMatrix, VxVector *shiftMassCenter);

    static int AddConvexSurface(IVP_SurfaceBuilder_Ledge_Soup *builder, CKMesh *convex, VxVector *scale);
    IVP_Compact_Surface *BuildCollisionSurface(CK3dEntity *target, int convexCount, CKMesh **convexes,
                                               int concaveCount, CKMesh **concaves, VxVector &scale);
    static void AddConcaveSurface(IVP_SurfaceBuilder_Ledge_Soup *builder, CKMesh *concave, VxVector *scale);
    static int AddBallSurface(IVP_SurfaceBuilder_Ledge_Soup *builder, const VxVector &center,
                              float radius, VxVector *scale);

    static void UpdateObjectWorldMatrix(IVP_Real_Object *obj);
    // BMMO (engine change #10): geometry the physics consumes is derived here,
    // not by the host's CK3dEntity/VxMath, so two hosts feed the simulation
    // the same numbers.
    static void PhysicsScaleFromMatrix(const VxMatrix &mat, VxVector &scale);
    static void PhysicsAxisFromMatrix(const VxMatrix &mat, int row, VxVector &axis);

    // A script explicitly requests a wake. Keep this separate from IVP's
    // revived notification, which also fires for collisions and state
    // restoration. The observer does not participate in the simulation.
    void WakeUpFromScript(IVP_Real_Object *object);
    void NotifyScriptWakeup(IVP_Real_Object *object);

    static CKIpionManager *GetManager(CKContext *context)
    {
        return (CKIpionManager *)context->GetManagerByGuid(TT_PHYSICS_MANAGER_GUID);
    }

    IVP_U_Vector<IVP_Real_Object> m_MovableObjects;
    IVP_U_Vector<CK3dEntity> m_Entities;
    IVP_U_Vector<PhysicsMaterialOwner> m_MaterialOwners;
    IVP_U_Vector<IVP_Liquid_Surface_Descriptor_Simple> m_LiquidSurfaces;
    IVP_U_Vector<PhysicsCollisionSurface> m_CollisionSurfaceOwners;
    IVP_U_Vector<PhysicsPrivateCollisionSurface> m_PrivateCollisionSurfaceOwners;
    PhysicsCallbackContainer *m_PreSimulateCallbacks;
    PhysicsCallbackContainer *m_PostSimulateCallbacks;
    PhysicsContactManager *m_ContactManager;
    PhysicsCollisionListener *m_CollisionListener;
    PhysicsObjectListener *m_ObjectListener;
    int m_CollDetectionIDAttribType;
    IVP_Collision_Filter_Exclusive_Pair *m_CollisionFilterExclusivePair;
    IVP_U_String_Hash *m_CollisionSurfaces;
    IVP_Environment *m_Environment;
    CKTimeManager *m_TimeManager;
    float m_DeltaTime;
    float m_PhysicsDeltaTime;
    float m_PhysicsTimeFactor;
    int m_CallbackProcessingDepth;
    CKBOOL m_ResetRequested;
    int m_HasPhysicsCalls;
    int m_PhysicalizeCalls;
    int m_DePhysicalizeCalls;
    float m_HasPhysicsTime;
    float m_DePhysicalizeTime;
    float field_FC;
    float field_104;
    PhysicsObjectTable m_PhysicsObjects;

    // BMMO (engine change #6): while non-zero, the Unphysicalize input of
    // the Physicalize block keeps every body except the entity with the id
    // m_KeepLevelBodiesExcept (the player's ball).  A networked physics
    // session sets it so the retail sector reset after a death does not
    // delete and recreate the shared mechanisms the server keeps.
    int m_KeepLevelBodies;
    CK_ID m_KeepLevelBodiesExcept;
    // BMMO (engine change #13): entities the guard never covers.  The guard
    // is meant for the level's own bodies; a body that the ball scripts
    // create and destroy again within a session (the trafo explosion pieces)
    // is not one of them, and keeping it alive makes the next explosion
    // silently re-use the bodies - and the poses - of the previous one.
    XArray<CK_ID> m_KeepLevelBodiesFree;

    // BMMO: appended after the existing manager layout. Installed by the
    // bridge's event logger; null for an ordinary physics_RT user. The
    // callback receives a live object and must not retain its pointer.
    void (*m_ScriptWakeupObserver)(IVP_Real_Object *object);

    // BMMO (design 9.26 diagnostics): called when a Set Physics Ball Joint block
    // has built its constraint, with the two bodies it links and whether it
    // was built from the block itself (deferred = 0) or from the pre-simulate
    // pass that retries the callbacks the block queued (deferred = 1).  Null
    // for an ordinary physics_RT user.
    void (*m_ConstraintObserver)(IVP_Real_Object *reference, IVP_Real_Object *attached, int deferred);
    // BMMO (design 9.26 diagnostics): a SetPhysicsForce block built its
    // controller: the body, the world-space force, the core-space position.
    void (*m_ForceObserver)(IVP_Real_Object *object, const IVP_U_Point *force_ws, const IVP_U_Point *pos_cs, int deferred);
    // > 0 while PhysicsCallbackContainer::Process() runs the queued callbacks.
    int m_ProcessingQueuedCallbacks;
    // BMMO: see SetBmmoPhysics.
    int m_BmmoPhysics;

    // BMMO (engine change #24): the convex-only collision surfaces built so
    // far, by their inputs.  A named surface that misses the name cache but
    // has the inputs of one already built is copied instead of built again.
    // Freed with the named surfaces (DeleteCollisionSurfaces).
    PhysicsSurfaceMemo *m_SurfaceMemo;

    // The bridge's ball pieces have their own random stream, independent of the
    // game's effects and of IVP's movement checks. It survives an environment reset.
    unsigned int m_BallPieceSeed = 1;

    // Whether the body guard covers this entity's body: the guard is on, the
    // entity is neither the player's ball nor one of the exempt entities.
    CKBOOL KeepsBodyOf(CK_ID id) const
    {
        return m_KeepLevelBodies && id != m_KeepLevelBodiesExcept && !m_KeepLevelBodiesFree.IsHere(id);
    }
};

#endif // PHYSICS_RT_IPIONMANAGER_H
