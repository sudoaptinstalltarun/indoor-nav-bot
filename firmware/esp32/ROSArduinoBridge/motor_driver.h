/***************************************************************
   Motor driver definitions - Cytron MDD10A Rev2.0 on ESP32
   One PWM pin (speed) + one DIR pin (direction) per motor.
 ***************************************************************/

#ifndef MOTOR_DRIVER_H
#define MOTOR_DRIVER_H

/* Pins (ESP32 DevKit V1) */
#define LEFT_MOTOR_PWM   25   // MDD10A PWM1
#define LEFT_MOTOR_DIR   26   // MDD10A DIR1
#define RIGHT_MOTOR_PWM  32   // MDD10A PWM2
#define RIGHT_MOTOR_DIR  33   // MDD10A DIR2

/* Set to true instead of rewiring if a wheel spins the wrong way */
#define LEFT_MOTOR_INVERT   true
#define RIGHT_MOTOR_INVERT  true

/* PWM settings
   20 kHz  = MDD10A maximum, silent, smooth motor current
   11 bits = duty 0..2047 (matches MAX_PWM), finest allowed at 20 kHz
   Limit: frequency x 2^bits <= 80 MHz  ->  20 kHz x 2048 = 40.96 MHz OK
                                            (12 bits = 81.9 MHz, too much)
   Duty % = value / 2048 x 100 */
#define MOTOR_PWM_FREQ      20000
#define MOTOR_PWM_RES_BITS  11
#define LEFT_PWM_CHANNEL    0     // only used by ESP32 core 2.x
#define RIGHT_PWM_CHANNEL   1

void initMotorController();
void setMotorSpeed(int i, int spd);
void setMotorSpeeds(int leftSpeed, int rightSpeed);

#endif
