/*
 * input_kit_hardware.h - CIA1 keyboard register definitions
 *
 * Internal header for input_kit. Contains only the registers needed
 * for keyboard matrix scanning.
 *
 * Reference: "Mapping the C64" - CIA1 chapter
 */

#ifndef INPUT_KIT_HARDWARE_H
#define INPUT_KIT_HARDWARE_H

/*============================================================================
 * CIA1 KEYBOARD MATRIX REGISTERS
 *
 * The C64 keyboard is an 8x8 matrix scanned via CIA1.
 * Port A selects the row (active low), Port B reads columns (active low).
 *============================================================================*/

#define CIA1_PRA   (*(volatile unsigned char*)0xDC00)  /* Port A - Row select */
#define CIA1_PRB   (*(volatile unsigned char*)0xDC01)  /* Port B - Column read */
#define CIA1_DDRA  (*(volatile unsigned char*)0xDC02)  /* Data Direction A */
#define CIA1_DDRB  (*(volatile unsigned char*)0xDC03)  /* Data Direction B */

/*
 * Scanning procedure:
 * 1. Set CIA1_DDRA = 0xFF (all outputs)
 * 2. Set CIA1_DDRB = 0x00 (all inputs)
 * 3. Write row select to CIA1_PRA (active low: set bit to 0 to select row)
 * 4. Read CIA1_PRB (active low: bit = 0 means key pressed)
 *
 * Row select values:
 *   Row 0: 0xFE (1111 1110)
 *   Row 1: 0xFD (1111 1101)
 *   Row 2: 0xFB (1111 1011)
 *   Row 3: 0xF7 (1111 0111)
 *   Row 4: 0xEF (1110 1111)
 *   Row 5: 0xDF (1101 1111)
 *   Row 6: 0xBF (1011 1111)
 *   Row 7: 0x7F (0111 1111)
 */

#endif /* INPUT_KIT_HARDWARE_H */
