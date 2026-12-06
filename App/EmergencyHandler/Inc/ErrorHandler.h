#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#include "stdint.h"

typedef enum {
    ERROR_ADC_INIT,
    ERROR_RELAY_INIT,
    ERROR_NTC_OUT_OF_RANGE,
    ERROR_OVERCURRENT,
    ERROR_COUNT
} ErrorCode_t;

typedef union {
    struct {
        uint32_t measured_mV;
        uint32_t threshold_mV;
    } relay;

    struct {
        int32_t temperature_mC;
        int32_t min_mC;
        int32_t max_mC;
    } ntc;

    struct {
        int32_t current_A_mA;
        int32_t current_B_mA;
        int32_t current_C_mA;
        int32_t trip_limit_ma;
    } ocp;
} ErrorDetails_t;

void ErrorHandler_Init(void);
void Error_Report(ErrorCode_t code, const ErrorDetails_t *details);
void ErrorHandler_SetErrorNotify(void (*ErrorNotifyCallback)(void));
void ErrorHandler_SetOnErrorsClearedCallback(void (*callback)(void));
void ErrorHandler_NotifyErrorClear();
void ErrorHandler_AttachOCP();

#endif