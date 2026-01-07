# Oscar64 Compiler Notes

Important notes for using c64u-input-kit with the Oscar64 compiler.

---

## Critical: Function Pointer Issue

**DO NOT call input functions through function pointers.**

### Symptoms

When input functions are called via function pointers:
- Phantom button presses detected constantly
- UI scrolls/navigates without user input
- Edge detection fails (buttons appear held instead of pressed once)
- Behavior is inconsistent and hard to debug

### Wrong (Causes Bugs)

```c
/* Platform abstraction with function pointers */
typedef struct {
    void (*input_init)(void);
    void (*input_update)(void);
    input_u8 (*input_pressed)(input_u8 mask);
    input_u8 (*input_held)(input_u8 mask);
} Platform;

Platform plat;
plat.input_update = input_update;
plat.input_pressed = input_pressed;

/* Calling through pointer - FAILS */
plat.input_update();
if (plat.input_pressed(INPUT_FIRE)) {  /* BUG! */
    /* ... */
}
```

### Correct (Works)

```c
#include "input_kit.h"

/* Call functions directly */
input_update();
if (input_pressed(INPUT_FIRE)) {  /* OK */
    /* ... */
}
```

### Root Cause

Oscar64's handling of function pointers across compilation units has issues when:
- The function is defined in a separate .c file with its own `#pragma region`
- Static variables in the called module may not be accessed correctly
- Pointer-to-function calls may use different calling conventions

This is a known limitation of Oscar64 and may be fixed in future versions.

---

## Memory Pragma

The input module uses a memory pragma to ensure variables are placed correctly:

```c
#pragma region( main, 0x0a00, 0xd000, , , {code, data, bss, heap, stack} )
```

### What This Does

- Places code, data, and variables in the $0A00-$CFFF range
- Avoids conflicts with:
  - Zero page ($00-$FF)
  - Stack ($0100-$01FF)
  - Screen RAM ($0400-$07FF in default config)
  - I/O registers ($D000+)

### If Your Main App Uses Different Memory

If your main application uses a different memory configuration, you may need to modify `input_kit.c`:

1. Open `input_kit.c`
2. Find the `#pragma region` line at the top
3. Adjust to match your memory map

Or ensure your main app uses the same pragma.

---

## Volatile Variables

All static state variables in input_kit.c are marked `volatile`:

```c
static volatile input_u8 blocking_frames;
static volatile input_u8 raw_sample[2];
static volatile input_u8 debounced;
static volatile input_u8 prev_state;
static volatile input_u8 curr_state;
```

### Why Volatile

- Prevents aggressive optimization that could remove or reorder memory access
- Ensures consistent behavior when module is compiled separately
- Required for correct cross-module access with Oscar64

### Do Not Remove

Removing `volatile` may cause subtle bugs that are hard to diagnose.

---

## Build Configuration

### Include Paths

Add the input-kit src directory to your include path:

```batch
oscar64 -i=kits/input-kit/src ...
```

### Source Files

Include `input_kit.c` in your build:

```batch
oscar64 main.c kits/input-kit/src/input_kit.c -o=program.prg
```

### Complete Build Example

```batch
@echo off
set OSCAR64=C:\path\to\oscar64.exe

%OSCAR64% ^
    -i=kits/input-kit/src ^
    -i=src ^
    src/main.c ^
    kits/input-kit/src/input_kit.c ^
    -o=out/program.prg

if errorlevel 1 exit /b 1
echo Build OK
```

---

## Diagnostic Approach

If you encounter input issues, follow this diagnostic process:

### Step 1: Verify Direct Function Calls

Ensure you're calling functions directly, not through pointers:

```c
/* Check your code for patterns like: */
fn_ptr();           /* BAD */
struct.fn_ptr();    /* BAD */
(*fn_ptr)();        /* BAD */

/* Replace with: */
input_update();     /* GOOD */
input_pressed(m);   /* GOOD */
```

### Step 2: Check Memory Layout

Verify state variables are in valid RAM:

```c
/* Add debug code temporarily */
#include <stdio.h>

void debug_addresses(void) {
    printf("blocking: %04x\n", (unsigned)&blocking_frames);
    printf("curr:     %04x\n", (unsigned)&curr_state);
}
```

Safe range: $0A00-$CFFF

Problem indicators:
- $0400-$07FF: Conflict with screen RAM
- $D000+: Conflict with I/O registers
- Below $0A00: Potential zero page/stack conflict

### Step 3: Test in Isolation

Create minimal test program:

```c
#include "input_kit.h"

#define VIC_BORDER (*(volatile unsigned char*)0xD020)

void main(void) {
    input_init();

    for (;;) {
        input_update();

        if (input_pressed(INPUT_FIRE)) {
            VIC_BORDER++;
        }
    }
}
```

If this works but your full app doesn't, the issue is in how your app calls the input functions.

### Step 4: Verify on Real Hardware

Emulators may mask or exhibit different behavior than real hardware. Always test on:
- Real C64 with disk drive
- C64U (Ultimate 64)

---

## Common Issues and Solutions

### Issue: Input Works in Emulator, Fails on Hardware

**Cause:** Timing differences, memory layout differences

**Solution:**
1. Check memory pragma matches your hardware setup
2. Ensure no memory conflicts with hardware-specific features
3. Test with minimal program first

### Issue: All Buttons Appear Pressed

**Cause:** Usually function pointer issue or uninitialized state

**Solution:**
1. Verify direct function calls
2. Ensure `input_init()` is called before `input_update()`
3. Check volatile markers on state variables

### Issue: No Input Detected At All

**Cause:** Startup blocking, missing update call, or build issue

**Solution:**
1. Wait 3+ seconds after program start
2. Verify `input_update()` is being called each frame
3. Check that `input_kit.c` is included in build
4. Verify include path is correct

---

## Revision History

| Date | Change |
|------|--------|
| 2026-01-07 | Initial version for c64u-input-kit v1.0 |
