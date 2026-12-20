#include "ScalarControlSensored.h"
#include "ControlUtility.h"
#include "PID.h"
#include "ScalarProfile.h"
#include "WaveGen.h"
#include "WaveGen_LUTs.h"
#include "stdint.h"
#include "PWM_Schemes.h"
#include "PWM_Driver.h"
#include "ADC_Service.h"
#include "SpeedFeedback.h"
#include "PulseCountVelocity_static.h"
#include <stdint.h>
#include "stm32h5xx.h"

#define SWITCHING_FREQUENCY 1000
#define POLE_PAIRS 1.0f
#define SCALER              0.8165f

typedef struct {
    float Ki;
    float Kp;
    float Ts;
} SpeedRegulator_Params_t;

typedef struct {
    int32_t target_rpm;
    int32_t ramp_rpm_s;
} MotionProfile_t;

#define DEFAULT_BENCH_PROFILE {\
    .target_rpm = 200,         \
    .ramp_rpm_s = 30           \
}                              \

#define DEFAULT_MAINS_PROFILE {\
    .target_rpm = 2860,        \
    .ramp_rpm_s = 400          \
}                              \

#define DEFAULT_BENCH_BRAKING_PROFILE { \
    .target_rpm  = 0,                   \
    .ramp_rpm_s = 100                   \
}                                       \

#define DEFAULT_MAINS_BRAKING_PROFILE {\
    .target_rpm = 0,                   \
    .ramp_rpm_s = 1000                 \
}                                      \

static MotionProfile_t motionProfile  = DEFAULT_BENCH_PROFILE;
static MotionProfile_t brakingProfile = DEFAULT_MAINS_BRAKING_PROFILE; 

static float MotorSpeedSetpoint;//rpm
static float setpointStep = 0;
static MotionProfile_t *assignedMotionProfile;

static void AssignMotionProfile(MotionProfile_t *profile)
{
    assignedMotionProfile = profile;
    setpointStep                = (float)assignedMotionProfile->ramp_rpm_s / (float)SWITCHING_FREQUENCY;
}

static void UpdateSetpoint()
{
    float targetRPM = (float)assignedMotionProfile->target_rpm;
    float error = targetRPM - MotorSpeedSetpoint;

    if(error > setpointStep)
        MotorSpeedSetpoint += setpointStep;
    else if(error < -setpointStep)
        MotorSpeedSetpoint -= setpointStep;
    else
        MotorSpeedSetpoint = assignedMotionProfile->target_rpm;
}

static PID* speedRegulator;

static SpeedRegulator_Params_t speedRegulator_Params = {
    .Ki = 1.0f,//1.0f
    .Kp = 1.0f,//1.0f
    .Ts = 1.0f/(float)SWITCHING_FREQUENCY
};

// filtr predkosci

static WaveGen  sinWave;
static WaveGen  cosWave;
static int32_t  lastRPM;


static float Absolute_F(float x);

void ScalarControlSensored_Init()
{
    sinWave = WaveGen_Create(&SINE);
    cosWave = WaveGen_Create(&COSINE);
    WaveGen_SetFrequency(sinWave, 0.0f, SWITCHING_FREQUENCY);
    WaveGen_SetFrequency(cosWave, 0.0f, SWITCHING_FREQUENCY);
    ScalarProfile_Init(230.0f, 0.0f, 50.0f,  0.0f);

    speedRegulator = PID_Create();
    PID_Init(speedRegulator);
    PID_SetKp(speedRegulator, speedRegulator_Params.Kp);
    PID_SetKi(speedRegulator, speedRegulator_Params.Ki);
    PID_SetTs(speedRegulator, speedRegulator_Params.Ts);
    PID_SetSaturation(speedRegulator, 180.0f);

    ADC_PrepareForControlLoop();
}

void ScalarControlSensored_BeforeLaunch()
{   
    PID_Reset(speedRegulator);
    Encoder_Start();
    //PID_parameters attach
    PID_Reset(speedRegulator);
    WaveGen_Reset(sinWave);
    WaveGen_Reset(cosWave);
    ADC_PrepareForControlLoop();
    AssignMotionProfile(&motionProfile);
    MotorSpeedSetpoint = 0.0f;
}

void ScalarControlSensored_Task()
{
    UpdateSetpoint();

    Speed_Feedback_t feedback = Encoder_GetFeedback();

    float error = MotorSpeedSetpoint - (float)(feedback.velocity);

    float slip    = PID_Compute(speedRegulator, (float)error);

    float command          = slip + (float)MotorSpeedSetpoint;
    float frequencySet     = (command * POLE_PAIRS)/60.0f;//RPM to hz
    float voltageMagnitude = SCALER * ScalarProfile_GetVoltage(Absolute_F(frequencySet));
    WaveGen_SetFrequency(sinWave, Absolute_F(frequencySet), SWITCHING_FREQUENCY);
    WaveGen_SetFrequency(cosWave, Absolute_F(frequencySet), SWITCHING_FREQUENCY);

    VoltageVector_t vector = GetVoltageVector(WaveGen_Get(sinWave),WaveGen_Get(cosWave),voltageMagnitude);

    // while(!ADC_IsFeedbackReady())
    //     ;

    Analog_Feedback_t measurements = ADC_GetAnalogFeedback();

    Duty_t duty = SVPWM(vector.alpha, vector.beta, (float)measurements.DcBus/1000.0f);

    if(frequencySet < 0)
        duty = SwapPhases(duty);

    PWM_SetDuty(duty.duty_a, duty.duty_b, duty.duty_c);

    lastRPM = feedback.velocity;

    ITM->PORT[0].u32 = (uint32_t)measurements.Currents.Current_A;
    ITM->PORT[1].u32 = (uint32_t)feedback.velocity;
    ITM->PORT[2].u32 = (uint32_t)MotorSpeedSetpoint;
}

void ScalarControlSensored_ApplyBrake(bool enabled)
{
    if(enabled)
        AssignMotionProfile(&brakingProfile);
    else
        AssignMotionProfile(&motionProfile);
}

void ScalarControlSensored_SetSetpoint(float target)
{
    motionProfile.target_rpm = (int32_t)target;
}

bool ScalarControlSensored_IsBrakingComplete()
{
    return MotorSpeedSetpoint == 0.0f && lastRPM == 0;
}

static float Absolute_F(float x)
{
    if(x >= 0.0f)
        return x;
    else
        return -x;
}