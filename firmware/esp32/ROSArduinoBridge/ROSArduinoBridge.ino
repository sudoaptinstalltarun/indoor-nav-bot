/*********************************************************************
 *  ROSArduinoBridge - ESP32 + Cytron MDD10A, STAGE 3: motors + encoders + PID
 *
 *  Based on ROSArduinoBridge by Patrick Goebel and James Nugen (BSD).
 *
 *  Files:
 *    ROSArduinoBridge.ino  - serial command parser (this file)
 *    commands.h            - command letters
 *    motor_driver.h / .ino - MDD10A motor control
 *    encoder_driver.h/.ino - quadrature encoders
 *    diff_controller.h     - PID speed control
 *
 *  Serial: 57600 baud, each command ends with a Carriage Return.
 *    o <left> <right>  raw PWM -2047..2047    -> works
 *    b                 baud rate              -> works
 *    e                 encoder counts         -> works
 *    r                 reset encoders         -> works
 *    m <left> <right>  speed, ticks per frame -> PID (used by ROS)
 *    u Kp:Kd:Ki:Ko     set PID gains          -> works
 *********************************************************************/

#include "Arduino.h"

#define BAUDRATE            57600   // serial speed, must match ros2_control.xacro
#define MAX_PWM             2047    // = 2^MOTOR_PWM_RES_BITS - 1 (11-bit PWM)
#define AUTO_STOP_INTERVAL  2000    // ms without a motor command -> stop
#define PID_RATE            30      // Hz, must equal loop_rate in ros2_control.xacro
#define PID_INTERVAL        (1000 / PID_RATE)

#include "commands.h"
#include "motor_driver.h"
#include "encoder_driver.h"
#include "diff_controller.h"

/* Serial command parser state */
int  arg = 0;          // which part we are reading: 0 = command, 1 = arg1, 2 = arg2
int  arg_index = 0;    // position inside the current argument
char chr;              // last character received
char cmd;              // single-letter command
char argv1[16];        // first argument as text
char argv2[16];        // second argument as text
long arg1;             // first argument as a number
long arg2;             // second argument as a number

unsigned long lastMotorCommand = 0;
unsigned long nextPID = 0;

/* Clear the current command */
void resetCommand() {
  cmd = 0;
  memset(argv1, 0, sizeof(argv1));
  memset(argv2, 0, sizeof(argv2));
  arg1 = 0;
  arg2 = 0;
  arg = 0;
  arg_index = 0;
}

/* Run a complete command */
void runCommand() {
  arg1 = atoi(argv1);
  arg2 = atoi(argv2);

  switch (cmd) {
    case GET_BAUDRATE:
      Serial.println(BAUDRATE);
      break;

    case MOTOR_RAW_PWM:
      lastMotorCommand = millis();     // reset the auto-stop timer
      resetPID();
      moving = 0;                      // raw PWM: PID off
      setMotorSpeeds(arg1, arg2);
      Serial.println("OK");
      break;

    case READ_ENCODERS:
      Serial.print(readEncoder(LEFT));
      Serial.print(" ");
      Serial.println(readEncoder(RIGHT));
      break;

    case RESET_ENCODERS:
      resetEncoders();
      resetPID();
      Serial.println("OK");
      break;

    case MOTOR_SPEEDS:                 // target speed in ticks per PID frame
      lastMotorCommand = millis();
      if (arg1 == 0 && arg2 == 0) {
        setMotorSpeeds(0, 0);
        resetPID();
        moving = 0;
      }
      else moving = 1;
      leftPID.TargetTicksPerFrame  = arg1;
      rightPID.TargetTicksPerFrame = arg2;
      Serial.println("OK");
      break;

    case UPDATE_PID: {                 // u Kp:Kd:Ki:Ko
      int pid_args[4] = {Kp, Kd, Ki, Ko};
      int i = 0;
      char *p = argv1;
      char *str;
      while (i < 4 && (str = strtok_r(p, ":", &p)) != NULL) pid_args[i++] = atoi(str);
      Kp = pid_args[0];
      Kd = pid_args[1];
      Ki = pid_args[2];
      Ko = pid_args[3] > 0 ? pid_args[3] : 1;   // never divide by 0
      Serial.println("OK");
      break;
    }

    default:
      Serial.println("Invalid Command");
      break;
  }
}

void setup() {
  initMotorController();               // motors off first, before anything else
  Serial.begin(BAUDRATE);
  initEncoders();
  resetPID();
  lastMotorCommand = millis();
  nextPID = millis() + PID_INTERVAL;
}

void loop() {
  /* Read characters and build up a command such as "o 100 -50\r" */
  while (Serial.available() > 0) {
    chr = Serial.read();

    if (chr == '\r') {                 // Carriage Return ends the command
      runCommand();
      resetCommand();
    }
    else if (chr == '\n') {            // ignore Line Feed (for "Both NL & CR")
      continue;
    }
    else if (chr == ' ') {             // space moves to the next argument
      if (arg == 0) arg = 1;
      else if (arg == 1) {
        argv1[arg_index] = 0;
        arg = 2;
        arg_index = 0;
      }
    }
    else {
      if (arg == 0) cmd = chr;                                   // command letter
      else if (arg == 1 && arg_index < 15) argv1[arg_index++] = chr;
      else if (arg == 2 && arg_index < 15) argv2[arg_index++] = chr;
    }
  }

  /* PID at a fixed 30 Hz */
  if ((long)(millis() - nextPID) >= 0) {
    updatePID();
    nextPID += PID_INTERVAL;
  }

  /* Safety: stop if no motor command for AUTO_STOP_INTERVAL ms */
  if (millis() - lastMotorCommand > AUTO_STOP_INTERVAL) {
    setMotorSpeeds(0, 0);
    moving = 0;
  }
}
