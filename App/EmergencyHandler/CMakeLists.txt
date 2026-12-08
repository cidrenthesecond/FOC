add_library(ErrorHandler STATIC
    Src/ErrorHandler.c
)

target_include_directories(ErrorHandler
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

target_link_libraries(ErrorHandler
    PRIVATE
        PWM_Driver
        GPIO_Driver
        ADC_Interface
        ADC_Service
        Logger
        quarkts
)