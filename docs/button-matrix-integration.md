# Direct button GPIO wiring

The physical controller uses 18 individual active-low digital inputs:
UP, DOWN, LEFT, RIGHT, A, B, X, Y, L1, L2, R1, R2, L3 (left-stick click), R3 (right-stick click), START, SELECT, VOLUME_DOWN and VOLUME_UP.

Connect one terminal of every switch to a common GND rail, then connect that rail to ESP32-S3 GND. Connect the other terminal of each switch to its own GPIO. Firmware enables internal pull-ups: released=HIGH, pressed=LOW. Use 3.3V-safe GPIOs only; never put 5V on an ESP32 GPIO.

The adapter order is exactly the list above. The joystick X/Y potentiometer outputs remain four ADC inputs; only joystick click switches are digital inputs. The two volume switches are dedicated controls and do not consume L1/L2/R1/R2 or action buttons.

Volume GPIOs are reserved as RG_GPIO_BTN_VOLUME_DOWN and RG_GPIO_BTN_VOLUME_UP. Their actual GPIO numbers remain -1 until the complete board pinout is verified. The direct-input layer reports the two logical volume events; the MAX98357A audio playback path still needs its final mixer/software-gain integration before pressing them changes audible volume.

All GPIO macros remain -1 and RH_HARDWARE_WIRING_CONFIRMED remains 0 until the exact ESP32-S3 board revision and complete TFT, SD, touch, joystick and audio pin map have been checked. Do not flash with guessed pin assignments. The legacy matrix source remains in the repository for tests/compatibility but is no longer called by the physical input adapter.
