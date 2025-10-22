cmake_minimum_required(VERSION 3.15)
project(add-plugin)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build shared library
add_library(add-plugin SHARED
    add.cpp
)

# Set output directory
set_target_properties(add-plugin PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Platform-specific settings
if(WIN32)
    set_target_properties(add-plugin PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
    )
else()
    set_target_properties(add-plugin PROPERTIES
        PREFIX ""
        SUFFIX ".so"
    )
endif()
