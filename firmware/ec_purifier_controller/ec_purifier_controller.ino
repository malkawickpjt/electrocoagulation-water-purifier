/*
 * Automated Electrocoagulation (EC) Water Purifier Controller
 * Master State Machine (V6.2 - Single Tank SBR Architecture with Decoupled Dosing)
 * Board: Arduino UNO / Custom ATmega328P
 */

#include <Wire.h>
#include <Adafruit_INA219.h>

// ==========================================
// 1. HARDWARE PINOUT & DEFINITIONS
// ==========================================
// Motor Driver (BTS7960)
#define R_PWM 5
#define L_PWM 6
#define R_EN  7
#define L_EN  8

// Relays (Active LOW)
#define IN1_SOLENOID 9
#define IN2_PUMP     10

// Sensors
#define FLOAT_BOTTOM 2  // INPUT_PULLUP (LOW = Triggered/Empty)
#define FLOAT_TOP    3  // INPUT_PULLUP (LOW = Triggered/Full Failsafe)
#define XKC_TOP      4  // ACTIVE LOW: LOW = Water Present
#define XKC_BOTTOM   11 // ACTIVE LOW: LOW = Water Present

// UI Buttons
#define BTN_ACK      12 // INPUT_PULLUP (LOW = Pressed). Used to clear alarms.

// System Parameters
#define PWM_DUTY_CYCLE             150
#define MAX_CURRENT_A              3.0
#define TARGET_AL_MG               23.0       // 1.5L * ~15mg/L target
#define SETTLING_TIME_MS           2700000UL  // 45 Minutes (Single Tank Protocol)
#define MAX_BATCHES                5          // Number of batches before requiring sludge drain
#define POLARITY_SWAP_INTERVAL_MS  10000UL    // Swap polarity every 10 seconds

// Faraday's Law Constant for Aluminum (Molar Mass = 26.98 g/mol, Valency z = 3)
// Mass (mg) = [ Current (A) * dt (ms) * 26.98 ] / [ 3 * 96485 (C/mol) ]
const float FARADAY_CONST = 26.98 / (3.0 * 96485.0);

Adafruit_INA219 ina219;

// ==========================================
// 2. STATE MACHINE DEFINITIONS
// ==========================================
enum SystemState {
  STATE_0_STANDBY,
  STATE_1_FILL_AND_DOSE, // Decoupled Phase: Solenoid and Plates operate independently
  STATE_2_SETTLING,
  STATE_3_EXTRACTION,
  STATE_4_MAINTENANCE,   // Sludge Removal Mode
  STATE_FAULT
};

SystemState currentState = STATE_0_STANDBY;

// Timing & Memory Variables
unsigned long previousMillis = 0;
unsigned long settlingStartMillis = 0;
unsigned long lastPrintMillis = 0;
unsigned long lastPolaritySwapMillis = 0;
float accumulatedAl_mg = 0.0;
int batchCount = 0; 
bool isForwardPolarity = true; // Tracks current H-Bridge direction

// ==========================================
// 3. INITIALIZATION
// ==========================================
void setup() {
  Serial.begin(115200);
  Wire.begin(); // SDA = A4, SCL = A5

  // Initialize outputs
  pinMode(R_PWM, OUTPUT);
  pinMode(L_PWM, OUTPUT);
  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);
  pinMode(IN1_SOLENOID, OUTPUT);
  pinMode(IN2_PUMP, OUTPUT);

  // Default safely to OFF
  turnOffPlates();
  digitalWrite(IN1_SOLENOID, HIGH); // Active LOW relay OFF
  digitalWrite(IN2_PUMP, HIGH);     // Active LOW relay OFF

  // Initialize inputs
  pinMode(FLOAT_BOTTOM, INPUT_PULLUP);
  pinMode(FLOAT_TOP, INPUT_PULLUP);
  pinMode(BTN_ACK, INPUT_PULLUP);
  
  // XKC sensors default to INPUT
  pinMode(XKC_BOTTOM, INPUT);
  pinMode(XKC_TOP, INPUT);

  // Initialize INA219 Sensor
  if (!ina219.begin()) {
    Serial.println(F("ERROR: Failed to find INA219 chip. Halting."));
    while (1) { delay(10); } // Blocker only permitted in setup()
  }

  Serial.println(F("\n====================================="));
  Serial.println(F("   SYSTEM BOOT: STANDBY MODE ACTIVE  "));
  Serial.println(F("====================================="));
}

// Utility Function: Safely power down EC plates
void turnOffPlates() {
  analogWrite(R_PWM, 0);
  analogWrite(L_PWM, 0);
  digitalWrite(R_EN, LOW);
  digitalWrite(L_EN, LOW);
}

// ==========================================
// 4. MAIN EXECUTION LOOP
// ==========================================
void loop() {
  unsigned long currentMillis = millis();

  // ----------------------------------------
  // SERIAL OVERRIDE MENU (SCADA God Mode)
  // ----------------------------------------
  if (Serial.available() > 0) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toUpperCase();

    Serial.print(F("\n[SCADA COMMAND RECEIVED]: "));
    Serial.println(cmd);

    if (cmd == "STANDBY") {
      Serial.println(F(">>> OVERRIDE: Forcing STATE 0 (STANDBY) <<<"));
      currentState = STATE_0_STANDBY;
    } 
    else if (cmd == "EXTRACT") {
      Serial.println(F(">>> OVERRIDE: Forcing STATE 3 (EXTRACTION PUMP) <<<"));
      currentState = STATE_3_EXTRACTION;
    } 
    else if (cmd.startsWith("T")) {
      int elapsedMins = cmd.substring(1).toInt();
      unsigned long elapsedMillis = (unsigned long)elapsedMins * 60000UL;
      Serial.print(F(">>> OVERRIDE: Recovering Settling Phase ("));
      Serial.print(elapsedMins);
      Serial.println(F(" mins already elapsed) <<<"));
      settlingStartMillis = currentMillis - elapsedMillis; 
      currentState = STATE_2_SETTLING;
    }
  }

  // ----------------------------------------
  // GLOBAL FAILSAFE (Highest Priority)
  // ----------------------------------------
  if (digitalRead(FLOAT_TOP) == LOW) {
    turnOffPlates();
    digitalWrite(IN1_SOLENOID, HIGH); 
    digitalWrite(IN2_PUMP, HIGH);     
    if (currentState != STATE_0_STANDBY) {
      currentState = STATE_0_STANDBY;
      Serial.println(F("\n### FAILSAFE TRIGGERED ### Storage tank critically full."));
      Serial.println(F("Forcing STATE 0 (Standby). Actuators disabled."));
    }
  }

  // ----------------------------------------
  // STATE MACHINE LOGIC
  // ----------------------------------------
  switch (currentState) {

    case STATE_0_STANDBY:
      turnOffPlates();
      digitalWrite(IN1_SOLENOID, HIGH);
      digitalWrite(IN2_PUMP, HIGH);

      // --- THE BATCH RESCUE OVERRIDE ---
      if (digitalRead(BTN_ACK) == LOW) {
        delay(50);
        if (digitalRead(BTN_ACK) == LOW) {
          Serial.println(F("\n>>> MANUAL OVERRIDE: Forcing Pump Extraction <<<"));
          currentState = STATE_3_EXTRACTION;
          delay(1000); 
          break; 
        }
      }

      // Transition condition: Clean water storage tank is empty/ready
      if (digitalRead(FLOAT_BOTTOM) == LOW) {
        Serial.print(F("\n--- NEW BATCH STARTING (Batch "));
        Serial.print(batchCount + 1);
        Serial.println(F(") ---"));
        Serial.println(F("TRANSITION: Entering STATE 1 (Fill & Dose Phase)."));
        
        accumulatedAl_mg = 0.0;
        isForwardPolarity = true;
        previousMillis = currentMillis; 
        lastPolaritySwapMillis = currentMillis;
        
        currentState = STATE_1_FILL_AND_DOSE;
      }
      break;

    case STATE_1_FILL_AND_DOSE:
      {
        // --- 1. EVALUATE COMPLETION STATUS ---
        bool tankIsFull = (digitalRead(XKC_TOP) == LOW);
        bool dosingIsComplete = (accumulatedAl_mg >= TARGET_AL_MG);

        // --- 2. CONTROL THE SOLENOID (Volume) ---
        if (tankIsFull) {
          digitalWrite(IN1_SOLENOID, HIGH); // Tank full, close valve
        } else {
          digitalWrite(IN1_SOLENOID, LOW);  // Tank not full, keep filling
        }

        // --- 3. CONTROL THE EC PLATES (Chemistry) ---
        if (dosingIsComplete) {
          turnOffPlates(); // Target mass reached, stop electrolysis
        } else {
          // A. INTRA-BATCH POLARITY REVERSAL
          if (currentMillis - lastPolaritySwapMillis >= POLARITY_SWAP_INTERVAL_MS) {
            isForwardPolarity = !isForwardPolarity; 
            lastPolaritySwapMillis = currentMillis;
          }

          // B. APPLY H-BRIDGE POWER
          if (isForwardPolarity) {
            analogWrite(R_PWM, PWM_DUTY_CYCLE);
            analogWrite(L_PWM, 0);
            digitalWrite(R_EN, HIGH);
            digitalWrite(L_EN, HIGH);
          } else {
            analogWrite(R_PWM, 0);
            analogWrite(L_PWM, PWM_DUTY_CYCLE);
            digitalWrite(R_EN, HIGH);
            digitalWrite(L_EN, HIGH);
          }

          // C. CURRENT SENSING & SAFETY
          float current_mA = ina219.getCurrent_mA();
          float current_A = abs(current_mA / 1000.0); 

          if (current_A > MAX_CURRENT_A) {
            turnOffPlates();
            digitalWrite(IN1_SOLENOID, HIGH);
            Serial.println(F("\nFAULT: Overcurrent detected (>3.0A). Halting."));
            currentState = STATE_FAULT;
            break;
          }

          // D. FARADAY'S INTEGRATION (Only calculate if plates are ON)
          unsigned long dt = currentMillis - previousMillis;
          accumulatedAl_mg += current_A * dt * FARADAY_CONST;
        }

        // --- TIMING HOUSEKEEPING ---
        previousMillis = currentMillis; 

        // Telemetry every 1000ms
        if (currentMillis - lastPrintMillis >= 1000) {
          lastPrintMillis = currentMillis;
          Serial.print(F("Status: ["));
          Serial.print(tankIsFull ? F("FULL") : F("FILLING"));
          Serial.print(F("] | ["));
          Serial.print(dosingIsComplete ? F("DOSED") : F("DOSING "));
          Serial.print(isForwardPolarity ? F("FWD") : F("REV"));
          Serial.print(F("]... Accumulated Al: "));
          Serial.print(accumulatedAl_mg);
          Serial.println(F(" mg"));
        }

        // --- 4. MASTER TRANSITION TRIGGER ---
        // Only move to settling when BOTH physical water level AND chemical dosing are finished.
        if (tankIsFull && dosingIsComplete) {
          Serial.println(F("\nTRANSITION: Tank is Full AND Target Mass Reached."));
          Serial.println(F("Entering STATE 2 (Settling Phase)."));
          
          turnOffPlates(); // Failsafe
          digitalWrite(IN1_SOLENOID, HIGH); // Failsafe
          
          delay(5000); // 5-second mechanical calm down for sloshing water
          settlingStartMillis = millis(); // Lock in the start time
          
          currentState = STATE_2_SETTLING;
        }
      }
      break;

    case STATE_2_SETTLING:
      turnOffPlates();
      digitalWrite(IN1_SOLENOID, HIGH);
      digitalWrite(IN2_PUMP, HIGH);

      if (currentMillis - settlingStartMillis >= SETTLING_TIME_MS) {
        Serial.println(F("\nTRANSITION: 45-Min Settling complete. Entering STATE 3 (Pump Extraction)."));
        currentState = STATE_3_EXTRACTION;
      }
      
      if (currentMillis - lastPrintMillis >= 60000) {
          lastPrintMillis = currentMillis;
          unsigned long timeElapsed = (currentMillis - settlingStartMillis) / 60000;
          Serial.print(F("Settling... "));
          Serial.print(timeElapsed);
          Serial.println(F(" minutes elapsed."));
      }
      break;

    case STATE_3_EXTRACTION:
      digitalWrite(IN2_PUMP, LOW); // Extract clean middle layer

      if (digitalRead(XKC_BOTTOM) == HIGH) { // Water drops below the safe extraction zone
        digitalWrite(IN2_PUMP, HIGH); 
        
        batchCount++;
        Serial.print(F("\n>>> BATCH "));
        Serial.print(batchCount);
        Serial.println(F(" COMPLETED SUCCESSFULLY <<<"));
        
        if (batchCount >= MAX_BATCHES) {
           Serial.println(F("TRANSITION: Maintenance limit reached. Entering STATE 4 (Maintenance)."));
           currentState = STATE_4_MAINTENANCE;
        } else {
           Serial.println(F("TRANSITION: Entering STATE 0 (Standby)."));
           currentState = STATE_0_STANDBY;
        }
      }
      break;

    case STATE_4_MAINTENANCE:
      turnOffPlates();
      digitalWrite(IN1_SOLENOID, HIGH);
      digitalWrite(IN2_PUMP, HIGH);

      if (currentMillis - lastPrintMillis >= 5000) {
          lastPrintMillis = currentMillis;
          Serial.println(F("\n*** MAINTENANCE REQUIRED ***"));
          Serial.println(F("Sludge buffer full. Please open manual blowdown valve to drain."));
          Serial.println(F("Press the ACKNOWLEDGE BUTTON (Pin 12) once cleared."));
      }

      if (digitalRead(BTN_ACK) == LOW) {
         delay(50); 
         if (digitalRead(BTN_ACK) == LOW) {
            batchCount = 0; 
            Serial.println(F("\n>>> ALARM CLEARED: Maintenance Acknowledged <<<"));
            Serial.println(F("TRANSITION: Entering STATE 0 (Standby)."));
            currentState = STATE_0_STANDBY;
            delay(500); 
         }
      }
      break;

    case STATE_FAULT:
      if (currentMillis - lastPrintMillis >= 10000) {
          lastPrintMillis = currentMillis;
          Serial.println(F("SYSTEM HALTED: Hardware Fault (Overcurrent). Press RST on Arduino to reboot."));
      }
      break;
  }
}