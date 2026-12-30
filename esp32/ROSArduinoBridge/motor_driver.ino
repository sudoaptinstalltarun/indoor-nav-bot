/***************************************************************
   Motor driver - Cytron MDD10A Rev2.0 on ESP32

   MDD10A sign-magnitude control:
     DIR = LOW  -> forward,  DIR = HIGH -> reverse
     PWM duty   -> speed (0 = stop, 2047 = full)
 ***************************************************************/

/* ESP32 PWM (LEDC): core 3.x attaches by pin, core 2.x needs a channel */
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  static void pwmInit(int pin, int ch)            { (void)ch;  ledcAttach(pin, MOTOR_PWM_FREQ, MOTOR_PWM_RES_BITS); }
  static void pwmWrite(int pin, int ch, int duty) { (void)ch;  ledcWrite(pin, duty); }
#else
  static void pwmInit(int pin, int ch)            { ledcSetup(ch, MOTOR_PWM_FREQ, MOTOR_PWM_RES_BITS); ledcAttachPin(pin, ch); }
  static void pwmWrite(int pin, int ch, int duty) { (void)pin; ledcWrite(ch, duty); }
#endif

/* Set up the pins and start with both motors stopped */
void initMotorController() {
  pinMode(LEFT_MOTOR_DIR, OUTPUT);
  pinMode(RIGHT_MOTOR_DIR, OUTPUT);
  digitalWrite(LEFT_MOTOR_DIR, LOW);
  digitalWrite(RIGHT_MOTOR_DIR, LOW);

  pwmInit(LEFT_MOTOR_PWM, LEFT_PWM_CHANNEL);
  pwmInit(RIGHT_MOTOR_PWM, RIGHT_PWM_CHANNEL);
  pwmWrite(LEFT_MOTOR_PWM, LEFT_PWM_CHANNEL, 0);
  pwmWrite(RIGHT_MOTOR_PWM, RIGHT_PWM_CHANNEL, 0);
}

/* Set one motor: spd = -MAX_PWM..MAX_PWM, negative = reverse */
void setMotorSpeed(int i, int spd) {
  if ((i == LEFT && LEFT_MOTOR_INVERT) || (i == RIGHT && RIGHT_MOTOR_INVERT)) spd = -spd;

  bool reverse = false;
  if (spd < 0) {
    spd = -spd;
    reverse = true;
  }
  if (spd > MAX_PWM)
    spd = MAX_PWM;

  if (i == LEFT) {
    digitalWrite(LEFT_MOTOR_DIR, reverse ? HIGH : LOW);
    pwmWrite(LEFT_MOTOR_PWM, LEFT_PWM_CHANNEL, spd);
  }
  else {
    digitalWrite(RIGHT_MOTOR_DIR, reverse ? HIGH : LOW);
    pwmWrite(RIGHT_MOTOR_PWM, RIGHT_PWM_CHANNEL, spd);
  }
}

/* Set both motors at once */
void setMotorSpeeds(int leftSpeed, int rightSpeed) {
  setMotorSpeed(LEFT, leftSpeed);
  setMotorSpeed(RIGHT, rightSpeed);
}
