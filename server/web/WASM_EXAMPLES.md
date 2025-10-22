# Example: Creating a Simple WASM Library

This example shows how to create a simple C library and compile it to WebAssembly.

## Simple Math Library (C)

Create a file `math_lib.c`:

```c
// math_lib.c
#include <emscripten.h>

EMSCRIPTEN_KEEPALIVE
int add(int a, int b) {
    return a + b;
}

EMSCRIPTEN_KEEPALIVE
int multiply(int a, int b) {
    return a * b;
}

EMSCRIPTEN_KEEPALIVE
int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

EMSCRIPTEN_KEEPALIVE
double power(double base, int exponent) {
    double result = 1.0;
    for (int i = 0; i < exponent; i++) {
        result *= base;
    }
    return result;
}
```

## Compile to WASM

```bash
# Install Emscripten (one-time setup)
git clone https://github.com/emscripten-core/emsdk.git
cd emsdk
./emsdk install latest
./emsdk activate latest
source ./emsdk_env.sh  # On Windows: emsdk_env.bat

# Compile to WASM
emcc math_lib.c -o math_lib.wasm \
  -s EXPORTED_FUNCTIONS='["_add","_multiply","_factorial","_power"]' \
  -s EXPORTED_RUNTIME_METHODS='["ccall","cwrap"]' \
  -O3
```

## Load in the Web UI

1. Open http://localhost:5173
2. Navigate to the "Library Loader (.so/.dll)" tab
3. Click "Choose Library File" and select `math_lib.wasm`
4. The library will load and show all exported functions

## Test Functions

Once loaded, try these tests:

**Add Function:**
- Function: `add`
- Arguments: `5, 10`
- Expected Result: `15`

**Multiply Function:**
- Function: `multiply`  
- Arguments: `7, 6`
- Expected Result: `42`

**Factorial Function:**
- Function: `factorial`
- Arguments: `5`
- Expected Result: `120`

**Power Function:**
- Function: `power`
- Arguments: `2, 8`
- Expected Result: `256`

## Creating a Plugin (.so/.dll)

For WebSocket chat plugins, see the main server documentation. These need to:

1. Export specific C functions that match the plugin interface
2. Be compiled as shared libraries (.so on Linux, .dll on Windows)
3. Implement command handlers
4. Be uploaded through the Plugin Management tab

## Notes

- WASM runs in a sandboxed environment for security
- Functions must be explicitly exported during compilation
- The browser WebAssembly API handles memory management
- Complex libraries may need additional Emscripten flags
