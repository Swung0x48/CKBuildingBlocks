# TT_Toolbox_RT

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Behaviors BEHAVIORS_SRCS)
ckbb_add_module(TT_Toolbox_RT
        SOURCES TT_Toolbox_RT.cpp
                ToolboxGuids.h
                TimeManager.h
                TimeManager.cpp
                DebugManager.h
                DebugManager.cpp
                DXManager.h
                DXManager.cpp
                ${BEHAVIORS_SRCS}
)

if (CKBB_X87_KERNELS)
    set_property(SOURCE Behaviors/SetDynamicPosition.cpp APPEND PROPERTY COMPILE_DEFINITIONS CKBB_X87_KERNELS=1)
endif ()

ckbb_tests_enabled(TT_Toolbox_RT _module_tests_enabled)
if (_module_tests_enabled)
    add_executable(TTToolboxTimeTest
            tests/TimeTest.cpp
            Behaviors/Chrono.cpp
            Behaviors/GetTime.cpp
            Behaviors/Timer.cpp
            TimeManager.cpp
    )
    target_compile_features(TTToolboxTimeTest PRIVATE cxx_std_17)
    target_include_directories(TTToolboxTimeTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(TTToolboxTimeTest PRIVATE CK2 VxMath)
    set_target_properties(TTToolboxTimeTest PROPERTIES
            RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
    if (WIN32 AND TARGET SDL3::SDL3)
        get_target_property(_sdl_type SDL3::SDL3 TYPE)
        if (_sdl_type STREQUAL "SHARED_LIBRARY")
            add_custom_command(TARGET TTToolboxTimeTest POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:TTToolboxTimeTest>"
                    VERBATIM)
        endif ()
    endif ()
    add_test(NAME TTToolboxTimeTest COMMAND TTToolboxTimeTest)
endif ()

if (_module_tests_enabled AND TARGET CK2_3DStatic)
    add_executable(DynamicPositionTest tests/DynamicPositionTest.cpp Behaviors/SetDynamicPosition.cpp)
    target_compile_features(DynamicPositionTest PRIVATE cxx_std_17)
    target_include_directories(DynamicPositionTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(DynamicPositionTest PRIVATE CK2_3DStatic)
    if (COMMAND ckre_copy_runtime_dependencies)
        ckre_copy_runtime_dependencies(DynamicPositionTest)
    endif ()
    add_test(NAME DynamicPositionTest COMMAND DynamicPositionTest)
    set_tests_properties(DynamicPositionTest PROPERTIES WORKING_DIRECTORY "$<TARGET_FILE_DIR:CK2>")
endif ()
