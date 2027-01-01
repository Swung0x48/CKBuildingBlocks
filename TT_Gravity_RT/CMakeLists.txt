# TT_Gravity_RT

aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Behaviors BEHAVIORS_SRCS)
ckbb_add_module(TT_Gravity_RT
        SOURCES TT_Gravity_RT.cpp ${BEHAVIORS_SRCS}
)

ckbb_tests_enabled(TT_Gravity_RT _module_tests_enabled)
if (_module_tests_enabled AND TARGET CK2_3DStatic)
    add_executable(ExtraMotionTest tests/ExtraMotionTest.cpp Behaviors/Extra.cpp)
    target_compile_features(ExtraMotionTest PRIVATE cxx_std_17)
    target_include_directories(ExtraMotionTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(ExtraMotionTest PRIVATE CK2_3DStatic)
    if (COMMAND ckre_copy_runtime_dependencies)
        ckre_copy_runtime_dependencies(ExtraMotionTest)
    endif ()
    add_test(NAME ExtraMotionTest COMMAND ExtraMotionTest)
    set_tests_properties(ExtraMotionTest PROPERTIES WORKING_DIRECTORY "$<TARGET_FILE_DIR:CK2>")

    add_executable(RealShadowMappingGeometryTest tests/RealShadowMappingGeometryTest.cpp)
    target_compile_features(RealShadowMappingGeometryTest PRIVATE cxx_std_17)
    target_link_libraries(RealShadowMappingGeometryTest PRIVATE CK2_3DStatic)
    if (COMMAND ckre_copy_runtime_dependencies)
        ckre_copy_runtime_dependencies(RealShadowMappingGeometryTest)
    endif ()
    add_test(NAME RealShadowMappingGeometryTest COMMAND RealShadowMappingGeometryTest)
    set_tests_properties(RealShadowMappingGeometryTest PROPERTIES
            TIMEOUT 60
            WORKING_DIRECTORY "$<TARGET_FILE_DIR:CK2>"
    )

    add_executable(SkyStateTest tests/SkyStateTest.cpp Behaviors/Sky.cpp)
    target_compile_features(SkyStateTest PRIVATE cxx_std_17)
    target_link_libraries(SkyStateTest PRIVATE CK2_3DStatic)
    if (COMMAND ckre_copy_runtime_dependencies)
        ckre_copy_runtime_dependencies(SkyStateTest)
    endif ()
    add_test(NAME SkyStateTest COMMAND SkyStateTest)
    set_tests_properties(SkyStateTest PROPERTIES WORKING_DIRECTORY "$<TARGET_FILE_DIR:CK2>")
endif ()

if (_module_tests_enabled AND TARGET TT_Gravity_RTStatic)
    add_executable(ExtraRotationTest tests/ExtraRotationTest.cpp)
    target_link_libraries(ExtraRotationTest PRIVATE VxMath)
    target_compile_features(ExtraRotationTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(ExtraRotationTest)
    add_test(NAME ExtraRotationTest COMMAND ExtraRotationTest)
endif ()

if (_module_tests_enabled AND TARGET TT_Gravity_RTStatic)
    add_executable(ExtraStateTest tests/ExtraStateTest.cpp)
    target_link_libraries(ExtraStateTest PRIVATE CK2 VxMath)
    target_compile_features(ExtraStateTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(ExtraStateTest)
    add_test(NAME ExtraStateTest COMMAND ExtraStateTest)

    add_executable(SimpleShadowStateTest tests/SimpleShadowStateTest.cpp)
    target_link_libraries(SimpleShadowStateTest PRIVATE CK2 VxMath)
    target_compile_features(SimpleShadowStateTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(SimpleShadowStateTest)
    add_test(NAME SimpleShadowStateTest COMMAND SimpleShadowStateTest)
endif ()
