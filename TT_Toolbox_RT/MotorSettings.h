#ifndef MOTOR_SETTINGS_H
#define MOTOR_SETTINGS_H

// Motor sound settings, loaded by TT_LoadMotorSettings
// and used by TT_MotorSound

// Structure to hold motor sound settings for one channel
struct MotorChannelSettings
{
    float pitchMax;   // Maximum pitch
    float pitchMin;   // Minimum pitch
    float vMax;       // Maximum velocity for this channel
    float vMin;       // Minimum velocity for this channel
    float vFadeIn;    // Velocity at which gain starts fading in
    float vFadeOut;   // Velocity at which gain starts fading out
};

// Linear interpolation helper function
inline float MotorLerp(float value, float outMin, float outMax, float inMax, float inMin)
{
    if (inMax == inMin)
        return outMax;
    return (outMin - outMax) / (inMax - inMin) * (value - inMin) + outMax;
}

#endif
