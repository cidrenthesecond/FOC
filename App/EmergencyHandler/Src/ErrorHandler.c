#include "ErrorHandler.h"
#include "PWM_Driver.h"
#include "GPIO_Driver.h"
#include "ADC_Service.h"
#include "Logger.h"
#include <stdint.h>
#include <stdio.h>
#include "qkernel.h"
#include "stdbool.h"
#include "string.h"

#include "qtasks.h"
#include "qqueues.h"

#define ERROR_BIT(code) (UINT32_C(1) << (code))
#define ERROR_QUEUE_LENGTH 10u

typedef struct {
    ErrorCode_t    code;
    ErrorDetails_t details;
} ErrorEvent_t;

static ErrorEvent_t errorQueueStorage[ERROR_QUEUE_LENGTH];
static qTask_t  errorTask;
static qQueue_t errorQueue;
static uint32_t latchedErrorMask;

static void (*ErrorNotifyTaskCallback)(void);
static void (*OnErrorsCleared)(void);

static void ErrorTaskCallback(qEvent_t event);
static void Error_ProcessInTask(ErrorEvent_t *error);
static void Error_LogEvent(ErrorCode_t code, const ErrorDetails_t *details);
static void Safety_TripOutputsNow();
static bool ProccessAck(void);
static void OnOvercurrentFromISR(int32_t ADC_Phase_A, int32_t ADC_Phase_B, int32_t ADC_Phase_C);

void ErrorHandler_Init()
{
    qQueue_Setup(&errorQueue,errorQueueStorage, sizeof(errorQueueStorage[0]), ERROR_QUEUE_LENGTH);
    qOS_Add_EventTask(&errorTask, ErrorTaskCallback, qHigh_Priority, NULL);
    qTask_Attach_Queue(&errorTask, &errorQueue, qQueueMode_Count, 1);
    latchedErrorMask = 0;

    ErrorNotifyTaskCallback = NULL;
    OnErrorsCleared = NULL;
}

static void ErrorTaskCallback(qEvent_t event)
{

    if(event->Trigger == byQueueCount)
    {
        ErrorEvent_t error;
        while (qQueue_Receive(&errorQueue, &error) == qTrue) {
            Error_ProcessInTask(&error);
        }
    }

    if(event->Trigger == byNotificationSimple)
    {
        if(ProccessAck() && OnErrorsCleared)
            OnErrorsCleared();
    }
}

static void Error_ProcessInTask(ErrorEvent_t *error)
{
    uint32_t bit = ERROR_BIT(error->code);
    bool firstOccurrence = (latchedErrorMask & bit) == 0u;

    latchedErrorMask |= bit;

    if(firstOccurrence)
        Error_LogEvent(error->code, &error->details);

    if(ErrorNotifyTaskCallback)
        ErrorNotifyTaskCallback();
}

static bool ProccessAck(void)
{
    LOG("ACK");
    uint32_t clearedBitsMask = 0;

    for(ErrorCode_t code = 0; code < ERROR_COUNT; code++)
    {
        uint32_t bit = ERROR_BIT(code);

        if((latchedErrorMask & bit) == 0u)
            continue;

        switch (code)
        {
            case ERROR_ADC_INIT:
                latchedErrorMask &= ~bit;
                clearedBitsMask  |= bit;
                break;
            case ERROR_RELAY_INIT:
                latchedErrorMask &= ~bit;
                clearedBitsMask  |= bit;
                break;
            case ERROR_NTC_OUT_OF_RANGE:
                //if success clear bit if not stop and return false
                break;
            case ERROR_OVERCURRENT:
                latchedErrorMask &= ~bit; // there is no way to test it for now
                clearedBitsMask  |= bit;
                break;
            default:
                break;
        }
    }

    char log[64];
    sprintf(log, "CLR : 0x%08lx", clearedBitsMask);
    LOG(log);

    if(latchedErrorMask == 0) return true;
    else return false;
}

void Error_Report(ErrorCode_t code, const ErrorDetails_t *details)
{
    if(code >= ERROR_COUNT || details == NULL)
        return;

    Safety_TripOutputsNow();

    ErrorEvent_t event = {
        .code   = code,
        .details = *details
    };

    qQueue_Send(&errorQueue, &event, QUEUE_SEND_TO_BACK);
}

void ErrorHandler_SetErrorNotify(void (*ErrorNotifyCallback)(void))
{
    if(ErrorNotifyCallback == NULL) return;

    ErrorNotifyTaskCallback = ErrorNotifyCallback;    
}

void ErrorHandler_SetOnErrorsClearedCallback(void (*callback)(void))
{
    if(callback == NULL) return;

    OnErrorsCleared = callback;
}

void ErrorHandler_NotifyErrorClear()
{
    qTask_Notification_Send(&errorTask, NULL);
}

void ErrorHandler_AttachOCP()
{
    ADC_Set_OCP_ISR(OnOvercurrentFromISR);
}

static void Error_LogEvent(ErrorCode_t code, const ErrorDetails_t *details)
{
    char log [64];
    switch (code)
    {
        case ERROR_ADC_INIT:
            LOG("Check Inverver Power Supply");
            break;
        case ERROR_RELAY_INIT:
            sprintf(log, "Relay : %lumV : %lumV", details->relay.measured_mV,details->relay.threshold_mV);
            LOG(log);
            break;
        case ERROR_NTC_OUT_OF_RANGE:
            sprintf(log,"NTC : Err : Ht Temp %ld mC",details->ntc.temperature_mC);
            LOG(log);
            break;
        case ERROR_OVERCURRENT:
            sprintf(log, "OCP : Triggered : %ld : %ld : %ld",
            details->ocp.current_A_mA,details->ocp.current_B_mA,details->ocp.current_C_mA);
            LOG(log);
        default:
            break;
    }
}

static void Safety_TripOutputsNow()
{
    PWM_ESTOP();
    GPIO_Disable_Encoder_PWR();
    GPIO_Disable_Translator();
}

static void OnOvercurrentFromISR(int32_t ADC_Phase_A, int32_t ADC_Phase_B, int32_t ADC_Phase_C)
{
    ErrorDetails_t details;
    details.ocp.current_A_mA  = ADC_Phase_A;
    details.ocp.current_B_mA  = ADC_Phase_B;
    details.ocp.current_C_mA  = ADC_Phase_C;

    Error_Report(ERROR_OVERCURRENT, &details);
}

