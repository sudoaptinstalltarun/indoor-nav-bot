/***************************************************************
   PID speed control for each wheel (from ROSArduinoBridge,
   originally Mike Ferguson's ArbotiX code).

   Every PID frame (30 Hz):
     input   = encoder ticks counted this frame   (measured speed)
     error   = target ticks - input
     output += (Kp*error - Kd*(input - prevInput) + ITerm) / Ko
     output is clamped to +-MAX_PWM and sent to the motor
     ITerm  += Ki*error  (only while not clamped = anti-windup)

   Gains are scaled x8 from the original 8-bit values
   (Kp 20 -> 160, Kd 12 -> 96) because MAX_PWM is now 2047, not 255.
 ***************************************************************/

#ifndef DIFF_CONTROLLER_H
#define DIFF_CONTROLLER_H

/* PID state for one motor */
typedef struct {
  double TargetTicksPerFrame;  // wanted speed, ticks per PID frame
  long   Encoder;              // encoder count now
  long   PrevEnc;              // encoder count at the last frame
  int    PrevInput;            // last frame's measured speed (for D term)
  long   ITerm;                // accumulated integral term
  long   output;               // current motor command (PWM)
} SetPointInfo;

SetPointInfo leftPID, rightPID;

/* PID gains (integers; Ko divides, so Kp/Ko = effective gain) */
int Kp = 160;
int Kd = 96;
int Ki = 0;
int Ko = 50;

unsigned char moving = 0;   // 1 while an "m" command is active

/* Start both PIDs cleanly from the current encoder counts */
void resetPID() {
  leftPID.TargetTicksPerFrame = 0.0;
  leftPID.Encoder   = readEncoder(LEFT);
  leftPID.PrevEnc   = leftPID.Encoder;
  leftPID.output    = 0;
  leftPID.PrevInput = 0;
  leftPID.ITerm     = 0;

  rightPID.TargetTicksPerFrame = 0.0;
  rightPID.Encoder   = readEncoder(RIGHT);
  rightPID.PrevEnc   = rightPID.Encoder;
  rightPID.output    = 0;
  rightPID.PrevInput = 0;
  rightPID.ITerm     = 0;
}

/* One PID step for one motor */
void doPID(SetPointInfo *p) {
  int  input  = p->Encoder - p->PrevEnc;            // ticks this frame
  long Perror = p->TargetTicksPerFrame - input;

  /* D acts on the measured speed, not the error (no "derivative kick") */
  long output = (Kp * Perror - Kd * (input - p->PrevInput) + p->ITerm) / Ko;
  p->PrevEnc = p->Encoder;

  output += p->output;                              // incremental: adjust last command

  if (output >= MAX_PWM)       output = MAX_PWM;
  else if (output <= -MAX_PWM) output = -MAX_PWM;
  else                         p->ITerm += Ki * Perror;   // integrate only when not clamped

  p->output    = output;
  p->PrevInput = input;
}

/* Called every PID frame from loop() */
void updatePID() {
  leftPID.Encoder  = readEncoder(LEFT);
  rightPID.Encoder = readEncoder(RIGHT);

  if (!moving) {
    /* reset once after stopping, so the next start has no leftover state */
    if (leftPID.PrevInput != 0 || rightPID.PrevInput != 0) resetPID();
    return;
  }

  doPID(&rightPID);
  doPID(&leftPID);
  setMotorSpeeds(leftPID.output, rightPID.output);
}

#endif
