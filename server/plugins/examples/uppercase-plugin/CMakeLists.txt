cmake_minimum_required(VERSION 3.10)
project(uppercase-plugin)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build as shared library
add_library(uppercase-plugin SHARED ../uppercase.cpp)

# Set output name
set_target_properties(uppercase-plugin PROPERTIES
    OUTPUT_NAME "plugin"
    PREFIX ""
    SUFFIX ".so"
)

# Hide symbols by default
set_target_properties(uppercase-plugin PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
)

# Copy manifest to build directory
add_custom_command(TARGET uppercase-plugin POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_SOURCE_DIR}/manifest.json
        ${CMAKE_BINARY_DIR}/manifest.json
)
