#ifndef TT_INTERFACEMANAGER_H
#define TT_INTERFACEMANAGER_H

#include "CKBaseManager.h"
#include "CKContext.h"
#include "XString.h"

#include "GameInfo.h"
#include "NemoArray.h"

#include <stddef.h>

#define TERRATOOLS_GUID CKGUID(0x56495254, 0x4f4f4c53)
#define TT_INTERFACE_MANAGER_GUID CKGUID(0x30833801, 0x6DEE620D)

enum TT_MSG
{
    TT_MSG_NO_GAMEINFO = 0x5F7,
    TT_MSG_CMO_RESTART = 0x5F8,
    TT_MSG_CMO_LOAD = 0x5F9,
    TT_MSG_EXIT_TO_SYS = 0x5FA,
    TT_MSG_EXIT_TO_TITLE = 0x5FB,
    TT_MSG_LIMIT_FPS = 0x5FC,
    TT_MSG_SCREEN_MODE_CHG = 0x5FD,
    TT_MSG_GO_FULLSCREEN = 0x678,
    TT_MSG_STOP_FULLSCREEN = 0x679,
};

enum TTPlayerCommandType
{
    TT_PLAYER_COMMAND_NO_GAMEINFO = TT_MSG_NO_GAMEINFO,
    TT_PLAYER_COMMAND_CMO_RESTART = TT_MSG_CMO_RESTART,
    TT_PLAYER_COMMAND_CMO_LOAD = TT_MSG_CMO_LOAD,
    TT_PLAYER_COMMAND_EXIT_TO_SYSTEM = TT_MSG_EXIT_TO_SYS,
    TT_PLAYER_COMMAND_EXIT_TO_TITLE = TT_MSG_EXIT_TO_TITLE,
    TT_PLAYER_COMMAND_LIMIT_FPS = TT_MSG_LIMIT_FPS,
    TT_PLAYER_COMMAND_SCREEN_MODE_CHANGE = TT_MSG_SCREEN_MODE_CHG,
    TT_PLAYER_COMMAND_GO_FULLSCREEN = TT_MSG_GO_FULLSCREEN,
    TT_PLAYER_COMMAND_STOP_FULLSCREEN = TT_MSG_STOP_FULLSCREEN,
};

struct TTPlayerCommand
{
    int type;
    int param0;
    int param1;
    XString text;

    TTPlayerCommand()
        : type(0), param0(0), param1(0), text()
    {
    }

    TTPlayerCommand(int commandType, int commandParam0 = 0, int commandParam1 = 0, const char *commandText = NULL)
        : type(commandType), param0(commandParam0), param1(commandParam1), text(commandText ? commandText : "")
    {
    }
};

class InterfaceManager;
typedef int (*TTPlayerCommandHandler)(InterfaceManager *manager, const TTPlayerCommand &command, void *userData);

class InterfaceManager : public CKBaseManager
{
public:
    InterfaceManager(CKContext *ctx);
    ~InterfaceManager();

    CKERROR OnCKInit() { return CK_OK; }
    CKERROR OnCKEnd() { return CK_OK; }
    CKERROR OnCKPlay() { return CK_OK; }
    CKERROR OnCKReset() { return CK_OK; }
    CKERROR PreClearAll() { return CK_OK; }
    CKERROR PostClearAll() { return CK_OK; }
    CKERROR PostProcess() { return CK_OK; }
    CKDWORD GetValidFunctionsMask()
    {
        return CKMANAGER_FUNC_PostProcess |
               CKMANAGER_FUNC_PreClearAll |
               CKMANAGER_FUNC_PostClearAll |
               CKMANAGER_FUNC_OnCKInit |
               CKMANAGER_FUNC_OnCKEnd |
               CKMANAGER_FUNC_OnCKPlay |
               CKMANAGER_FUNC_OnCKReset;
    }

    int GetScreenMode() const
    {
        return m_ScreenMode;
    }

    void SetScreenMode(int screenMode)
    {
        m_ScreenMode = screenMode;
    }

    int GetDriver() const
    {
        return m_Driver;
    }

    void SetDriver(int driver)
    {
        m_Driver = driver;
    }

    bool IsTaskSwitchEnabled() const
    {
        return m_TaskSwitchEnabled;
    }

    void SetTaskSwitchEnabled(bool enable)
    {
        m_TaskSwitchEnabled = enable;
    }

    bool IsRookie() const
    {
        return m_Rookie;
    }

    void SetRookie(bool rookie)
    {
        m_Rookie = rookie;
    }

    CGameInfo *GetGameInfo() const
    {
        return m_GameInfo;
    }

    void SetGameInfo(CGameInfo *gameInfo)
    {
        m_GameInfo = gameInfo;
    }

    // Used when a GameInfo has no explicit registry path.
    const char *GetDefaultRegistryPath() const
    {
        return m_DefaultRegistryPath.Empty() ? NULL : m_DefaultRegistryPath.CStr();
    }

    // Explicit per-context storage; an empty filename retains the application profile.
    const char *GetRegistryFile() const { return m_RegistryFile.Length() ? m_RegistryFile.CStr() : NULL; }
    void SetRegistryFile(const char *filename) { m_RegistryFile = filename ? filename : ""; }

#ifdef __ANDROID__
    // Optional host inspection of scalar settings actually queried by scripts.
    // Array-mode reads are save data and are not exposed as user preferences.
    using RegistryObserver = void (*)(void *, const char *, const char *, CKGUID, bool);
    void SetRegistryObserver(RegistryObserver observer, void *user) {
        m_RegistryObserver = observer;
        m_RegistryUser = user;
    }
    void NotifyRegistryRead(const char *section, const char *key, CKGUID type, bool found) {
        if (m_RegistryObserver) m_RegistryObserver(m_RegistryUser, section, key, type, found);
    }
#endif

    void SetDefaultRegistryPath(const char *path)
    {
        m_DefaultRegistryPath = path ? path : "";
    }

    char *GetCmoName()
    {
        return &m_CmoName[0];
    }

    void SetCmoName(const char *name)
    {
        if (!name)
        {
            m_CmoName[0] = '\0';
            return;
        }

        strncpy(m_CmoName, name, sizeof(m_CmoName) - 1);
        m_CmoName[sizeof(m_CmoName) - 1] = '\0';
    }

    bool IsWindowActivated() const
    {
        return m_WindowActivated;
    }

    void SetWindowActivated(bool enable = true)
    {
        m_WindowActivated = enable;
    }

    CNemoArrayList *GetNemoArrayList()
    {
        return &m_ArrayList;
    }

    void SetPlayerCommandHandler(TTPlayerCommandHandler handler, void *userData)
    {
        m_CommandHandler = handler;
        m_CommandUserData = userData;
    }

    int SendPlayerCommand(const TTPlayerCommand &command)
    {
        if (!m_CommandHandler)
            return 0;
        return m_CommandHandler(this, command, m_CommandUserData);
    }

    int SendPlayerCommand(int type, int param0 = 0, int param1 = 0, const char *text = NULL)
    {
        TTPlayerCommand command(type, param0, param1, text);
        return SendPlayerCommand(command);
    }

    int PostPlayerCommand(const TTPlayerCommand &command)
    {
        const int nextTail = (m_CommandTail + 1) % TT_PLAYER_COMMAND_QUEUE_SIZE;
        if (nextTail == m_CommandHead)
            return 0;
        m_CommandQueue[m_CommandTail] = command;
        m_CommandTail = nextTail;
        return 1;
    }

    int PostPlayerCommand(int type, int param0 = 0, int param1 = 0, const char *text = NULL)
    {
        TTPlayerCommand command(type, param0, param1, text);
        return PostPlayerCommand(command);
    }

    bool PollPlayerCommand(TTPlayerCommand &command)
    {
        if (m_CommandHead == m_CommandTail)
            return false;
        command = m_CommandQueue[m_CommandHead];
        m_CommandHead = (m_CommandHead + 1) % TT_PLAYER_COMMAND_QUEUE_SIZE;
        return true;
    }

    static int SendPlayerCommand(CKContext *context, int type, int param0 = 0, int param1 = 0, const char *text = NULL)
    {
        InterfaceManager *manager = GetManager(context);
        if (!manager)
            return 0;
        return manager->SendPlayerCommand(type, param0, param1, text);
    }

    static int PostPlayerCommand(CKContext *context, int type, int param0 = 0, int param1 = 0, const char *text = NULL)
    {
        InterfaceManager *manager = GetManager(context);
        if (!manager)
            return 0;
        return manager->PostPlayerCommand(type, param0, param1, text);
    }

    static InterfaceManager *GetManager(CKContext *context)
    {
        return (InterfaceManager *)context->GetManagerByGuid(TT_INTERFACE_MANAGER_GUID);
    }

protected:
    enum { TT_PLAYER_COMMAND_QUEUE_SIZE = 32 };

    int m_ScreenMode;
    int m_Driver;
    bool m_TaskSwitchEnabled;
    bool m_Rookie;
    CGameInfo *m_GameInfo;
    char m_CmoName[512];
    char m_Name[128];
    bool m_WindowActivated;
    CNemoArrayList m_ArrayList;
    TTPlayerCommandHandler m_CommandHandler;
    void *m_CommandUserData;
    TTPlayerCommand m_CommandQueue[TT_PLAYER_COMMAND_QUEUE_SIZE];
    int m_CommandHead;
    int m_CommandTail;
    XString m_DefaultRegistryPath;
    XString m_RegistryFile;
#ifdef __ANDROID__
    RegistryObserver m_RegistryObserver = nullptr;
    void *m_RegistryUser = nullptr;
#endif
};

#endif // TT_INTERFACEMANAGER_H
