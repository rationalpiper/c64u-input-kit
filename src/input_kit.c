/*
 * input_kit.c - CIA1 keyboard input implementation
 *
 * Scans CIA1 keyboard matrix for navigation keys with:
 * - 2-sample debounce (key must be pressed in 2 consecutive frames)
 * - Edge detection (press events vs held state)
 * - Startup blocking (~3 seconds to prevent accidental triggers during load)
 *
 * Key mapping (verified on real C64U hardware):
 *   CRSR UP/DN (Row 0, Col 7) + Shift -> INPUT_UP / INPUT_DOWN
 *   CRSR LT/RT (Row 0, Col 2) + Shift -> INPUT_LEFT / INPUT_RIGHT
 *   RETURN     (Row 0, Col 1)         -> INPUT_FIRE
 *   SPACE      (Row 7, Col 4)         -> INPUT_FIRE
 *   RUN/STOP   (Row 7, Col 7)         -> INPUT_BACK
 */

/*
 * Oscar64 memory pragma - ensures variables are placed in main program
 * memory region. Required for correct behavior when module is compiled
 * separately from main application.
 */
#pragma region( main, 0x0a00, 0xd000, , , {code, data, bss, heap, stack} )

#include "input_kit.h"
#include "input_kit_hardware.h"

/*============================================================================
 * INTERNAL CONSTANTS
 * Physical button masks from raw keyboard scan.
 *============================================================================*/

#define RAW_CRSR_V   0x01  /* CRSR UP/DN key */
#define RAW_CRSR_H   0x02  /* CRSR LT/RT key */
#define RAW_RETURN   0x04  /* RETURN key */
#define RAW_SPACE    0x08  /* SPACE key */
#define RAW_STOP     0x10  /* RUN/STOP key */
#define RAW_LSHIFT   0x20  /* Left SHIFT */
#define RAW_RSHIFT   0x40  /* Right SHIFT */

/*============================================================================
 * STATE VARIABLES
 * Marked volatile to prevent optimization issues and ensure consistent
 * memory access across compilation units.
 *============================================================================*/

static volatile input_u8 blocking_frames;
static volatile input_u8 raw_sample[2];
static volatile input_u8 debounced;
static volatile input_u8 prev_state;
static volatile input_u8 curr_state;

/*============================================================================
 * INTERNAL FUNCTIONS
 *============================================================================*/

/*
 * Scan a single row of the keyboard matrix.
 * Returns: column bits (1 = pressed, inverted from hardware active-low)
 */
static input_u8 scan_row(input_u8 row) {
    input_u8 row_select;
    input_u8 cols;

    /* Set port A as output (row select), port B as input (column read) */
    CIA1_DDRA = 0xFF;
    CIA1_DDRB = 0x00;

    /* Select row (active low: set bit to 0 to select) */
    row_select = (input_u8)~(1u << row);
    CIA1_PRA = row_select;

    /* Read columns and invert (hardware is active-low) */
    cols = (input_u8)~CIA1_PRB;

    return cols;
}

/*
 * Scan all relevant keys and pack into raw bitmask.
 * Only scans rows 0, 1, 6, 7 (navigation keys + shift modifiers).
 */
static input_u8 scan_all_keys(void) {
    input_u8 row0 = scan_row(0);
    input_u8 row1 = scan_row(1);
    input_u8 row6 = scan_row(6);
    input_u8 row7 = scan_row(7);
    input_u8 result = 0;

    /* CRSR DN/UP: Row 0, Col 7 */
    if (row0 & 0x80) result |= RAW_CRSR_V;

    /* CRSR RT/LT: Row 0, Col 2 */
    if (row0 & 0x04) result |= RAW_CRSR_H;

    /* RETURN: Row 0, Col 1 */
    if (row0 & 0x02) result |= RAW_RETURN;

    /* SPACE: Row 7, Col 4 */
    if (row7 & 0x10) result |= RAW_SPACE;

    /* RUN/STOP: Row 7, Col 7 */
    if (row7 & 0x80) result |= RAW_STOP;

    /* LSHIFT: Row 1, Col 7 */
    if (row1 & 0x80) result |= RAW_LSHIFT;

    /* RSHIFT: Row 6, Col 4 */
    if (row6 & 0x10) result |= RAW_RSHIFT;

    return result;
}

/*
 * Map raw physical buttons to navigation button mask.
 * Handles shift modifier for cursor keys.
 */
static input_u8 map_to_buttons(input_u8 raw) {
    input_u8 result = 0;
    input_u8 shift_held = raw & (RAW_LSHIFT | RAW_RSHIFT);

    /* Cursor vertical: UP with shift, DOWN without */
    if (raw & RAW_CRSR_V) {
        result |= shift_held ? INPUT_UP : INPUT_DOWN;
    }

    /* Cursor horizontal: LEFT with shift, RIGHT without */
    if (raw & RAW_CRSR_H) {
        result |= shift_held ? INPUT_LEFT : INPUT_RIGHT;
    }

    /* RETURN or SPACE -> FIRE */
    if (raw & (RAW_RETURN | RAW_SPACE)) {
        result |= INPUT_FIRE;
    }

    /* RUN/STOP -> BACK */
    if (raw & RAW_STOP) {
        result |= INPUT_BACK;
    }

    return result;
}

/*============================================================================
 * PUBLIC API
 *============================================================================*/

void input_init(void) {
    /* Start blocking period (~3 seconds at 60fps) */
    blocking_frames = 180;

    /* Clear all state */
    raw_sample[0] = 0;
    raw_sample[1] = 0;
    debounced = 0;
    prev_state = 0;
    curr_state = 0;
}

void input_update(void) {
    input_u8 raw;

    /* Check if still in blocking period */
    if (blocking_frames > 0) {
        blocking_frames--;
        /* Suppress all input during blocking */
        raw_sample[0] = 0;
        raw_sample[1] = 0;
        debounced = 0;
        prev_state = 0;
        curr_state = 0;
        return;
    }

    /* Normal operation: shift raw samples */
    raw_sample[1] = raw_sample[0];
    raw_sample[0] = scan_all_keys();

    /* Debounce: key must be pressed in BOTH samples */
    debounced = raw_sample[0] & raw_sample[1];

    /* Map to navigation buttons and update edge detection state */
    prev_state = curr_state;
    curr_state = map_to_buttons(debounced);
}

input_u8 input_pressed(input_u8 mask) {
    /* Edge detection: buttons that are now pressed but weren't before */
    return (curr_state & ~prev_state) & mask;
}

input_u8 input_held(input_u8 mask) {
    /* Level detection: buttons currently held */
    return curr_state & mask;
}
