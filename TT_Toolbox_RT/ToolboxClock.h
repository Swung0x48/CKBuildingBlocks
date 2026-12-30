#pragma once
#include "TimeManager.h"
#include "MotorSettings.h"
#include "../SnapshotSupport.h"

// These controls are shared by the toolbox behaviors in one context.
class ToolboxClock final : public TimeManager
#if CKBB_SNAPSHOTS
    , public ckbb::Support
#endif
{
public:
    explicit ToolboxClock(CKContext* context) : TimeManager(context) {}

    static ToolboxClock* Get(CKContext* context) {
        return static_cast<ToolboxClock*>(GetManager(context));
    }

    CKBOOL chronoOn = FALSE;
    float volume = 1.0f;
    float globalVolume = 1.0f;
    MotorChannelSettings channels[3]{};

#if CKBB_SNAPSHOTS
    CKSTRING Transfer(ckbb::Archive io) override {
        io.Field(m_Timing, m_Time, chronoOn, volume, globalVolume);
        for (auto& channel : channels)
            io.Field(channel.pitchMax, channel.pitchMin, channel.vMax, channel.vMin,
                     channel.vFadeIn, channel.vFadeOut);
        return io.good ? nullptr : "toolbox clock and motor settings";
    }
#endif
};
