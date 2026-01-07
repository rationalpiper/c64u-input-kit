# Hardware Reference

Technical reference for C64 keyboard hardware. Verified against "Mapping the C64".

---

## CIA1 Registers

| Register | Address | Description |
|----------|---------|-------------|
| CIA1_PRA | $DC00 | Port A - Row select (active low) |
| CIA1_PRB | $DC01 | Port B - Column read (active low) |
| CIA1_DDRA | $DC02 | Data Direction Register A |
| CIA1_DDRB | $DC03 | Data Direction Register B |

---

## CIA1 Keyboard Matrix

The C64 keyboard is an 8x8 matrix. Source: "Mapping the C64"

```
        Col 7   Col 6   Col 5   Col 4   Col 3   Col 2   Col 1   Col 0
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 7  | STOP  | Q     | C=    | SPACE | 2     | CTRL  | <-    | 1     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 6  | /     | ^     | =     | RSHIFT| HOME  | ;     | *     | GBP   |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 5  | ,     | @     | :     | .     | -     | L     | P     | +     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 4  | N     | O     | K     | M     | 0     | J     | I     | 9     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 3  | V     | U     | H     | B     | 8     | G     | Y     | 7     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 2  | X     | T     | F     | C     | 6     | D     | R     | 5     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 1  | LSHIFT| E     | S     | Z     | 4     | A     | W     | 3     |
       +-------+-------+-------+-------+-------+-------+-------+-------+
Row 0  | DN/UP | F5    | F3    | F1    | F7    | RT/LT | RETURN| DEL   |
       +-------+-------+-------+-------+-------+-------+-------+-------+
```

---

## Scanning Procedure

1. Set CIA1_DDRA = $FF (all outputs)
2. Set CIA1_DDRB = $00 (all inputs)
3. Write row select to CIA1_PRA (active low: 0 = selected)
4. Read CIA1_PRB (active low: 0 = key pressed)

### Row Select Values

| Row | CIA1_PRA Value | Binary |
|-----|----------------|--------|
| 0 | $FE | 1111 1110 |
| 1 | $FD | 1111 1101 |
| 2 | $FB | 1111 1011 |
| 3 | $F7 | 1111 0111 |
| 4 | $EF | 1110 1111 |
| 5 | $DF | 1101 1111 |
| 6 | $BF | 1011 1111 |
| 7 | $7F | 0111 1111 |

### Column Bit Masks

| Col | Bit Mask | Binary |
|-----|----------|--------|
| 0 | $01 | 0000 0001 |
| 1 | $02 | 0000 0010 |
| 2 | $04 | 0000 0100 |
| 3 | $08 | 0000 1000 |
| 4 | $10 | 0001 0000 |
| 5 | $20 | 0010 0000 |
| 6 | $40 | 0100 0000 |
| 7 | $80 | 1000 0000 |

---

## Navigation Key Positions

Keys used by input-kit v1.0:

| Button | Physical Key | Row | Col | Row Select | Col Mask |
|--------|--------------|-----|-----|------------|----------|
| INPUT_UP | CRSR DN/UP + Shift | 0 | 7 | $FE | $80 |
| INPUT_DOWN | CRSR DN/UP | 0 | 7 | $FE | $80 |
| INPUT_LEFT | CRSR RT/LT + Shift | 0 | 2 | $FE | $04 |
| INPUT_RIGHT | CRSR RT/LT | 0 | 2 | $FE | $04 |
| INPUT_FIRE | RETURN | 0 | 1 | $FE | $02 |
| INPUT_FIRE | SPACE | 7 | 4 | $7F | $10 |
| INPUT_BACK | RUN/STOP | 7 | 7 | $7F | $80 |

### Modifier Keys

| Key | Row | Col | Row Select | Col Mask |
|-----|-----|-----|------------|----------|
| LSHIFT | 1 | 7 | $FD | $80 |
| RSHIFT | 6 | 4 | $BF | $10 |

---

## Cursor Key Behavior

The C64 has only 2 physical cursor keys:

- **CRSR DN/UP** (Row 0, Col 7): Down by default, Up when Shift held
- **CRSR RT/LT** (Row 0, Col 2): Right by default, Left when Shift held

### Direction Detection Logic

```c
input_u8 shift_held = (lshift_pressed || rshift_pressed);

if (crsr_vertical_pressed) {
    result |= shift_held ? INPUT_UP : INPUT_DOWN;
}

if (crsr_horizontal_pressed) {
    result |= shift_held ? INPUT_LEFT : INPUT_RIGHT;
}
```

---

## Code Examples

### Basic Key Scan Function

```c
/* Check if specific key is pressed */
input_u8 is_key_pressed(input_u8 row, input_u8 col) {
    input_u8 row_select = ~(1 << row);  /* Active low */
    input_u8 col_mask = (1 << col);

    CIA1_DDRA = 0xFF;           /* Port A = output */
    CIA1_DDRB = 0x00;           /* Port B = input */
    CIA1_PRA = row_select;       /* Select row */
    input_u8 cols = CIA1_PRB;    /* Read columns */

    return !(cols & col_mask);   /* Active low: 0 = pressed */
}
```

### Scan Single Row

```c
/* Scan one row, return pressed keys as bitmask (1 = pressed) */
input_u8 scan_row(input_u8 row) {
    input_u8 row_select = ~(1 << row);

    CIA1_DDRA = 0xFF;
    CIA1_DDRB = 0x00;
    CIA1_PRA = row_select;

    return ~CIA1_PRB;  /* Invert so 1 = pressed */
}
```

### Full Navigation Scan

```c
input_u8 scan_navigation(void) {
    input_u8 result = 0;

    /* Scan Row 0: cursor keys, RETURN */
    CIA1_PRA = 0xFE;
    input_u8 row0 = ~CIA1_PRB;

    /* Scan Row 1: LSHIFT */
    CIA1_PRA = 0xFD;
    input_u8 row1 = ~CIA1_PRB;

    /* Scan Row 6: RSHIFT */
    CIA1_PRA = 0xBF;
    input_u8 row6 = ~CIA1_PRB;

    /* Scan Row 7: SPACE, RUN/STOP */
    CIA1_PRA = 0x7F;
    input_u8 row7 = ~CIA1_PRB;

    /* Check shift state */
    input_u8 shift = (row1 & 0x80) || (row6 & 0x10);

    /* Map keys to buttons */
    if (row0 & 0x80) result |= shift ? INPUT_UP : INPUT_DOWN;
    if (row0 & 0x04) result |= shift ? INPUT_LEFT : INPUT_RIGHT;
    if (row0 & 0x02) result |= INPUT_FIRE;  /* RETURN */
    if (row7 & 0x10) result |= INPUT_FIRE;  /* SPACE */
    if (row7 & 0x80) result |= INPUT_BACK;  /* RUN/STOP */

    return result;
}
```

---

## Joystick Port 2 (Future Reference)

Joystick port 2 shares CIA1_PRA ($DC00):

| Direction | Bit | Mask | Active |
|-----------|-----|------|--------|
| Up | 0 | $01 | Low |
| Down | 1 | $02 | Low |
| Left | 2 | $04 | Low |
| Right | 3 | $08 | Low |
| Fire | 4 | $10 | Low |

**Note:** Joystick conflicts with keyboard row select. Read joystick with CIA1_PRA = $FF (no row selected).

---

## Full Keyboard Matrix Reference (v2.0 Planning)

For future full-keyboard support (A-Z, 0-9):

### Number Positions

| Key | Row | Col | Row Select | Col Mask |
|-----|-----|-----|------------|----------|
| 0 | 4 | 3 | $EF | $08 |
| 1 | 7 | 0 | $7F | $01 |
| 2 | 7 | 3 | $7F | $08 |
| 3 | 1 | 0 | $FD | $01 |
| 4 | 1 | 3 | $FD | $08 |
| 5 | 2 | 0 | $FB | $01 |
| 6 | 2 | 3 | $FB | $08 |
| 7 | 3 | 0 | $F7 | $01 |
| 8 | 3 | 3 | $F7 | $08 |
| 9 | 4 | 0 | $EF | $01 |

### Letter Positions

| Key | Row | Col | | Key | Row | Col |
|-----|-----|-----|-|-----|-----|-----|
| A | 1 | 2 | | N | 4 | 7 |
| B | 3 | 4 | | O | 4 | 6 |
| C | 2 | 4 | | P | 5 | 1 |
| D | 2 | 2 | | Q | 7 | 6 |
| E | 1 | 6 | | R | 2 | 1 |
| F | 2 | 5 | | S | 1 | 5 |
| G | 3 | 2 | | T | 2 | 6 |
| H | 3 | 5 | | U | 3 | 6 |
| I | 4 | 1 | | V | 3 | 7 |
| J | 4 | 2 | | W | 1 | 1 |
| K | 4 | 5 | | X | 2 | 7 |
| L | 5 | 2 | | Y | 3 | 1 |
| M | 4 | 4 | | Z | 1 | 4 |

---

## Revision History

| Date | Change |
|------|--------|
| 2026-01-07 | Initial version for c64u-input-kit v1.0 |
