# MeshModifiers
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Behaviors BEHAVIORS_SRCS)
ckbb_add_module(MeshModifiers SOURCES MeshModifiers.cpp MeshModifiers.rc ${BEHAVIORS_SRCS})

ckbb_tests_enabled(MeshModifiers _module_tests_enabled)
if (_module_tests_enabled)
    add_executable(MeshNoiseContextTest tests/NoiseContextTest.cpp
            Behaviors/Noise.cpp Behaviors/MeshModificationsCallback.cpp)
    target_link_libraries(MeshNoiseContextTest PRIVATE CK2 VxMath)
    target_compile_features(MeshNoiseContextTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(MeshNoiseContextTest)
    add_test(NAME MeshNoiseContextTest COMMAND MeshNoiseContextTest)
endif ()
