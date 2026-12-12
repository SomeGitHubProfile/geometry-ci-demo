function(enable_coverage TARGET_NAME)
    if(NOT ENABLE_COVERAGE)
        return()
    endif()

    if(NOT TARGET "${TARGET_NAME}")
        message(FATAL_ERROR "Coverage target '${TARGET_NAME}' does not exist")
    endif()

    get_target_property(TARGET_TYPE "${TARGET_NAME}" TYPE)
    if(TARGET_TYPE STREQUAL "INTERFACE_LIBRARY")
        message(
            FATAL_ERROR
            "Cannot instrument INTERFACE target '${TARGET_NAME}'. "
            "Instrument the targets that compile its headers instead."
        )
    endif()

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(COVERAGE_COMPILE_OPTIONS
            "$<$<COMPILE_LANGUAGE:CXX>:--coverage>"
            "$<$<COMPILE_LANGUAGE:CXX>:-O0>"
            "$<$<COMPILE_LANGUAGE:CXX>:-g>"
            "$<$<COMPILE_LANGUAGE:CXX>:-fprofile-abs-path>"
        )
        set(COVERAGE_LINK_OPTIONS --coverage)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" OR CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
        set(COVERAGE_COMPILE_OPTIONS
            "$<$<COMPILE_LANGUAGE:CXX>:-fprofile-instr-generate>"
            "$<$<COMPILE_LANGUAGE:CXX>:-fcoverage-mapping>"
            "$<$<COMPILE_LANGUAGE:CXX>:-O0>"
            "$<$<COMPILE_LANGUAGE:CXX>:-g>"
        )
        set(COVERAGE_LINK_OPTIONS -fprofile-instr-generate)
    else()
        message(FATAL_ERROR "Coverage is not configured for compiler '${CMAKE_CXX_COMPILER_ID}'")
    endif()

    target_compile_options("${TARGET_NAME}" PRIVATE ${COVERAGE_COMPILE_OPTIONS})

    if(
        TARGET_TYPE STREQUAL "EXECUTABLE"
        OR TARGET_TYPE STREQUAL "SHARED_LIBRARY"
        OR TARGET_TYPE STREQUAL "MODULE_LIBRARY"
    )
        target_link_options("${TARGET_NAME}" PRIVATE ${COVERAGE_LINK_OPTIONS})
    endif()

    message(STATUS "Coverage enabled for ${TARGET_NAME}")
endfunction()
