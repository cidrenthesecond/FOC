#include "SpeedFeedback.h"
#include "Moving_Avarage_Filter.h"
#include "PulseCountVelocity_static.h"
#include "bsp.h"
#include "stm32h5xx_ll_tim.h"
#include "GPIO_Driver.h"
#include <stdint.h>

#define FULL_ANGLE_DECY_DEGREES 3600u
#define FILTER_KERNEL 4

//CONFIG START
static const uint16_t Encoder_Poles           	 = 1000; //4000
static const uint8_t  Encoder_Edges_Counted   	 = 2;
static const uint8_t  Encoder_Channels_Counted	 = 2;
static const uint32_t Measurement_Frequency      = 1000; //hz

static uint8_t Encoder_Switch_Direction = 1;

//CONFIG END

static uint32_t Encoder_PulsesPerRevolution; 
static uint32_t Measurement_Factor;          
static uint16_t old_num_pulses;
static int32_t total_pulses;
// static volatile uint16_t index_offset;

static int32_t CalculateVelocity(int16_t delta);
static uint32_t CalculateAngleFromDelta(int16_t delta);

static MovingAvarage speedFilter;
static uint8_t filterIsInit = 0;

void Encoder_Start()
{
	Encoder_PulsesPerRevolution = Encoder_Poles*Encoder_Edges_Counted*Encoder_Channels_Counted;
	Measurement_Factor          = (60*Measurement_Frequency)/Encoder_PulsesPerRevolution;
	old_num_pulses              = 0;
	total_pulses                = 0;
	//index_offset                = 0;

	GPIO_Enable_Encoder_PWR();
	GPIO_Enable_Translator();
	if(!filterIsInit)
	{
		speedFilter = MovingAvarage_Init(FILTER_KERNEL);
		filterIsInit = 1;
	}
	MovingAvarage_Reset(speedFilter);
	MUX_Select_Encoder_Source(DIFERENTIAL);
	LL_TIM_SetCounter(ENCODER_TIMER, 0);
	LL_TIM_EnableCounter(ENCODER_TIMER);
}

Speed_Feedback_t Encoder_GetFeedback()
{
	uint16_t num_pulses = LL_TIM_GetCounter(ENCODER_TIMER);
	int16_t delta = (int16_t)(num_pulses - old_num_pulses);

	Speed_Feedback_t result;
	result.velocity = CalculateVelocity(delta);
	result.velocity = MovingAvarage_Filter(speedFilter, result.velocity);
	result.angle    = CalculateAngleFromDelta(delta);
	old_num_pulses = num_pulses;
	return result;
}

static int32_t CalculateVelocity(int16_t delta)
{
    if (delta == 0)
        return 0;

    int32_t velocity = (int32_t)delta * (int32_t)Measurement_Factor;

	return (Encoder_Switch_Direction) ? -velocity : velocity;
}

static uint32_t CalculateAngleFromDelta(int16_t delta)
{
	if(Encoder_Switch_Direction)
		total_pulses -= (int32_t)delta;
	else
		total_pulses += (int32_t)delta;

	uint32_t ppr = Encoder_PulsesPerRevolution;
	int32_t signed_rev = total_pulses % (int32_t)ppr;
	if (signed_rev < 0)
	{
		signed_rev += (int32_t)ppr;
	}

	uint32_t counts_in_rev = (uint32_t)signed_rev;
	return (counts_in_rev * (uint32_t)FULL_ANGLE_DECY_DEGREES) / ppr;
}

void Encoder_AssignZero()
{
	old_num_pulses =  LL_TIM_GetCounter(ENCODER_TIMER);
	total_pulses       = 0;
}

void Encoder_Stop()
{
	old_num_pulses = 0;
	GPIO_Disable_Translator();
	GPIO_Disable_Encoder_PWR();
	LL_TIM_DisableCounter(ENCODER_TIMER);
	LL_TIM_SetCounter(ENCODER_TIMER, 0);
}
