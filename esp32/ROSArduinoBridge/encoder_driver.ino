/***************************************************************
   Encoder driver - 4x quadrature counting with interrupts (ESP32)

   Every change on A or B runs the interrupt. It combines the
   previous and current A/B states into a 4-bit index:
       index = (previous AB << 2) | current AB
   and looks up the step: +1 forward, -1 backward, 0 = no move
   or an impossible jump (noise), which is ignored.
 ***************************************************************/

volatile long left_enc_pos  = 0L;
volatile long right_enc_pos = 0L;
volatile uint8_t left_enc_last  = 0;
volatile uint8_t right_enc_last = 0;

/* Same table as the original ROSArduinoBridge.
   DRAM_ATTR keeps it in RAM so the interrupt can always read it. */
static const DRAM_ATTR int8_t ENC_STATES[16] = {0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};

/* The ESP32 has two cores: lock so a count is never read half-updated */
portMUX_TYPE encMux = portMUX_INITIALIZER_UNLOCKED;

/* IRAM_ATTR: interrupt code must run from RAM, not flash */
void IRAM_ATTR leftEncISR() {
  uint8_t state = (digitalRead(LEFT_ENC_PIN_A) << 1) | digitalRead(LEFT_ENC_PIN_B);
  portENTER_CRITICAL_ISR(&encMux);
  left_enc_last = ((left_enc_last << 2) | state) & 0x0f;
  left_enc_pos += ENC_STATES[left_enc_last];
  portEXIT_CRITICAL_ISR(&encMux);
}

void IRAM_ATTR rightEncISR() {
  uint8_t state = (digitalRead(RIGHT_ENC_PIN_A) << 1) | digitalRead(RIGHT_ENC_PIN_B);
  portENTER_CRITICAL_ISR(&encMux);
  right_enc_last = ((right_enc_last << 2) | state) & 0x0f;
  right_enc_pos += ENC_STATES[right_enc_last];
  portEXIT_CRITICAL_ISR(&encMux);
}

/* Pull-ups on, remember the starting state, attach an interrupt to all 4 pins */
void initEncoders() {
  pinMode(LEFT_ENC_PIN_A,  INPUT_PULLUP);
  pinMode(LEFT_ENC_PIN_B,  INPUT_PULLUP);
  pinMode(RIGHT_ENC_PIN_A, INPUT_PULLUP);
  pinMode(RIGHT_ENC_PIN_B, INPUT_PULLUP);

  left_enc_last  = (digitalRead(LEFT_ENC_PIN_A)  << 1) | digitalRead(LEFT_ENC_PIN_B);
  right_enc_last = (digitalRead(RIGHT_ENC_PIN_A) << 1) | digitalRead(RIGHT_ENC_PIN_B);

  attachInterrupt(digitalPinToInterrupt(LEFT_ENC_PIN_A),  leftEncISR,  CHANGE);
  attachInterrupt(digitalPinToInterrupt(LEFT_ENC_PIN_B),  leftEncISR,  CHANGE);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENC_PIN_A), rightEncISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENC_PIN_B), rightEncISR, CHANGE);
}

/* Total count of one wheel since the last reset */
long readEncoder(int i) {
  long v;
  portENTER_CRITICAL(&encMux);
  v = (i == LEFT) ? left_enc_pos : right_enc_pos;
  portEXIT_CRITICAL(&encMux);
  if (i == LEFT  && LEFT_ENC_INVERT)  v = -v;
  if (i == RIGHT && RIGHT_ENC_INVERT) v = -v;
  return v;
}

void resetEncoder(int i) {
  portENTER_CRITICAL(&encMux);
  if (i == LEFT) left_enc_pos = 0L;
  else           right_enc_pos = 0L;
  portEXIT_CRITICAL(&encMux);
}

void resetEncoders() {
  resetEncoder(LEFT);
  resetEncoder(RIGHT);
}
