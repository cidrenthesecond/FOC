#include "SimplePll.h"
#include "arm_math.h"
#include "PID.h"

#define SWITCHING_FREQUENCY (1000.0f)
#define SAMPLING_TIME              (1.0f/SWITCHING_FREQUENCY)
static float estimatedAngle;
static float estimatedVelocity;
static PID *regulator;

static float DegreesToRadians(float angleInDegrees)
{
    return angleInDegrees*3.14f/180.0f;
}

static float RadiansToDegrees(float angleInRadians)
{
    return angleInRadians*180.0f/3.14f;
}

static float SpeedToRPM(float speed)
{
    return speed * 60.0f / 6.28f;
}

void SimplePLL_Init()
{
    regulator = PID_Create();
    estimatedAngle = 0;
    estimatedVelocity = 0;
    PID_SetKp(regulator,1.0f);
    PID_SetKi(regulator,1.0f);
    PID_SetTs(regulator,SAMPLING_TIME);
}

void SimplePLL_Start()
{
    estimatedAngle = 0;
    estimatedVelocity = 0;
    PID_Reset(regulator);
}

Speed_Feedback_t SimplePLL_GetFeedback(int16_t current_A, int16_t current_B, int16_t current_C)
{
    //convert to amperes
    float a = current_A/1000.0f;
    float b = current_B/1000.0f;

    float alpha,beta;
    arm_clarke_f32(a,b,&alpha,&beta);

    float sin = arm_sin_f32(estimatedAngle);
    float cos = arm_cos_f32(estimatedAngle);

    float error = cos*alpha + sin*beta;

    estimatedVelocity = PID_Compute(regulator,error);
    estimatedAngle    += estimatedVelocity*SAMPLING_TIME;

    Speed_Feedback_t result = {
        .angle = (uint32_t)(RadiansToDegrees(estimatedAngle)*10.0f),
        .velocity = (int32_t)(SpeedToRPM(estimatedVelocity))
    };

    return result;
}

void SImplePLL_End()
{

}