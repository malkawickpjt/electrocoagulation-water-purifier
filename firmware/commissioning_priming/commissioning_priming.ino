/*
 * SYSTEM COMMISSIONING & PRIMING UTILITY (V2 - ACTIVE LOW SENSORS)
 * Use this to safely fill pipes, check for leaks, and flush the CTO block.
 */

// --- PIN DEFINITIONS ---
#define R_PWM 5
#define L_PWM 6
#define R_EN  7
#define L_EN  8
#define IN1_SOLENOID 9
#define IN2_PUMP     10
#define XKC_BOTTOM   11
#define XKC_TOP      4

void setup() {
  Serial.begin(115200);

  // Initialize outputs
  pinMode(R_PWM, OUTPUT);
  pinMode(L_PWM, OUTPUT);
  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);
  pinMode(IN1_SOLENOID, OUTPUT);
  pinMode(IN2_PUMP, OUTPUT);

  // Securely lock the EC plates OFF (Do NOT treat water during priming)
  analogWrite(R_PWM, 0);
  analogWrite(L_PWM, 0);
  digitalWrite(R_EN, LOW);
  digitalWrite(L_EN, LOW);
  
  digitalWrite(IN1_SOLENOID, HIGH); // OFF
  digitalWrite(IN2_PUMP, HIGH);     // OFF

  pinMode(XKC_BOTTOM, INPUT);
  pinMode(XKC_TOP, INPUT);

  Serial.println("=====================================");
  Serial.println("   PRIMING & COMMISSIONING UTILITY   ");
  Serial.println("   (SENSOR LOGIC: ACTIVE LOW)        ");
  Serial.println("=====================================");
  Serial.println("WARNING: Route CTO output to a waste bucket!");
  Serial.println("\nCOMMANDS:");
  Serial.println("  [1] -> Auto-Fill Clarifier (Stops at Top Sensor)");
  Serial.println("  [2] -> Run Pump / Flush CTO (Stops at Bottom Sensor)");
  Serial.println("  [0] -> EMERGENCY STOP ALL");
  Serial.println("-------------------------------------\n");
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    // --- FILLING SEQUENCE ---
    if (cmd == '1') {
      Serial.println(">>> PRIMING INLET: Solenoid OPEN...");
      digitalWrite(IN1_SOLENOID, LOW); 
      
      // Wait safely until water hits the top sensor (Sensor goes LOW)
      // Since it's dry right now, the sensor reads HIGH.
      while (digitalRead(XKC_TOP) == HIGH) {
        if (Serial.available() > 0 && Serial.read() == '0') {
          Serial.println("\n*** ABORTED BY USER ***");
          break;
        }
        delay(50); // Small delay to prevent serial flooding
      }
      
      digitalWrite(IN1_SOLENOID, HIGH); // Close Solenoid
      Serial.println(">>> INLET PRIMED: Solenoid CLOSED. Check for leaks.");
    } 
    
    // --- PUMPING / FLUSHING SEQUENCE ---
    else if (cmd == '2') {
      // If the tank is empty, the bottom sensor reads HIGH.
      if (digitalRead(XKC_BOTTOM) == HIGH) {
         Serial.println("ERROR: Clarifier is empty. Fill it with [1] first.");
      } else {
        Serial.println(">>> FLUSHING CTO: Pump ON...");
        digitalWrite(IN2_PUMP, LOW);
        
        // Wait safely until water drops below bottom sensor (Sensor goes HIGH)
        // Since it's wet right now, the sensor reads LOW.
        while (digitalRead(XKC_BOTTOM) == LOW) {
          if (Serial.available() > 0 && Serial.read() == '0') {
            Serial.println("\n*** ABORTED BY USER ***");
            break;
          }
          delay(50);
        }
        
        digitalWrite(IN2_PUMP, HIGH); // Turn Pump OFF
        Serial.println(">>> FLUSH COMPLETE: Pump OFF.");
      }
    } 
    
    // --- EMERGENCY STOP ---
    else if (cmd == '0') {
      digitalWrite(IN1_SOLENOID, HIGH);
      digitalWrite(IN2_PUMP, HIGH);
      Serial.println("\n*** EMERGENCY STOP ACTIVATED *** All valves closed.");
    }
  }
}