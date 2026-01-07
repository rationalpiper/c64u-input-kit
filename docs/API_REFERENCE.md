# API Reference

Complete documentation for all public types, constants, and functions in c64u-input-kit.

---

## Types

### input_u8

```c
typedef unsigned char input_u8;
```

8-bit unsigned integer type used throughout the API. Equivalent to `unsigned char`.

---

## Constants

### Button Masks

Individual button constants for use with `input_pressed()` and `input_held()`.

| Constant | Value | Binary | Physical Key |
|----------|-------|--------|--------------|
| `INPUT_UP` | 0x01 | 0000 0001 | Shift + CRSR DN/UP |
| `INPUT_DOWN` | 0x02 | 0000 0010 | CRSR DN/UP |
| `INPUT_LEFT` | 0x04 | 0000 0100 | Shift + CRSR RT/LT |
| `INPUT_RIGHT` | 0x08 | 0000 1000 | CRSR RT/LT |
| `INPUT_FIRE` | 0x10 | 0001 0000 | RETURN or SPACE |
| `INPUT_BACK` | 0x20 | 0010 0000 | RUN/STOP |

### Convenience Masks

| Constant | Value | Binary | Contains |
|----------|-------|--------|----------|
| `INPUT_DIRS` | 0x0F | 0000 1111 | UP, DOWN, LEFT, RIGHT |
| `INPUT_ALL` | 0x3F | 0011 1111 | All 6 buttons |

### Usage

```c
/* Check single button */
if (input_pressed(INPUT_FIRE)) { /* ... */ }

/* Check multiple buttons (any) */
if (input_pressed(INPUT_UP | INPUT_DOWN)) { /* ... */ }

/* Check all direction buttons */
input_u8 dir = input_pressed(INPUT_DIRS);

/* Check all buttons */
input_u8 all = input_pressed(INPUT_ALL);
```

---

## Functions

### input_init

```c
void input_init(void);
```

Initialize the input module. Call once at program startup.

**Behavior:**
- Clears all internal state
- Starts ~3 second startup blocking period (180 frames at 60fps)
- During blocking, all input is suppressed (returns 0)

**Parameters:** None

**Returns:** void

**Example:**

```c
void main(void) {
    input_init();  /* Initialize once */

    for (;;) {
        input_update();
        /* ... */
    }
}
```

**Notes:**
- Must be called before `input_update()`
- Startup blocking prevents accidental input during disk/program load
- Safe to call multiple times (resets state)

---

### input_update

```c
void input_update(void);
```

Update input state by scanning the keyboard. Call once per frame.

**Behavior:**
1. If in blocking period: decrements counter, clears all state, returns
2. Shifts previous raw sample to history
3. Scans CIA1 keyboard matrix for navigation keys
4. Applies 2-sample debounce (key must be pressed in 2 consecutive frames)
5. Maps physical keys to navigation buttons (with shift modifier handling)
6. Updates edge detection state (previous = current, current = new)

**Parameters:** None

**Returns:** void

**Example:**

```c
for (;;) {
    input_update();  /* MUST call before checking input */

    if (input_pressed(INPUT_FIRE)) {
        /* Handle press */
    }
}
```

**Notes:**
- Call exactly once per frame
- Call BEFORE `input_pressed()` or `input_held()`
- Calling multiple times per frame causes missed edge events

---

### input_pressed

```c
input_u8 input_pressed(input_u8 mask);
```

Edge detection: returns buttons that transitioned from released to pressed this frame.

**Parameters:**
- `mask` - Bitmask of buttons to check (OR of `INPUT_*` constants)

**Returns:**
- Bitmask of buttons that were just pressed (rising edge)
- Only includes buttons specified in `mask`
- A button appears in the result for exactly one frame when first pressed

**Formula:**

```c
result = (current_state & ~previous_state) & mask
```

**Example:**

```c
/* Check single button */
if (input_pressed(INPUT_FIRE)) {
    activate();  /* Fires once per press */
}

/* Check multiple buttons */
input_u8 pressed = input_pressed(INPUT_DIRS);
if (pressed & INPUT_UP)   navigate_up();
if (pressed & INPUT_DOWN) navigate_down();

/* Check if ANY button was pressed */
if (input_pressed(INPUT_ALL)) {
    /* Something was pressed */
}
```

**Use cases:**
- Menu selection (single activation per press)
- Toggles (flip state once per press)
- Navigation without repeat
- One-shot actions

---

### input_held

```c
input_u8 input_held(input_u8 mask);
```

Level detection: returns buttons currently held down.

**Parameters:**
- `mask` - Bitmask of buttons to check (OR of `INPUT_*` constants)

**Returns:**
- Bitmask of buttons currently pressed (debounced)
- Only includes buttons specified in `mask`
- Returns the same value every frame while button is held

**Formula:**

```c
result = current_state & mask
```

**Example:**

```c
/* Check if button is held */
if (input_held(INPUT_UP)) {
    scroll_up();  /* Fires every frame while held */
}

/* Get all held direction buttons */
input_u8 held = input_held(INPUT_DIRS);

/* Combine with pressed for key repeat */
input_u8 pressed = input_pressed(INPUT_DIRS);
if (pressed) {
    handle_direction(pressed);
    repeat_timer = INITIAL_DELAY;
} else if (held && repeat_timer == 0) {
    handle_direction(held);
    repeat_timer = REPEAT_RATE;
}
```

**Use cases:**
- Key repeat logic (with timer)
- Continuous scrolling
- Detecting modifier state
- Charging/power-up actions

---

## Internal Details

### Debounce Algorithm

The module uses 2-sample debounce:

```
raw_sample[0]: Most recent hardware read
raw_sample[1]: Previous hardware read

debounced = raw_sample[0] & raw_sample[1]
```

A key is considered pressed only if pressed in both consecutive frames. This adds 1 frame of latency but eliminates contact bounce artifacts.

### Startup Blocking

After `input_init()`, input is suppressed for ~180 frames (~3 seconds at 60fps):

```c
if (blocking_frames > 0) {
    blocking_frames--;
    /* All input returns 0 */
    return;
}
```

This prevents accidental input during disk/program load when keys may be held from previous operations.

### Physical Key Scanning

Only rows 0, 1, 6, 7 of the CIA1 keyboard matrix are scanned (optimization for navigation-only input):

| Row | Keys Scanned |
|-----|--------------|
| 0 | CRSR DN/UP (Col 7), CRSR RT/LT (Col 2), RETURN (Col 1) |
| 1 | Left SHIFT (Col 7) |
| 6 | Right SHIFT (Col 4) |
| 7 | SPACE (Col 4), RUN/STOP (Col 7) |

### Cursor Key Mapping

The C64 has only 2 physical cursor keys:
- **CRSR DN/UP**: Down by default, Up when Shift held
- **CRSR RT/LT**: Right by default, Left when Shift held

The module automatically handles this mapping:

```c
if (cursor_key_pressed) {
    if (shift_held) {
        result |= INPUT_UP;   /* or INPUT_LEFT */
    } else {
        result |= INPUT_DOWN; /* or INPUT_RIGHT */
    }
}
```

---

## Memory Usage

| Item | Size |
|------|------|
| `blocking_frames` | 1 byte |
| `raw_sample[2]` | 2 bytes |
| `debounced` | 1 byte |
| `prev_state` | 1 byte |
| `curr_state` | 1 byte |
| **Total RAM** | **7 bytes** |

Code size is approximately 350 bytes (varies with compiler optimization settings).
