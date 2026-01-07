# Integration Guide

Step-by-step instructions for integrating c64u-input-kit into your project.

---

## Step 1: Copy Files

Copy the `src/` directory contents to your project:

```
your-project/
├── kits/
│   └── input-kit/
│       └── src/
│           ├── input_kit.h
│           ├── input_kit.c
│           └── input_kit_hardware.h
└── src/
    └── main.c
```

All three files are required:
- `input_kit.h` - Public API header (include this)
- `input_kit.c` - Implementation (compile this)
- `input_kit_hardware.h` - CIA1 register definitions (auto-included by input_kit.c)

---

## Step 2: Update Build Script

Add the input-kit source directory to your include path and compile `input_kit.c`.

### Oscar64 Build Script Example

```batch
@echo off
set OSCAR64=C:\path\to\oscar64.exe

%OSCAR64% ^
    -i=kits/input-kit/src ^
    -i=src ^
    src/main.c ^
    kits/input-kit/src/input_kit.c ^
    -o=out/program.prg

if errorlevel 1 (
    echo Build failed!
    pause
    exit /b 1
)

echo Build successful: out/program.prg
```

Key flags:
- `-i=kits/input-kit/src` - Add input-kit to include path
- Include `input_kit.c` in the source file list

---

## Step 3: Include Header

In your main.c (or wherever you handle input):

```c
#include "input_kit.h"
```

This gives you access to:
- `input_u8` type
- `INPUT_UP`, `INPUT_DOWN`, etc. constants
- `input_init()`, `input_update()`, `input_pressed()`, `input_held()` functions

---

## Step 4: Initialize

Call `input_init()` once at program startup:

```c
void main(void) {
    /* Initialize input module */
    input_init();

    /* ... rest of initialization ... */

    /* Main loop */
    for (;;) {
        /* ... */
    }
}
```

This:
- Clears internal state
- Starts the ~3 second startup blocking period (180 frames at 60fps)

---

## Step 5: Main Loop Pattern

Call `input_update()` once per frame, BEFORE checking input:

```c
for (;;) {
    /* 1. Update input state (scans keyboard) */
    input_update();

    /* 2. Check for button presses */
    input_u8 pressed = input_pressed(INPUT_ALL);

    /* 3. Handle navigation */
    if (pressed & INPUT_UP)    { /* ... */ }
    if (pressed & INPUT_DOWN)  { /* ... */ }
    if (pressed & INPUT_LEFT)  { /* ... */ }
    if (pressed & INPUT_RIGHT) { /* ... */ }
    if (pressed & INPUT_FIRE)  { /* ... */ }
    if (pressed & INPUT_BACK)  { /* ... */ }

    /* 4. Render, wait for vsync, etc. */
}
```

---

## Step 6: Choose Detection Mode

### Edge Detection (`input_pressed`)

Returns buttons that transitioned from released to pressed THIS frame.

Use for:
- Menu selection
- One-shot actions
- Toggle switches

```c
if (input_pressed(INPUT_FIRE)) {
    activate_current_item();  /* Fires once per press */
}
```

### Level Detection (`input_held`)

Returns buttons currently held down.

Use for:
- Key repeat logic
- Continuous scrolling
- Detecting modifier state

```c
if (input_held(INPUT_UP)) {
    scroll_up();  /* Fires every frame while held */
}
```

---

## Common Integration Patterns

### Pattern 1: Simple Menu

```c
#include "input_kit.h"

static unsigned char menu_index = 0;
#define MENU_ITEMS 5

void handle_menu_input(void) {
    input_update();
    input_u8 pressed = input_pressed(INPUT_ALL);

    if (pressed & INPUT_UP) {
        if (menu_index > 0) menu_index--;
    }
    if (pressed & INPUT_DOWN) {
        if (menu_index < MENU_ITEMS - 1) menu_index++;
    }
    if (pressed & INPUT_FIRE) {
        activate_menu_item(menu_index);
    }
    if (pressed & INPUT_BACK) {
        close_menu();
    }
}
```

### Pattern 2: Menu with Key Repeat

```c
#include "input_kit.h"

static unsigned char repeat_delay = 0;
#define INITIAL_DELAY 15  /* Frames before repeat starts */
#define REPEAT_RATE   3   /* Frames between repeats */

void handle_scrolling_input(void) {
    input_update();

    /* Get both edge and level state */
    input_u8 pressed = input_pressed(INPUT_DIRS);
    input_u8 held = input_held(INPUT_DIRS);

    /* Initial press - handle immediately */
    if (pressed) {
        handle_direction(pressed);
        repeat_delay = INITIAL_DELAY;
        return;
    }

    /* Key held - handle repeat */
    if (held) {
        if (repeat_delay == 0) {
            handle_direction(held);
            repeat_delay = REPEAT_RATE;
        } else {
            repeat_delay--;
        }
    } else {
        repeat_delay = 0;
    }
}
```

### Pattern 3: Value Slider

```c
#include "input_kit.h"

static unsigned char slider_value = 50;

void handle_slider_input(void) {
    input_update();
    input_u8 pressed = input_pressed(INPUT_LEFT | INPUT_RIGHT);

    if (pressed & INPUT_LEFT) {
        if (slider_value > 0) slider_value--;
    }
    if (pressed & INPUT_RIGHT) {
        if (slider_value < 100) slider_value++;
    }
}
```

---

## Troubleshooting

### No Input Detected

1. **Check startup blocking:** Input is suppressed for ~3 seconds after `input_init()`. Wait or reduce `blocking_frames` in source.

2. **Check update order:** Always call `input_update()` BEFORE `input_pressed()` or `input_held()`.

3. **Check build includes:** Verify `-i=kits/input-kit/src` is in your build command.

### Phantom Button Presses

**Likely cause:** Using function pointers to call input functions.

```c
/* DON'T DO THIS */
void (*fn)(void) = input_update;
fn();
```

**Solution:** Call functions directly. See `OSCAR64_NOTES.md`.

### Input Too Sensitive / Bouncing

The 2-sample debounce should handle normal key bounce. If issues persist:

1. Check for electrical noise on the keyboard cable
2. Verify real hardware (emulators may behave differently)

### Input Delayed

1-frame delay is expected due to debounce. This is intentional and prevents bounce artifacts.

---

## File Reference

| File | Purpose | Include? | Compile? |
|------|---------|----------|----------|
| `input_kit.h` | Public API | Yes | No |
| `input_kit.c` | Implementation | No | Yes |
| `input_kit_hardware.h` | CIA1 registers | No | No |
