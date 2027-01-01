#include "ScalarControl.h"
#include "ADC_Service.h"
#include "ScalarProfile.h"
#include "WaveGen.h"
#include "WaveGen_LUTs.h"
#include "PWM_Schemes.h"
#include "PWM_Driver.h"
#include "qstimers.h"
#include "Logger.h"
#include "SystemParameters.h"
#include "ControlUtility.h"
#include "PulseCountVelocity_static.h"
#include "stm32h5xx.h"
#include <stdio.h>

#define SWITCHING_FREQUENCY 1000.0f
#define FREQUENCY_TOLERANCE 0.001f
#define SCALER              0.8165f

#define DEFAULT_BENCH_PROFILE { \
    .target_rpm = 300.0f,       \
    .ramp_rpm_s = 30.0f         \
}                               \

static MotionRamp_t motionRamp;
static MotionProfile_t normalProfile = DEFAULT_BENCH_PROFILE;
static MotionProfile_t brakingProfile = {
    .target_rpm = 0.0f,
    .ramp_rpm_s = 100.0f
};

static WaveGen sin_wave;
static WaveGen cos_wave;
static float CurrentFrequency;
static uint8_t isBraking;

static void UpdateFrequency(void);
static uint8_t TimeoutAnalogFeedback();

void ScalarControl_Init()
{
    MotionRamp_Init(&motionRamp, &normalProfile, SWITCHING_FREQUENCY);
    sin_wave = WaveGen_Create(&SINE);
    cos_wave = WaveGen_Create(&COSINE);
    ScalarProfile_Init(230.0f, 0.0f, 50.0f,  0.0f);
    ADC_PrepareForControlLoop();
}

void ScalarControl_BeforeLaunch()
{
    CurrentFrequency = 0.0f;
    periodsSinceLastFrequencyChange = 0;
    MotionRamp_Reset(&motionRamp);
    MotionRamp_ApplyProfile(&motionRamp, &normalProfile, SWITCHING_FREQUENCY);
    WaveGen_Reset(sin_wave);
    WaveGen_Reset(cos_wave);
    WaveGen_SetFrequency(sin_wave, CurrentFrequency, SWITCHING_FREQUENCY);
    WaveGen_SetFrequency(cos_wave, CurrentFrequency, SWITCHING_FREQUENCY);
    ADC_PrepareForControlLoop();
    Encoder_Start();
}

void ScalarControl_Task()
{   
    Speed_Feedback_t speedFeedback = Encoder_GetFeedback();

    UpdateFrequency();

    float voltageMagnitude = SCALER *ScalarProfile_GetVoltage(Absolute_F(CurrentFrequency));
    VoltageVector_t vector = GetVoltageVector(WaveGen_Get(sin_wave),WaveGen_Get(cos_wave),voltageMagnitude);

    Analog_Feedback_t measurements;

    if(TimeoutAnalogFeedback())
        measurements = ADC_GetAnalogFeedback();
    else
    {
        LOG("ADC : Err : NoData");
    }

    Duty_t dutyCycles = SPWM(vector.alpha,vector.beta,(float)measurements.DcBus/1000.0f);

    if(CurrentFrequency < 0)
        dutyCycles = SwapPhases(dutyCycles);

    PWM_SetDuty(dutyCycles.duty_a,dutyCycles.duty_b,dutyCycles.duty_c);

    periodsSinceLastFrequencyChange++;

    ITM->PORT[0].u32 = (uint32_t)measurements.Currents.Current_A;
    ITM->PORT[1].u32 = (uint32_t)speedFeedback.velocity;
    ITM->PORT[2].u32 = (uint32_t)speedFeedback.angle;
}

void ScalarControl_ApplyBrake(bool enabled)
{
    if (enabled)
    {
        MotionRamp_ApplyProfile(&motionRamp,&brakingProfile,SWITCHING_FREQUENCY);
        isBraking = 1;
    }    
    else
    {
        MotionRamp_ApplyProfile(&motionRamp,&normalProfile, SWITCHING_FREQUENCY);
        isBraking = 0;
    }
        
}

bool ScalarControl_IsStopComplete(void)
{
    return if(fabsf(motionRamp.profile.target_rpm - motionRamp.current_rpm) <= RPM_TOLERANCE
                && motionRamp.profile.target_rpm == 0.0f)
            {
                isBraking = 0;
                return true;
            };
}

static uint8_t TimeoutAnalogFeedback()
{
    static qSTimer_t ADC_Timeout = QSTIMER_INITIALIZER;
    qSTimer_Set(&ADC_Timeout, 1);
    uint8_t isFeedbackReady;

    do{
        isFeedbackReady = ADC_IsFeedbackReady();
    } while (!qSTimer_Expired(&ADC_Timeout) && !isFeedbackReady);

    return isFeedbackReady;
}

void ScalarControl_SetSetpoint(float target)
{
    normalProfile.target_rpm = target;
    
    if(!isBraking) MotionRamp_ApplyProfile(*motionRamp, &normalProfile, SWITCHING_FREQUENCY);
}

static void UpdateFrequency(void)
{
    MotionRamp_Update(&motionRamp);

    float targetFrequency = RpmToElectricalFrequency(MotionRamp_GetCurrentRpm(&motionRamp),motorPolePairs);

    CurrentFrequency = targetFrequency;

    WaveGen_SetFrequency(sin_wave,AbsoluteFloat(CurrentFrequency),SWITCHING_FREQUENCY);
    WaveGen_SetFrequency(cos_wave,AbsoluteFloat(CurrentFrequency),SWITCHING_FREQUENCY);
}


