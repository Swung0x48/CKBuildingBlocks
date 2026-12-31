# TT_ParticleSystems_RT

ckbb_add_module(TT_ParticleSystems_RT
        SOURCES TT_ParticleSystems_RT.cpp
                ParticleGuids.h
                Particle.h
                Particle.cpp
                ParticleTools.h
                ParticleTools.cpp
                ParticleManager.h
                ParticleManager.cpp
                ParticleEmitter.h
                ParticleEmitter.cpp
                PointEmitter.h
                PointEmitter.cpp
                LineEmitter.h
                LineEmitter.cpp
                PlanarEmitter.h
                PlanarEmitter.cpp
                CubicEmitter.h
                CubicEmitter.cpp
                DiscEmitter.h
                DiscEmitter.cpp
                ObjectEmitter.h
                ObjectEmitter.cpp
                CurveEmitter.h
                CurveEmitter.cpp
                CylindricalEmitter.h
                CylindricalEmitter.cpp
                SphericalEmitter.h
                SphericalEmitter.cpp
                TimePointEmitter.h
                TimePointEmitter.cpp
                WaveEmitter.h
                WaveEmitter.cpp
                ParticleSystemRenderCallbacks.h
                ParticleSystemRenderCallbacks.cpp
                ParticleSystemDeflectors.cpp
                ParticleSystemInteractors.cpp
                ParticleSystemMeshes.cpp
                GeneralParticleSystem.h
                GeneralParticleSystem.cpp
                PointParticleSystem.cpp
                LinearParticleSystem.cpp
                PlanarParticleSystem.cpp
                CubicParticleSystem.cpp
                DiscParticleSystem.cpp
                ObjectParticleSystem.cpp
                CurveParticleSystem.cpp
                CylindricalParticleSystem.cpp
                SphericalParticleSystem.cpp
                TimeDependentPointParticleSystem.cpp
                WaveParticleSystem.cpp
)
ckbb_tests_enabled(TT_ParticleSystems_RT _module_tests_enabled)
if (_module_tests_enabled AND TARGET TT_ParticleSystems_RTStatic)
    add_executable(ParticleInteractorsTest tests/ParticleInteractorsTest.cpp)
    target_link_libraries(ParticleInteractorsTest PRIVATE TT_ParticleSystems_RTStatic CK2 VxMath)
    target_compile_features(ParticleInteractorsTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(ParticleInteractorsTest)
    add_test(NAME ParticleInteractorsTest COMMAND ParticleInteractorsTest)
endif ()

if (_module_tests_enabled AND TARGET TT_ParticleSystems_RTStatic AND TARGET CK2_3DStatic)
    add_executable(ParticleLifetimeTest tests/ParticleLifetimeTest.cpp)
    target_link_libraries(ParticleLifetimeTest PRIVATE TT_ParticleSystems_RTStatic CK2_3DStatic)
    target_compile_features(ParticleLifetimeTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(ParticleLifetimeTest)
    add_test(NAME ParticleLifetimeTest COMMAND ParticleLifetimeTest)
endif ()

if (_module_tests_enabled AND TARGET TT_ParticleSystems_RTStatic AND TARGET CK2_3DStatic)
    add_executable(ParticleBoundsTest tests/ParticleBoundsTest.cpp)
    target_link_libraries(ParticleBoundsTest PRIVATE TT_ParticleSystems_RTStatic CK2_3DStatic)
    target_compile_features(ParticleBoundsTest PRIVATE cxx_std_17)
    ckbb_configure_test_runtime(ParticleBoundsTest)
    add_test(NAME ParticleBoundsTest COMMAND ParticleBoundsTest)
endif ()
