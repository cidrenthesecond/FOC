#include "LogResetReason.h"
#include "stm32h5xx.h"
#include "Logger.h"
#include "stdint.h"
#include <stdio.h>

#define RESET_REASON_COUNT 6u
#define REASON_MAX_LENGTH          5u

#define CLEAR_REASON_MASK          (1u << 23)
#define RESET_REASON_LPWR          (1u << 31)
#define RESET_REASON_WWDG          (1u << 30)
#define RESET_REASON_IWDG          (1u << 29)
#define RESET_REASON_SOFT          (1u << 28)
#define RESET_REASON_POR           (1u << 27)
#define RESET_REASON_PIN           (1u << 26)

typedef struct {
    uint32_t   mask;
    const char *name;
} ResetReasonEntry_t;

static const ResetReasonEntry_t resetReasonTable[RESET_REASON_COUNT] = {
    {RESET_REASON_LPWR,"LPWR"},
    {RESET_REASON_WWDG,"WWDG"},
    {RESET_REASON_IWDG,"IWDG"},
    {RESET_REASON_SOFT,"SOFT"},
    {RESET_REASON_POR,"POR"},
    {RESET_REASON_PIN,"PIN"}
};

void LOG_ResetReason()
{
    uint32_t resetReasonMask = RCC->RSR;

    char log[64];

    //fuck error handling
    uint8_t index = 0;
    index = sprintf(log, "RST : REASON :");

    uint8_t matchedCount = 0;

    for(uint8_t i = 0; i < RESET_REASON_COUNT;i++)
    {
        if(resetReasonMask & resetReasonTable[i].mask)
        {
            const char *separator = (matchedCount == 0) ? " " : ", ";
            index += sprintf(&log[index],"%s%s",separator,resetReasonTable[i].name);
            matchedCount++;
        }
    }

    if(matchedCount == 0)
        sprintf(&log[index], " NONE");

    LOG(log);

    RCC->RSR |= CLEAR_REASON_MASK;
}