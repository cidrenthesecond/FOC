#include "Moving_Avarage_Filter.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define ERROR_CODE INT32_MAX

typedef struct MovingAvarage_struct{
    int32_t *dataPtr;
    int64_t sum;
    uint8_t kernel;
    uint8_t putIndex;
    uint8_t gotFirstSample;
}MovingAvarage_struct;

MovingAvarage MovingAvarage_Init(const uint8_t kernel)
{
    if(kernel == 0)
        return NULL;

    MovingAvarage result = malloc(sizeof(MovingAvarage_struct));
    
    result -> dataPtr = calloc(kernel,sizeof(int32_t));
    result -> sum = 0;
    result -> kernel = kernel;
    result -> putIndex = 0;
    result -> gotFirstSample = 0;
    return result;
}

static int32_t OnFirstSample(MovingAvarage f, int32_t sample)
{
    for(uint8_t i = 0; i< f->kernel; i++)
        f->dataPtr[i] = sample;

    f->gotFirstSample = 1;
    f->sum = (int64_t)sample*(f->kernel);
    return sample;
}

int32_t      MovingAvarage_Filter(MovingAvarage filter, int32_t inputSample)
{
    if( filter == NULL || filter -> dataPtr == NULL ) 
        return ERROR_CODE;

    if(!(filter->gotFirstSample))
        return OnFirstSample(filter,inputSample);

    filter -> sum -= filter -> dataPtr[filter -> putIndex];
    filter -> dataPtr[filter->putIndex] = inputSample;
    filter -> sum += inputSample;

    filter -> putIndex = (filter -> putIndex + 1) % filter -> kernel;

    return (int32_t)(filter->sum / filter->kernel);
}

void MovingAvarage_Reset(MovingAvarage filter)
{
    memset((filter->dataPtr), 0, sizeof(int32_t)*(filter -> kernel));
    filter -> sum = 0;
    filter -> putIndex = 0;
    filter -> gotFirstSample = 0;
}

void          MovingAvarage_Destroy(MovingAvarage filter)
{
    free(filter->dataPtr);
    free(filter);
}