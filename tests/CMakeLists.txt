set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${EXE_OUTPUT_DIR}/tests")

include(Catch)

add_subdirectory(maths)
add_subdirectory(domain)
add_subdirectory(application)
add_subdirectory(presentation)

if(QT_UI_ENABLED)
    add_subdirectory(ui)
endif()
