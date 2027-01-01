#include "ControlUtility.h"
#include <math.h>

VoltageVector_t GetVoltageVector(int32_t sinValue,int32_t cosValue,float magnitude) 
{
    float sinNorm = (float)sinValue / (float)INT32_MAX;
    float cosNorm = (float)cosValue / (float)INT32_MAX;

    VoltageVector_t result;
    result.alpha = cosNorm * magnitude;
    result.beta  = sinNorm * magnitude;

    return result;
}

bool MotionRamp_Init(MotionRamp_t *ramp, const MotionProfile_t *profile, float switchingFrequency_hz)
{
    if(ramp == NULL || profile == NULL) return false;
    if(MotionRamp_ApplyProfile(ramp, profile, switchingFrequency_hz) == false) return false;

    ramp->profile     = *profile;
    ramp->current_rpm = 0.0f;
    ramp->isInitialised = 1;
    return true;
}

bool MotionRamp_ApplyProfile(MotionRamp_t *ramp,const MotionProfile_t *profile,float switchingFrequency_hz)
{
    if(profile->ramp_rpm_s < 0.0f || switchingFrequency_hz <= 0.0f)
        return false;

    ramp->profile = *profile;
    ramp->step_rpm = profile->ramp_rpm_s / switchingFrequency_hz;
}

void MotionRamp_Update(MotionRamp_t *ramp)
{
    if(ramp == NULL || !ramp->isInitialised)
        return;

    float error = ramp->profile.target_rpm - ramp->current_rpm;

    if (error > ramp->step_rpm) 
        ramp->current_rpm += ramp->step_rpm;
    else if (error < -ramp->step_rpm)
        ramp->current_rpm -= ramp->step_rpm;
    else
        ramp->current_rpm = ramp->profile.target_rpm;
}
void  MotionRamp_Reset(MotionRamp_t *ramp)
{
    if(!ramp)
        return;

    ramp->current_rpm = 0.0f;
}

bool MotionRamp_IsComplete(const MotionRamp_t *ramp,float tolerance_rpm)
{
    return fabsf(ramp->profile.target_rpm - ramp->current_rpm) <= tolerance_rpm;
}

float MotionRamp_GetCurrentRpm(const MotionRamp_t *ramp)
{
    return ramp->current_rpm;
}

bool WaitForAdcFeedback(float timeout_seconds)
{
    (void)timeout_seconds;

    return true;
}

float RpmToElectricalFrequency(float rpm, float pole_pairs)
{
    return rpm * pole_pairs / 60.0f;
}



