# Output directories
set(EXE_OUTPUT_DIR ${CMAKE_BINARY_DIR}/bin)
set(LIB_OUTPUT_DIR ${CMAKE_BINARY_DIR}/lib)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${EXE_OUTPUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${EXE_OUTPUT_DIR}")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${LIB_OUTPUT_DIR}")

function(dev_deploy_runtime_qt_executable TARGET_NAME)
    if(NOT TARGET ${TARGET_NAME})
        message(FATAL_ERROR "Target '${TARGET_NAME}' doesn't exist")
    endif()

    if (NOT DEFINED QT_UI_ENABLED)
        message(FATAL_ERROR "QT_UI_ENABLED is not defined")
    endif()

    if(NOT QT_UI_ENABLED)
        return()
    endif()

    get_target_property(TARGET_TYPE ${TARGET_NAME} TYPE)

    set(REQUIRED_TARGET_TYPE "EXECUTABLE")
    if (NOT TARGET_TYPE STREQUAL REQUIRED_TARGET_TYPE)
        message("Unable to deploy '${TARGET_NAME}': it has type '${TARGET_TYPE}', but '${REQUIRED_TARGET_TYPE}' type required for deploy. Skipping deploy.")
        return()
    endif()

    cmake_parse_arguments(PARSE_ARGV 1 "ARGS" "" "INCLUDE_PLUGINS" "")
    get_target_property(TARGET_DIR ${TARGET_NAME} RUNTIME_OUTPUT_DIRECTORY)

    if(UNIX AND NOT APPLE)
        set_target_properties(${TARGET_NAME} PROPERTIES
            BUILD_WITH_INSTALL_RPATH TRUE
            INSTALL_RPATH "$ORIGIN/lib"
        )
    endif()

    set(DEPLOY_EXECUTABLE "$<TARGET_FILE_NAME:${TARGET_NAME}>")
    if(APPLE)
        string(APPEND DEPLOY_EXECUTABLE ".app")
    endif()

    set(deploy_runtime_dependencies "")
    if(ARGS_INCLUDE_PLUGINS)
        list(APPEND deploy_runtime_dependencies INCLUDE_PLUGINS ${ARGS_INCLUDE_PLUGINS})
    endif()

    qt6_generate_deploy_script(
        TARGET ${TARGET_NAME}
        OUTPUT_SCRIPT deploy_runtime_qt_script
        CONTENT "
            set(QT_DEPLOY_BIN_DIR \".\")
            set(QT_DEPLOY_LIB_DIR \"lib\")
            set(QT_DEPLOY_PLUGINS_DIR \"plugins\")
            qt_deploy_runtime_dependencies(
                EXECUTABLE \"${DEPLOY_EXECUTABLE}\"
                ${deploy_runtime_dependencies}
            )
        "
    )

    add_custom_target(
        ${TARGET_NAME}_deploy
        COMMAND ${CMAKE_COMMAND} -DQT_DEPLOY_PREFIX=${TARGET_DIR} -P "${deploy_runtime_qt_script}"
        WORKING_DIRECTORY "${TARGET_DIR}"
        DEPENDS ${TARGET_NAME}
        COMMENT "Deploying runtime dependencies for ${TARGET_NAME}"
        VERBATIM
    )

    if (NOT DEV_DEPLOY_QT_RUNTIME)
        return()
    endif()

    add_custom_command(
        TARGET ${TARGET_NAME}
        POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E echo "Deploying ${TARGET_NAME}"
        COMMAND ${CMAKE_COMMAND} -DQT_DEPLOY_PREFIX=${TARGET_DIR} -P "${deploy_runtime_qt_script}"
        WORKING_DIRECTORY "${TARGET_DIR}"
        VERBATIM
    )
endfunction()
