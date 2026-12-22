#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize LCD (Address 0x27, 16 columns, 2 rows)
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ==========================================
// HARDWARE PIN MAPPING
// ==========================================
// Relays
const int IN1 = 12;
const int IN2 = 2;
const int IN3 = 3;
const int IN4 = 4;

// BTS7960 Motor Driver
const int R_EN = 7;
const int L_EN = 8;
const int R_PWM = 5;
const int L_PWM = 6;

// Sensors (Inputs)
const int LVL_HIGH = 11;
const int LVL_LOW = 13;
const int WTR_SN_01 = 10;
const int WTR_SN_02 = 9;
const int PH_P0 = A0;
const int PH_T0 = A1;

void setup() {
  Wire.begin();
  lcd.init();
  lcd.backlight();

  // 1. Configure Outputs
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
  pinMode(R_EN, OUTPUT); pinMode(L_EN, OUTPUT);
  pinMode(R_PWM, OUTPUT); pinMode(L_PWM, OUTPUT);

  // Set all outputs safely to 0V initially
  digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
  digitalWrite(R_EN, LOW); digitalWrite(L_EN, LOW);
  digitalWrite(R_PWM, LOW); digitalWrite(L_PWM, LOW);

  // 2. Configure Inputs (CRITICAL: Must use internal pull-ups to prevent floating)
  pinMode(LVL_HIGH, INPUT_PULLUP);
  pinMode(LVL_LOW, INPUT_PULLUP);
  pinMode(WTR_SN_01, INPUT_PULLUP);
  pinMode(WTR_SN_02, INPUT_PULLUP);
  pinMode(PH_P0, INPUT);
  pinMode(PH_T0, INPUT);

  lcd.setCursor(0, 0);
  lcd.print("System Diag v1.0");
  lcd.setCursor(0, 1);
  lcd.print("Starting Test...");
  delay(3000);
}

// Helper function to handle the 12-second LCD output test cycle
void testOutputPin(const char* moduleName, const char* pinName, int pinNumber) {
  // Phase HIGH (8 Seconds)
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(moduleName); lcd.print(" "); lcd.print(pinName);
  lcd.setCursor(0, 1);
  lcd.print("EXPECT: 5.0V    ");
  digitalWrite(pinNumber, HIGH);
  delay(8000); 

  // Phase LOW (4 Seconds)
  lcd.setCursor(0, 1);
  lcd.print("EXPECT: 0.0V    ");
  digitalWrite(pinNumber, LOW);
  delay(4000); 
}

void loop() {
  // ==========================================
  // PHASE 1: RELAY OUTPUT TESTS
  // ==========================================
  // While 5.0V is commanded, you should hear the physical relay "click" 
  // and see the indicator LED on the relay board light up.
  testOutputPin("Relay 1", "(D12)", IN1);
  testOutputPin("Relay 2", "(D2)", IN2);
  testOutputPin("Relay 3", "(D3)", IN3);
  testOutputPin("Relay 4", "(D4)", IN4);

  // ==========================================
  // PHASE 2: BTS7960 OUTPUT TESTS
  // ==========================================
  testOutputPin("BTS R_EN", "(D7)", R_EN);
  testOutputPin("BTS L_EN", "(D8)", L_EN);
  testOutputPin("BTS R_PWM", "(D5)", R_PWM);
  testOutputPin("BTS L_PWM", "(D6)", L_PWM);

  // ==========================================
  // PHASE 3: LIVE SENSOR READINGS (30 Seconds)
  // ==========================================
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SENSOR TEST MODE");
  lcd.setCursor(0, 1);
  lcd.print("Trigger them now");
  delay(3000);
  lcd.clear();

  // Run a rapid refresh loop for 30 seconds so you can physically dip 
  // sensors in water or move the float switches up and down with your hand.
  unsigned long startTime = millis();
  while (millis() - startTime < 30000) {
    
    // Read Digital Sensors (Inverted logic: switch closed to ground reads as 0/LOW)
    int fHi = digitalRead(LVL_HIGH);
    int fLo = digitalRead(LVL_LOW);
    int w1 = digitalRead(WTR_SN_01);
    
    // Read Analog pH Sensor
    int phRaw = analogRead(PH_P0);

    // Update Top Row: Floats and Water
    lcd.setCursor(0, 0);
    lcd.print("Hi:"); lcd.print(fHi);
    lcd.print(" Lo:"); lcd.print(fLo);
    lcd.print(" W1:"); lcd.print(w1);
    lcd.print("   "); // Padding to clear old characters

    // Update Bottom Row: pH Sensor
    lcd.setCursor(0, 1);
    lcd.print("pH(A0): "); 
    lcd.print(phRaw);
    lcd.print("    "); // Padding
    
    delay(200); // 5 FPS refresh rate
  }

  // Restart sequence
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Cycle Complete.");
  lcd.setCursor(0, 1);
  lcd.print("Restarting...");
  delay(3000);
}