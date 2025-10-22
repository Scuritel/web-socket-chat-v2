cmake_minimum_required(VERSION 3.15)
project(echo-plugin)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build shared library
add_library(echo-plugin SHARED
    echo.cpp
)

# Export all symbols by default
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fvisibility=default")

# Set output directory
set_target_properties(echo-plugin PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

# Platform-specific settings
if(WIN32)
    set_target_properties(echo-plugin PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
    )
else()
    set_target_properties(echo-plugin PROPERTIES
        PREFIX ""
        SUFFIX ".so"
    )
endif()

