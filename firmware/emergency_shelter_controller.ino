/*
 * Smart expandable emergency shelter controller prototype.
 *
 * The sketch models the actuator safety boundary. A real build still needs
 * an isolated motor driver, relay interlock, physical emergency circuit,
 * current sensing, and mechanical validation.
 */
#include <Arduino.h>

enum ShelterState {
  IDLE,
  DEPLOYING,
  DEPLOYED,
  RETRACTING,
  FAULT,
  EMERGENCY_STOP
};

const uint8_t MOTOR_EXTEND_PIN = 5;
const uint8_t MOTOR_RETRACT_PIN = 6;
const uint8_t EXTENDED_LIMIT_PIN = 7;
const uint8_t RETRACTED_LIMIT_PIN = 8;
const uint8_t LOCAL_DEPLOY_PIN = 9;
const uint8_t ESTOP_PIN = 10;
const uint8_t FIRE_SENSOR_PIN = 11;
const uint8_t QUAKE_SENSOR_PIN = 12;
const uint8_t BUZZER_PIN = 3;
const uint8_t STATUS_LED_PIN = 13;
const unsigned long MOTION_TIMEOUT_MS = 30000;

ShelterState state = IDLE;
unsigned long motionStartedAt = 0;
const char *faultReason = "NONE";

const char *stateName(ShelterState value) {
  switch (value) {
    case IDLE: return "IDLE";
    case DEPLOYING: return "DEPLOYING";
    case DEPLOYED: return "DEPLOYED";
    case RETRACTING: return "RETRACTING";
    case FAULT: return "FAULT";
    case EMERGENCY_STOP: return "EMERGENCY_STOP";
  }
  return "UNKNOWN";
}

void stopMotor() {
  digitalWrite(MOTOR_EXTEND_PIN, LOW);
  digitalWrite(MOTOR_RETRACT_PIN, LOW);
}

void reportStatus() {
  Serial.print("STATE ");
  Serial.print(stateName(state));
  Serial.print(" FAULT ");
  Serial.println(faultReason);
}

void enterFault(const char *reason) {
  stopMotor();
  faultReason = reason;
  state = FAULT;
  digitalWrite(BUZZER_PIN, HIGH);
  reportStatus();
}

void enterEmergencyStop() {
  stopMotor();
  faultReason = "ESTOP";
  state = EMERGENCY_STOP;
  digitalWrite(BUZZER_PIN, HIGH);
  reportStatus();
}

bool limitsConflict() {
  return digitalRead(EXTENDED_LIMIT_PIN) == LOW &&
         digitalRead(RETRACTED_LIMIT_PIN) == LOW;
}

void beginDeploy() {
  if (state != IDLE) {
    Serial.println("ERR DEPLOY_NOT_ALLOWED");
    return;
  }
  if (limitsConflict()) {
    enterFault("LIMIT_CONFLICT");
    return;
  }
  if (digitalRead(EXTENDED_LIMIT_PIN) == LOW) {
    state = DEPLOYED;
    reportStatus();
    return;
  }
  digitalWrite(MOTOR_RETRACT_PIN, LOW);
  digitalWrite(MOTOR_EXTEND_PIN, HIGH);
  motionStartedAt = millis();
  state = DEPLOYING;
  Serial.println("OK DEPLOYING");
}

void beginRetract() {
  if (state != DEPLOYED) {
    Serial.println("ERR RETRACT_NOT_ALLOWED");
    return;
  }
  if (limitsConflict()) {
    enterFault("LIMIT_CONFLICT");
    return;
  }
  digitalWrite(MOTOR_EXTEND_PIN, LOW);
  digitalWrite(MOTOR_RETRACT_PIN, HIGH);
  motionStartedAt = millis();
  state = RETRACTING;
  Serial.println("OK RETRACTING");
}

void resetController() {
  stopMotor();
  digitalWrite(BUZZER_PIN, LOW);
  if (limitsConflict()) {
    enterFault("LIMIT_CONFLICT");
    return;
  }
  faultReason = "NONE";
  state = digitalRead(RETRACTED_LIMIT_PIN) == LOW ? IDLE : DEPLOYED;
  Serial.println("OK RESET");
  reportStatus();
}

void processCommand(String command) {
  command.trim();
  command.toUpperCase();
  if (command == "PING") {
    Serial.println("PONG");
  } else if (command == "STATUS") {
    reportStatus();
  } else if (command == "DEPLOY") {
    beginDeploy();
  } else if (command == "RETRACT") {
    beginRetract();
  } else if (command == "STOP") {
    enterEmergencyStop();
  } else if (command == "RESET") {
    resetController();
  } else if (command.length() > 0) {
    Serial.println("ERR UNKNOWN_COMMAND");
  }
}

void readSerialCommands() {
  if (Serial.available() > 0) {
    processCommand(Serial.readStringUntil('\n'));
  }
}

void updateSensors() {
  if (digitalRead(ESTOP_PIN) == LOW && state != EMERGENCY_STOP) {
    enterEmergencyStop();
    return;
  }
  if (limitsConflict()) {
    enterFault("LIMIT_CONFLICT");
    return;
  }
  if ((digitalRead(FIRE_SENSOR_PIN) == LOW ||
       digitalRead(QUAKE_SENSOR_PIN) == HIGH) &&
      state == IDLE) {
    beginDeploy();
    return;
  }
  if (digitalRead(LOCAL_DEPLOY_PIN) == LOW && state == IDLE) {
    beginDeploy();
    return;
  }
  if (state == DEPLOYING && digitalRead(EXTENDED_LIMIT_PIN) == LOW) {
    stopMotor();
    state = DEPLOYED;
    reportStatus();
  } else if (state == RETRACTING && digitalRead(RETRACTED_LIMIT_PIN) == LOW) {
    stopMotor();
    state = IDLE;
    reportStatus();
  } else if ((state == DEPLOYING || state == RETRACTING) &&
             millis() - motionStartedAt > MOTION_TIMEOUT_MS) {
    enterFault("MOTION_TIMEOUT");
  }
}

void setup() {
  pinMode(MOTOR_EXTEND_PIN, OUTPUT);
  pinMode(MOTOR_RETRACT_PIN, OUTPUT);
  pinMode(EXTENDED_LIMIT_PIN, INPUT_PULLUP);
  pinMode(RETRACTED_LIMIT_PIN, INPUT_PULLUP);
  pinMode(LOCAL_DEPLOY_PIN, INPUT_PULLUP);
  pinMode(ESTOP_PIN, INPUT_PULLUP);
  pinMode(FIRE_SENSOR_PIN, INPUT_PULLUP);
  pinMode(QUAKE_SENSOR_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  stopMotor();
  digitalWrite(BUZZER_PIN, LOW);
  Serial.begin(115200);
  Serial.setTimeout(50);
  Serial.println("READY SHELTER_CONTROLLER");
  reportStatus();
}

void loop() {
  digitalWrite(STATUS_LED_PIN, state == DEPLOYING || state == RETRACTING);
  readSerialCommands();
  updateSensors();
  delay(20);
}
