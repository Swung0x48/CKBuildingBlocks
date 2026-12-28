set(CKBB_TEST_MODULES "" CACHE STRING "Building block test modules; empty selects all")

function(ckbb_tests_enabled MODULE OUT_VAR)
    set(enabled OFF)
    if (CKBB_BUILD_TESTS AND BUILD_TESTING)
        if (NOT CKBB_TEST_MODULES OR MODULE IN_LIST CKBB_TEST_MODULES)
            set(enabled ON)
        endif ()
    endif ()
    set(${OUT_VAR} ${enabled} PARENT_SCOPE)
endfunction()

function(ckbb_configure_test_runtime target)
    set_target_properties(${target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
    if (WIN32)
        foreach (_runtime IN ITEMS CK2 VxMath SDL3::SDL3)
            if (TARGET ${_runtime})
                get_target_property(_type ${_runtime} TYPE)
                if (_type STREQUAL "SHARED_LIBRARY")
                    add_custom_command(TARGET ${target} POST_BUILD
                            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                            "$<TARGET_FILE:${_runtime}>" "$<TARGET_FILE_DIR:${target}>"
                            VERBATIM)
                endif ()
            endif ()
        endforeach ()
    endif ()
endfunction()
