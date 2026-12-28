/* Single-letter serial commands (same letters as the original ROSArduinoBridge) */

#ifndef COMMANDS_H
#define COMMANDS_H

#define GET_BAUDRATE   'b'   // b            -> prints the baud rate
#define READ_ENCODERS  'e'   // e            -> "<left> <right>" encoder counts
#define MOTOR_SPEEDS   'm'   // m <l> <r>    -> PID speed, ticks per frame
#define MOTOR_RAW_PWM  'o'   // o <l> <r>    -> raw PWM, -2047..2047
#define RESET_ENCODERS 'r'   // r            -> zero the encoders
#define UPDATE_PID     'u'   // u Kp:Kd:Ki:Ko -> set PID gains

#define LEFT            0
#define RIGHT           1

#endif
