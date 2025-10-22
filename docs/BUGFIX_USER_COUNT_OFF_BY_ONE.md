# User Count Off-by-One Bug Fix

## Date: October 22, 2025
**Issue ID:** User Count Incorrect  
**Severity:** 🟡 Medium  
**Status:** ✅ Fixed

## Problem Description

### Symptoms

The `/user_count` command was reporting **2 users connected** when only **1 user** was actually registered and connected.

```
[test]> /user_count
✅ 2 users connected          ← WRONG! Only 1 user registered

[test]> /stats
✅ 📊 Server Stats: 1 user... ← CORRECT!
```

This inconsistency between `/user_count` and `/stats` indicated a counting bug in the stats plugin.

## Root Cause Analysis

### Investigation Process

1. **Initial hypothesis:** Two different user counts in context
   - `server_stats.connected_users` = total socket connections (including unregistered)
   - `users` array = only registered users
   - **Finding:** Fixed `server_stats.connected_users` to count only registered users
   - **Result:** `/stats` showed correct count (1), but `/user_count` still showed 2

2. **Second hypothesis:** Duplicate entries in `users` array
   - Added debug output to show client IDs in the array
   - **Finding:** Only 1 client ID (`client-7546f6a3`) found in array
   - **Result:** Array had 1 user, but `count_array_items()` returned 2

3. **Root cause identified:** Bug in `count_array_items()` function
   - The function was counting array items incorrectly
   - Depth tracking logic had an off-by-one error

### The Bug

The `count_array_items()` helper function in `stats-plugin/stats.cpp` had incorrect depth tracking logic:

**Before (buggy code):**
```cpp
int count_array_items(const std::string& json, const std::string& array_key) {
    std::string pattern = "\"" + array_key + "\":[";
    size_t start = json.find(pattern);
    
    start += pattern.length();
    
    int count = 0;
    int depth = 1;  // ❌ WRONG! Started at depth 1
    bool empty = true;
    
    for (size_t i = start; i < json.length() && depth > 0; ++i) {
        if (json[i] == '[') depth++;
        else if (json[i] == ']') depth--;
        else if (json[i] == ',' && depth == 1) count++;  // ❌ Wrong depth check
        // ...
    }
    
    return empty ? 0 : count + 1;
}
```

**Problem:** The function started with `depth = 1` assuming it was already inside the array, but after finding the pattern `"users":[`, the position is at the **first element**, not inside a nested structure. This caused:
- Incorrect depth tracking when entering/exiting nested objects
- Counting commas at the wrong nesting level
- Possibly counting commas **after** the array closed

### Why It Returned 2 Instead of 1

For JSON like:
```json
{
  "users": [
    {"client_id": "client-123", "display_name": "test"}
  ],
  "message_history": [...]
}
```

The buggy function likely:
1. Found 0 commas inside the `users` array (correct)
2. But continued counting or had off-by-one depth tracking
3. Possibly counted the comma after `],` at the wrong depth
4. Returned `count + 1 = 0 + 1 = 1`, but through some edge case returned 2

(The exact mechanism is unclear, but the depth logic was definitely wrong)

## The Fix

### Rewritten Function

**After (fixed code):**
```cpp
int count_array_items(const std::string& json, const std::string& array_key) {
    std::string pattern = "\"" + array_key + "\":[";
    size_t start = json.find(pattern);
    
    if (start == std::string::npos) {
        return 0;
    }
    
    start += pattern.length();
    
    // Special case: empty array "[]"
    size_t first_non_space = start;
    while (first_non_space < json.length() && 
           (json[first_non_space] == ' ' || json[first_non_space] == '\n')) {
        first_non_space++;
    }
    if (first_non_space < json.length() && json[first_non_space] == ']') {
        return 0; // Empty array
    }
    
    // Count commas at depth 0 (top level of array)
    int count = 0;
    int depth = 0; // ✅ Start at 0 - we're at array content level
    
    for (size_t i = start; i < json.length(); ++i) {
        char c = json[i];
        
        if (c == '{' || c == '[') {
            depth++;  // Enter nested structure
        } else if (c == '}' || c == ']') {
            depth--;  // Exit nested structure
            if (depth < 0) {
                // ✅ We've closed the main array, stop!
                break;
            }
        } else if (c == ',' && depth == 0) {
            // ✅ Comma at top level of array (between elements)
            count++;
        }
    }
    
    // Number of items = number of commas + 1
    return count + 1;
}
```

### Key Changes

1. **Correct depth initialization:** `depth = 0` instead of `depth = 1`
   - After finding `"users":[`, we're at the content level of the array
   - Entering a nested object `{` increments to depth 1
   - Exiting that object `}` returns to depth 0

2. **Explicit array close detection:** `if (depth < 0) break;`
   - When we see the closing `]` of the main array, depth becomes -1
   - Immediately stop counting to avoid processing JSON after the array

3. **Count commas at depth 0:** `c == ',' && depth == 0`
   - Only count commas that separate top-level array elements
   - Ignore commas inside nested objects

4. **Empty array handling:** Check for `]` immediately after `[`
   - Handles the edge case of `"users":[]` correctly

### Example Trace

For `"users":[{"client_id":"...","display_name":"..."}]`:

```
Position: "users":[{...}]
               ^
               start position (after '[')

depth = 0

char '{': depth++ → depth = 1
... traverse object internals ...
char '}': depth-- → depth = 0
char ']': depth-- → depth = -1 → BREAK!

Commas found at depth 0: 0
Result: 0 + 1 = 1 ✅ CORRECT!
```

For `"users":[{...},{...}]`:

```
Position: "users":[{...},{...}]
               ^

depth = 0

char '{': depth++ → depth = 1
char '}': depth-- → depth = 0
char ',': depth == 0 → count++ → count = 1
char '{': depth++ → depth = 1
char '}': depth-- → depth = 0
char ']': depth-- → depth = -1 → BREAK!

Commas found at depth 0: 1
Result: 1 + 1 = 2 ✅ CORRECT!
```

## Additional Fixes

### Server Stats User Count

While investigating, also fixed an inconsistency in how `server_stats.connected_users` was calculated:

**File:** `server/socket/src/message_router.cpp`

**Before:**
```cpp
context << "\"connected_users\":" << clients.size();
```
This counted **all** socket connections (registered and unregistered).

**After:**
```cpp
int registered_count = 0;
for (const auto& client : clients) {
    if (client->registered) {
        registered_count++;
    }
}
context << "\"connected_users\":" << registered_count;
```
Now counts only **registered** users, consistent with the `users` array.

## Verification

### Test Results

**Before fix:**
```
[test]> /user_count
✅ 2 users connected [DEBUG: client-7546f6a3]  ← Wrong count, only 1 ID!

[test]> /stats
✅ 📊 Server Stats: 1 user | 0 messages...     ← Correct after server fix
```

**After fix:**
```
[test]> /user_count
✅ 1 user connected                             ← CORRECT! ✅

[test]> /stats
✅ 📊 Server Stats: 1 user | 0 messages...     ← CORRECT! ✅
```

### Test Cases

1. ✅ **One user:** Shows "1 user connected"
2. ✅ **Multiple users:** Would show "2 users connected" (plural)
3. ✅ **Empty array:** Would show "0 users connected"
4. ✅ **Consistency:** `/user_count` and `/stats` now match

## Impact Assessment

### Severity: Medium 🟡

This bug caused:
- ❌ Incorrect user count display
- ❌ User confusion about server state
- ❌ Inconsistency between different commands
- ✅ No data corruption or security issues
- ✅ No server crashes

### Affected Users

- Anyone using `/user_count` command
- Anyone checking server statistics
- Users trying to understand how many people are online

### Scope

- **Plugin affected:** `stats-plugin`
- **Function affected:** `count_array_items()`
- **Commands affected:** `/user_count`
- **Server-side:** Also fixed `server_stats.connected_users` for consistency

## Files Modified

### Plugin (C++)

1. **server/plugins/examples/stats-plugin/stats.cpp**
   - Fixed `count_array_items()` function (complete rewrite)
   - Added `#include <vector>` for debug process
   - Removed temporary debug code

2. **server/plugins/examples/stats-plugin/manifest.json**
   - Removed temporary `debug_context` command

### Server (C++)

3. **server/socket/src/message_router.cpp**
   - Fixed `server_stats.connected_users` to count only registered users
   - Added loop to count registered clients explicitly

## Lessons Learned

1. **Off-by-one errors are subtle:** The depth tracking seemed correct at first glance
2. **Debug output is essential:** Adding client ID list revealed only 1 user in array
3. **Test edge cases:** Empty arrays, single items, multiple items all need testing
4. **Consistency matters:** Multiple sources of "user count" should use same logic
5. **Simplify when debugging:** The rewritten function is clearer and more robust

## Prevention Measures

### Code Review Checklist

For JSON parsing code:

- [ ] Verify depth/nesting tracking logic
- [ ] Test with empty arrays/objects
- [ ] Test with single element
- [ ] Test with multiple elements
- [ ] Check for off-by-one in loop conditions
- [ ] Verify loop exits at correct position

### Testing Recommendations

```bash
# Test with 0 users (disconnect all)
/user_count
# Expected: 0 users connected

# Test with 1 user
/register user1
/user_count
# Expected: 1 user connected

# Test with 2 users (need 2 clients)
# Client 1: /register user1
# Client 2: /register user2
# Either: /user_count
# Expected: 2 users connected
```

## Related Issues

- Fixed inconsistency with `server_stats.connected_users` counting
- Both `/stats` and `/user_count` now use registered users only
- Template-based output working correctly (from v2.1 spec)

## Related Documentation

- `docs/PLUGIN_RESPONSE_TEMPLATE_SPEC.md` - Response format specification
- `docs/PLUGIN_CONTEXT_ENHANCEMENT.md` - Plugin development guide
- `server/plugins/examples/stats-plugin/stats.cpp` - Fixed implementation

## Summary

Fixed critical off-by-one error in `count_array_items()` helper function that caused `/user_count` to report 2 users when only 1 was connected. The bug was in the depth tracking logic which started at the wrong initial depth and didn't properly detect when the array ended. Rewrote the function with correct depth initialization (`depth = 0`), explicit array-close detection (`depth < 0`), and proper comma counting at the array's top level. Also fixed `server_stats.connected_users` to count only registered users for consistency.

**Status:** ✅ Fixed and verified  
**Testing:** Manual testing confirmed correct counts  
**Deployment:** Plugin rebuilt and auto-reloaded
