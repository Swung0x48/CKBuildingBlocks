# Collision
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Behaviors BEHAVIORS_SRCS)
aux_source_directory(${CMAKE_CURRENT_SOURCE_DIR}/Managers MANAGERS_SRCS)
ckbb_add_module(Collision
        SOURCES
        CollisionBehaviors.cpp
        CollisionManager.cpp
        CollisionManager.h
        CKCollisionManager_AdvancedIntersectionFunctions.cpp
        CKCollisionManager_Detection.cpp
        CKCollisionManager_ToolsFunctions.cpp
        BoundariesManager2.cpp
        BoundariesManager2.h
        FloorManager.cpp
        FloorManager.h
        FloorTools.cpp
        FloorTools.h
        N3dGraph.cpp
        N3dGraph.h
        CalcCollision.cpp
        CalcCollision.h
        CollisionBehaviors.rc
        ${BEHAVIORS_SRCS}
        ${MANAGERS_SRCS}
        OUTPUT_NAME Collisions
)

ckbb_tests_enabled(Collision _module_tests_enabled)
if (_module_tests_enabled AND TARGET CollisionStatic)
    add_executable(CollisionPostLoadTest tests/CollisionPostLoadTest.cpp)
    target_link_libraries(CollisionPostLoadTest PRIVATE CollisionStatic CK2 VxMath)
    target_compile_features(CollisionPostLoadTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(CollisionPostLoadTest)
    add_test(NAME CollisionPostLoadTest COMMAND CollisionPostLoadTest)
endif ()
