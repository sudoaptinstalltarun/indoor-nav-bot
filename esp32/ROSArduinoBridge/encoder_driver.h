/***************************************************************
   Encoder definitions - quadrature encoders on ESP32
   Rhino GB37 encoder: 11 PPR x 4 edges x ~35.4 gear = ~1556 counts/wheel rev
 ***************************************************************/

#ifndef ENCODER_DRIVER_H
#define ENCODER_DRIVER_H

/* Pins (any ESP32 GPIO can take an interrupt). Signals must be 3.3 V. */
#define LEFT_ENC_PIN_A   18   // left motor  A
#define LEFT_ENC_PIN_B   19   // left motor  B
#define RIGHT_ENC_PIN_A  21   // right motor A
#define RIGHT_ENC_PIN_B  22   // right motor B

/* Set to true if a count goes DOWN while its wheel moves forward */
#define LEFT_ENC_INVERT   false
#define RIGHT_ENC_INVERT  true

void initEncoders();
long readEncoder(int i);
void resetEncoder(int i);
void resetEncoders();

#endif
