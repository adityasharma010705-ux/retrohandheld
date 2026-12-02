# Direct button GPIO wiring
The physical controller uses 16 individual digital inputs, not a scanned 4x4 matrix:
UP, DOWN, LEFT, RIGHT, A, B, X, Y, L1, L2, R1, R2, L3 (left-stick click), R3 (right-stick click), START, SELECT.

Connect one terminal of every switch to a common GND rail, then connect that rail to ESP32-S3 GND. Connect the other terminal of each switch to its own GPIO. Firmware enables internal pull-ups: released=HIGH, pressed=LOW. Use 3.3V-safe GPIOs only; never put 5V on an ESP32 GPIO.

The adapter order is exactly the list above. The joystick X/Y potentiometer outputs remain four ADC inputs; only the joystick click switches are digital inputs.

All GPIO macros remain -1 and RH_HARDWARE_WIRING_CONFIRMED remains 0 until the exact ESP32-S3 board revision and the complete TFT, SD, touch, joystick and audio pin map have been checked. Do not flash with guessed pin assignments. The legacy matrix source remains in the repository for tests/compatibility but is no longer called by the physical input adapter.
