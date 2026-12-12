add_library(geometry_maths INTERFACE)
add_library(geometry::maths ALIAS geometry_maths)
set_target_properties(geometry_maths PROPERTIES LINKER_LANGUAGE CXX)
target_include_directories(geometry_maths INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(
    geometry_maths
    INTERFACE
    geometry::shared_utils
)
