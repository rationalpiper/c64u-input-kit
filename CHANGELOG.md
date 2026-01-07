# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [1.0.0] - 2026-01-07

### Added

- Initial release of c64u-input-kit
- CIA1 keyboard matrix scanning (direct hardware access, no KERNAL)
- 7 physical keys mapped to 6 navigation buttons:
  - CRSR UP/DOWN -> INPUT_UP / INPUT_DOWN
  - CRSR LEFT/RIGHT -> INPUT_LEFT / INPUT_RIGHT
  - RETURN, SPACE -> INPUT_FIRE
  - RUN/STOP -> INPUT_BACK
- 2-sample debounce filtering
- Edge detection (`input_pressed`) for one-shot button events
- Level detection (`input_held`) for held button state
- ~3 second startup blocking to prevent accidental input during load
- Shift key handling for cursor direction
- Oscar64 compiler support with documented workarounds
- Comprehensive documentation:
  - README.md - Quick start guide
  - INTEGRATION_GUIDE.md - Step-by-step setup
  - API_REFERENCE.md - Complete API docs
  - HARDWARE_REFERENCE.md - CIA1 matrix details
  - OSCAR64_NOTES.md - Compiler-specific notes
- Basic navigation example demo

### Known Limitations

- Navigation keys only (A-Z, 0-9 not supported in v1.0)
- No joystick support
- Oscar64 function pointer issue requires direct function calls

## [Unreleased]

### Planned for v2.0

- Full keyboard support (A-Z, 0-9, symbols)
- `input_get_key()` - returns key code for pressed key
- `input_get_char()` - returns PETSCII character with shift handling
- Joystick port 2 support
