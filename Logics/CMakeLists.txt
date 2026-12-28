# Logics
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Behaviors BEHAVIORS_SRCS)
ckbb_add_module(Logics SOURCES Logics.cpp Logics.rc ${BEHAVIORS_SRCS})

ckbb_tests_enabled(Logics _module_tests_enabled)
if (_module_tests_enabled)
    add_executable(LogicsLocalDataTest tests/LocalDataTest.cpp
            Behaviors/Calculator.cpp Behaviors/DoOp.cpp)
    target_link_libraries(LogicsLocalDataTest PRIVATE CK2 VxMath)
    target_compile_features(LogicsLocalDataTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(LogicsLocalDataTest)
    add_test(NAME LogicsLocalDataTest COMMAND LogicsLocalDataTest)

    add_executable(LogicsRandomContextTest tests/RandomContextTest.cpp
            Behaviors/perlin.cpp Behaviors/Random.cpp)
    target_link_libraries(LogicsRandomContextTest PRIVATE CK2 VxMath)
    target_compile_features(LogicsRandomContextTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(LogicsRandomContextTest)
    add_test(NAME LogicsRandomContextTest COMMAND LogicsRandomContextTest)
endif ()
