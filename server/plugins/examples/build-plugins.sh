#!/bin/bash
# Build Example Plugins
# Builds all example plugins for the WebSocket Chat server

set -e

EXAMPLES_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PLUGIN="${1:-all}"
CONFIG="${2:-Release}"

build_plugin() {
    local plugin_name="$1"
    local plugin_dir="$EXAMPLES_DIR/$plugin_name"
    
    if [ ! -d "$plugin_dir" ]; then
        echo "Error: Plugin directory not found: $plugin_dir"
        return 1
    fi
    
    echo ""
    echo "========================================"
    echo "Building: $plugin_name"
    echo "========================================"
    echo ""
    
    local build_dir="$plugin_dir/build"
    
    # Clean existing build directory
    if [ -d "$build_dir" ]; then
        echo "Cleaning existing build directory..."
        rm -rf "$build_dir"
    fi
    
    mkdir -p "$build_dir"
    cd "$build_dir"
    
    # Configure
    echo "Configuring CMake..."
    cmake ..
    
    # Build
    echo ""
    echo "Building..."
    cmake --build . --config "$CONFIG"
    
    # Copy output to plugin directory
    echo ""
    echo "Copying output..."
    
    if [ -f "$plugin_name.so" ]; then
        cp "$plugin_name.so" "$plugin_dir/plugin.so"
        echo "Created: plugin.so"
    elif [ -f "$CONFIG/$plugin_name.dll" ]; then
        cp "$CONFIG/$plugin_name.dll" "$plugin_dir/plugin.dll"
        echo "Created: plugin.dll"
    else
        echo "Warning: No output file found"
        return 1
    fi
    
    echo ""
    echo "✓ $plugin_name built successfully!"
    cd "$EXAMPLES_DIR"
    return 0
}

# Main execution
echo "WebSocket Chat - Example Plugin Builder"
echo "========================================="
echo ""

plugins=()

if [ "$PLUGIN" = "all" ]; then
    # Find all plugin directories (those with CMakeLists.txt)
    for dir in "$EXAMPLES_DIR"/*; do
        if [ -d "$dir" ] && [ -f "$dir/CMakeLists.txt" ]; then
            plugins+=("$(basename "$dir")")
        fi
    done
else
    plugins=("$PLUGIN")
fi

if [ ${#plugins[@]} -eq 0 ]; then
    echo "Error: No plugins found to build"
    exit 1
fi

echo "Plugins to build: ${plugins[*]}"
echo ""

success_count=0
fail_count=0

for plugin_name in "${plugins[@]}"; do
    if build_plugin "$plugin_name"; then
        ((success_count++))
    else
        ((fail_count++))
    fi
done

# Summary
echo ""
echo "========================================"
echo "Build Summary"
echo "========================================"
echo "Success: $success_count"
echo "Failed:  $fail_count"

if [ $fail_count -eq 0 ]; then
    echo ""
    echo "✓ All plugins built successfully!"
    exit 0
else
    echo ""
    echo "✗ Some plugins failed to build"
    exit 1
fi
