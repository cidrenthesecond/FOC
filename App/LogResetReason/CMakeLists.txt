add_library(LogResetReason
    LogResetReason.c
)

target_include_directories(LogResetReason
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(LogResetReason
    PRIVATE
        Logger
        stm32cubemx
)