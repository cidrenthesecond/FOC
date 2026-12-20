add_library(SpeedFeedback STATIC
    Src/PulseCountVelocity_static.c
)

target_include_directories(SpeedFeedback
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
    PRIVATE
        ${BSP_INCLUDE_DIR} #for encoder
)

target_link_libraries(SpeedFeedback
    PRIVATE
        GPIO_Driver
        stm32cubemx
        DSP
)

