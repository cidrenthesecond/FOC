#ifndef CONTROL_UTILITY_H
#define CONTROL_UTILITY_H

#include "stdint.h"
#include "stdbool.h"

typedef struct {
    float alpha;
    float beta;
} VoltageVector_t;

VoltageVector_t GetVoltageVector(int32_t sinValue,int32_t cosValue,float magnitude);

typedef struct {
    float target_rpm;
    float ramp_rpm_s;
} MotionProfile_t;

typedef struct {
    MotionProfile_t profile;
    float current_rpm;
    float step_rpm;
    uint8_t isInitialised;
} MotionRamp_t;

bool  MotionRamp_Init(MotionRamp_t *ramp, const MotionProfile_t *profile, float switchingFrequency_hz);
bool  MotionRamp_ApplyProfile(MotionRamp_t *ramp, const MotionProfile_t *profile, float switchingFrequency_hz);
void  MotionRamp_Update(MotionRamp_t *ramp);
void  MotionRamp_Reset(MotionRamp_t *ramp);
bool  MotionRamp_IsComplete(const MotionRamp_t *ramp);
float MotionRamp_GetCurrentRpm(const MotionRamp_t *ramp);

bool WaitForAdcFeedback(float timeout_seconds);
float RpmToElectricalFrequency(float rpm, float pole_pairs);

#endif