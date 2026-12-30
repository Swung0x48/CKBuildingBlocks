#include "CKAll.h"
#include "ToolboxClock.h"

#include <cstdio>
#include <stdexcept>

CKERROR CreateTTChronoProto(CKBehaviorPrototype **out);
CKERROR CreateTimerProto(CKBehaviorPrototype **out);
CKERROR CreateGetTimeProto(CKBehaviorPrototype **out);
int TTChrono(const CKBehaviorContext &context);
int Timer(const CKBehaviorContext &context);
int GetTime(const CKBehaviorContext &context);

namespace {

void Check(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

// Supply an exact recorded-frame input without depending on the wall clock.
struct FrameTime : CKTimeManager {
    static void Set(CKTimeManager &manager, float raw, float behavior) {
        const auto rawDelta = &FrameTime::m_DeltaTimeFree;
        const auto behaviorDelta = &FrameTime::m_DeltaTime;
        manager.*rawDelta = raw;
        manager.*behaviorDelta = behavior;
    }
};

class Block {
public:
    using Create = CKERROR (*)(CKBehaviorPrototype **);
    using Execute = int (*)(const CKBehaviorContext &);

    Block(CKContext *context, Create create, Execute execute) : m_Execute(execute) {
        Check(create(&m_Prototype) == CK_OK, "create timer prototype");
        m_Context.Behavior = CKBehavior::Cast(context->CreateObject(CKCID_BEHAVIOR));
        Check(m_Context.Behavior && m_Context.Behavior->InitFromPrototype(m_Prototype) == CK_OK,
              "create timer behavior");
        m_Context.Context = context;
        m_Context.TimeManager = context->GetTimeManager();
    }

    ~Block() {
        m_Context.Context->DestroyObject(m_Context.Behavior);
        delete m_Prototype;
    }

    int Tick(float rawDelta, float behaviorDelta, int input = -1) {
        FrameTime::Set(*m_Context.TimeManager, rawDelta, behaviorDelta);
        m_Context.DeltaTime = behaviorDelta;
        if (input >= 0)
            m_Context.Behavior->ActivateInput(input, TRUE);
        return m_Execute(m_Context);
    }

    void SeedElapsed(float ms) {
        m_Context.Behavior->SetOutputParameterValue(0, &ms);
    }

    float Elapsed() const {
        float ms = -1.0f;
        m_Context.Behavior->GetOutputParameterValue(0, &ms);
        return ms;
    }

private:
    CKBehaviorContext m_Context{};
    CKBehaviorPrototype *m_Prototype = nullptr;
    Execute m_Execute;
};

void CheckChrono(CKContext *context) {
    Block chrono(context, CreateTTChronoProto, TTChrono);
    Check(chrono.Tick(312.5f, 100.0f, 0) == CKBR_ACTIVATENEXTFRAME,
          "TT_Chrono On schedules the next frame");
    Check(chrono.Elapsed() == 312.5f, "TT_Chrono includes the raw start frame");
    chrono.Tick(0.25f, 1.0f);
    Check(chrono.Elapsed() == 312.75f, "TT_Chrono accumulates raw fractions of a millisecond");
    Check(chrono.Tick(123.0f, 100.0f, 1) == CKBR_OK && chrono.Elapsed() == 312.75f,
          "TT_Chrono Stop leaves the output unchanged");
    chrono.Tick(123.0f, 100.0f, 0);
    Check(chrono.Elapsed() == 312.75f, "TT_Chrono resume leaves the output unchanged for one frame");
    chrono.Tick(0.5f, 20.0f);
    Check(chrono.Elapsed() == 313.25f, "TT_Chrono resumes raw accumulation");
    Check(chrono.Tick(123.0f, 100.0f, 2) == CKBR_OK && chrono.Elapsed() == 313.25f,
          "TT_Chrono Off leaves the output unchanged");

    // At 2^24 ms the next representable float is 2 ms away. Two separate
    // one-millisecond frames each round back to the previous float.
    chrono.SeedElapsed(16777216.0f);
    chrono.Tick(1.0f, 10.0f);
    chrono.Tick(1.0f, 10.0f);
    Check(chrono.Elapsed() == 16777216.0f, "TT_Chrono rounds each frame to binary32");
    chrono.Tick(2.0f, 10.0f);
    Check(chrono.Elapsed() == 16777218.0f, "TT_Chrono publishes the next binary32 value");
}

void CheckTimerAndGetTime(CKContext *context) {
    auto *manager = ToolboxClock::Get(context);
    Block timer(context, CreateTimerProto, Timer);
    Block read(context, CreateGetTimeProto, GetTime);
    timer.Tick(312.5f, 100.0f, 0);
    read.Tick(312.5f, 100.0f, 0);
    Check(timer.Elapsed() == 100.0f && read.Elapsed() == 100.0f,
          "TT_Timer and TT_GetTime use the Behavior frame delta");

    timer.Tick(15.5f, 8.25f, 1);
    Check(timer.Elapsed() == 100.0f, "TT_Timer Pause does not publish");
    timer.Tick(15.5f, 8.25f);
    read.Tick(15.5f, 8.25f, 0);
    Check(timer.Elapsed() == 108.25f && read.Elapsed() == 100.0f,
          "paused TT_Timer publishes the preview while TT_GetTime reads the frozen accumulator");

    timer.Tick(15.5f, 8.25f, 2);
    timer.Tick(15.5f, 8.25f);
    read.Tick(15.5f, 8.25f, 0);
    Check(timer.Elapsed() == 108.25f && read.Elapsed() == 108.25f,
          "TT_Timer Play resumes accumulation after its input frame");
    manager->Elapse(16777216.0f - 108.25f);
    timer.Tick(9.0f, 1.0f);
    timer.Tick(9.0f, 1.0f);
    read.Tick(9.0f, 1.0f, 0);
    Check(timer.Elapsed() == 16777216.0f && read.Elapsed() == 16777216.0f,
          "TT_Timer and TT_GetTime retain binary32 precision");
    Check(timer.Tick(9.0f, 1.0f, 3) == CKBR_OK, "TT_Timer Off ends execution");
    read.Tick(9.0f, 1.0f, 0);
    Check(timer.Elapsed() == 16777216.0f && read.Elapsed() == 0.0f,
          "TT_Timer Off resets the manager and leaves the output unchanged");
}

} // namespace

int main() {
    CKContext *context = nullptr;
    int result = 0;
    try {
        Check(CKStartUp() == CK_OK, "start CK");
        Check(CKCreateContext(&context, nullptr, 0,
                              CK_CONFIG_DISABLEDINPUT | CK_CONFIG_DISABLEDSOUND) == CK_OK,
              "create CK context");
        new ToolboxClock(context);
        CheckChrono(context);
        CheckTimerAndGetTime(context);
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        result = 1;
    }
    if (context)
        CKCloseContext(context);
    CKShutdown();
    return result;
}
