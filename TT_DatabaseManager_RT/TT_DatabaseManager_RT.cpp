#include "DatabaseManager.h"
#include "../SnapshotSupport.h"

#if CKBB_SNAPSHOTS
namespace {
class DatabaseState final : public DatabaseManager, public ckbb::Support {
public:
    explicit DatabaseState(CKContext* ck) : DatabaseManager(ck) {}

    CKQWORD GetStateVersion() const override { return m_Changes; }
    CKSTRING Transfer(ckbb::Archive io) override {
        if (io.loading) ++m_Changes;
        // The manager owns names and settings. CK owns the rows themselves.
        int n = m_ArrayNames.Size();
        if (!io.Read(n) || n < 0) return "database array count";
        if (io.loading) Clear();
        io.Field(m_Crypted);
        for (int i = -1; i < n; ++i) {
            auto* text = io.out ? (i < 0 ? m_Filename : m_ArrayNames[i]) : nullptr;
            CKDWORD size = text ? CKDWORD(std::strlen(text) + 1) : 0;
            if (!io.Read(size) || (io.in && size > io.in->Remaining())) return "database name length";
            if (i < 0 && !size) continue;
            std::vector<char> name(size);
            if (text) std::memcpy(name.data(), text, size);
            if (!size || !io.Bytes(name.data(), size) || name.back()) return "database name";
            if (io.loading && !(i < 0 ? SetProperty(name.data(), m_Crypted) : Register(name.data()) == 1))
                return "database registration";
        }
        return io.good ? nullptr : "database settings";
    }
};
}
#endif

#ifdef CK_LIB
#define RegisterBehaviorDeclarations    Register_TT_Database_Manager_BehaviorDeclarations
#define InitInstance                    _TT_Database_Manager_InitInstance
#define ExitInstance                    _TT_Database_Manager_ExitInstance
#define CKGetPluginInfoCount            CKGet_TT_Database_Manager_PluginInfoCount
#define CKGetPluginInfo                 CKGet_TT_Database_Manager_PluginInfo
#define g_PluginInfo                    g_TT_Database_Manager_PluginInfo
#else
#define RegisterBehaviorDeclarations    RegisterBehaviorDeclarations
#define InitInstance                    InitInstance
#define ExitInstance                    ExitInstance
#define CKGetPluginInfoCount            CKGetPluginInfoCount
#define CKGetPluginInfo                 CKGetPluginInfo
#define g_PluginInfo                    g_PluginInfo
#endif

CKERROR InitInstance(CKContext *context)
{
#if CKBB_SNAPSHOTS
    new DatabaseState(context);
#else
    new DatabaseManager(context);
#endif

    return CK_OK;
}

CKERROR ExitInstance(CKContext *context)
{
    DatabaseManager *man = DatabaseManager::GetManager(context);
    if (man) delete man;

    return CK_OK;
}

CKPluginInfo g_PluginInfo[2];

PLUGIN_EXPORT int CKGetPluginInfoCount() { return 2; }

PLUGIN_EXPORT CKPluginInfo *CKGetPluginInfo(int Index)
{
    g_PluginInfo[0].m_Author = "TERRATOOLS";
    g_PluginInfo[0].m_Description = "Manages databases";
    g_PluginInfo[0].m_Extension = "";
    g_PluginInfo[0].m_Type = CKPLUGIN_BEHAVIOR_DLL;
    g_PluginInfo[0].m_Version = 0x000001;
    g_PluginInfo[0].m_InitInstanceFct = NULL;
    g_PluginInfo[0].m_ExitInstanceFct = NULL;
    g_PluginInfo[0].m_GUID = CKGUID(0, 0);
    g_PluginInfo[0].m_Summary = "TT Database Building Blocks";

    g_PluginInfo[1].m_Author = "TERRATOOLS";
    g_PluginInfo[1].m_Description = "Manages databases";
    g_PluginInfo[1].m_Extension = "";
    g_PluginInfo[1].m_Type = CKPLUGIN_MANAGER_DLL;
    g_PluginInfo[1].m_Version = 0x000001;
    g_PluginInfo[1].m_InitInstanceFct = InitInstance;
    g_PluginInfo[1].m_ExitInstanceFct = ExitInstance;
    g_PluginInfo[1].m_GUID = TT_DATABASE_MANAGER_GUID;
    g_PluginInfo[1].m_Summary = "TT Database-Manager";

    return &g_PluginInfo[Index];
}

//	This function should be present and exported for Nemo
//	to be able to retrieve objects declarations.
//	Nemo will call this function at initialization
PLUGIN_EXPORT void RegisterBehaviorDeclarations(XObjectDeclarationArray *reg);

void RegisterBehaviorDeclarations(XObjectDeclarationArray *reg)
{
    RegisterBehavior(reg, FillBehaviorRegisterArrayDecl);
    RegisterBehavior(reg, FillBehaviorLoadDatabaseDecl);
    RegisterBehavior(reg, FillBehaviorSaveDatabaseDecl);
    RegisterBehavior(reg, FillBehaviorSetDatabasePropertiesDecl);
}