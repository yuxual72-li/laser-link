// Laser Link v1: send text over a laser beam and measure the bit error rate.
// One Arduino, loopback setup: the laser module points at the receiver module.
//
// Wiring:
//   Laser module (KY-008):    S -> pin 8,  - -> GND
//   Laser receiver module:    OUT -> pin 2, VCC -> 5V, GND -> GND
//
// Serial Monitor: 9600 baud, line ending "Newline".
//   Type any message to send it over the laser.
//   Type "test" to send 500 random bytes and report the bit error rate.
//   Type "align" to check that the receiver sees the laser.

const int LASER_PIN = 8;
const int SENSOR_PIN = 2;

// Some receiver modules read HIGH when lit, others read LOW.
// Run "align" first; if lit/unlit come out backwards, flip this.
const bool LIGHT_READS_HIGH = true;

// Time per bit in microseconds. 5000 us = 200 bits per second.
// Try making this smaller later to see where errors start.
const unsigned long BIT_US = 5000;

bool lightDetected() {
  int v = digitalRead(SENSOR_PIN);
  return LIGHT_READS_HIGH ? (v == HIGH) : (v == LOW);
}

// Turn the laser on (1) or off (0) for one bit period.
// Sample the receiver in the middle of the bit and return what it saw.
bool sendBit(bool bit) {
  digitalWrite(LASER_PIN, bit ? HIGH : LOW);
  delayMicroseconds(BIT_US / 2);
  bool seen = lightDetected();
  delayMicroseconds(BIT_US / 2);
  return seen;
}

// Frame: start bit (laser ON), 8 data bits (least significant first), stop bit (laser OFF).
// Returns the byte the receiver reconstructed and adds any wrong bits to bitErrors.
uint8_t sendByte(uint8_t data, unsigned long &bitErrors) {
  sendBit(true);  // start bit
  uint8_t received = 0;
  for (int i = 0; i < 8; i++) {
    bool bit = (data >> i) & 1;
    bool seen = sendBit(bit);
    if (seen) received |= (1 << i);
    if (seen != bit) bitErrors++;
  }
  sendBit(false);  // stop bit
  return received;
}

void runAlignCheck() {
  digitalWrite(LASER_PIN, HIGH);
  delay(200);
  bool lit = lightDetected();
  digitalWrite(LASER_PIN, LOW);
  delay(200);
  bool dark = lightDetected();
  Serial.print("Laser ON  -> receiver sees light: ");
  Serial.println(lit ? "yes" : "NO");
  Serial.print("Laser OFF -> receiver sees light: ");
  Serial.println(dark ? "YES" : "no");
  if (lit && !dark) {
    Serial.println("Aligned. Ready to send.");
  } else if (!lit && dark) {
    Serial.println("Backwards: flip LIGHT_READS_HIGH and re-upload.");
  } else {
    Serial.println("Not aligned: aim the laser at the receiver's sensor, or block room light.");
  }
}

void runErrorTest() {
  const unsigned int NUM_BYTES = 500;
  unsigned long bitErrors = 0;
  randomSeed(analogRead(A0));

  unsigned long startMs = millis();
  for (unsigned int n = 0; n < NUM_BYTES; n++) {
    sendByte((uint8_t)random(256), bitErrors);
  }
  float seconds = (millis() - startMs) / 1000.0;

  unsigned long totalBits = (unsigned long)NUM_BYTES * 8;
  Serial.print("Sent ");
  Serial.print(totalBits);
  Serial.print(" data bits in ");
  Serial.print(seconds, 2);
  Serial.println(" s");
  Serial.print("Bit errors: ");
  Serial.print(bitErrors);
  Serial.print("  (bit error rate = ");
  Serial.print((float)bitErrors / totalBits, 6);
  Serial.println(")");
}

void setup() {
  pinMode(LASER_PIN, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);
  digitalWrite(LASER_PIN, LOW);
  Serial.begin(9600);
  Serial.println("Laser link ready. Type a message, \"align\", or \"test\".");
}

void loop() {
  if (!Serial.available()) return;

  String msg = Serial.readStringUntil('\n');
  msg.trim();
  if (msg.length() == 0) return;

  if (msg == "align") {
    runAlignCheck();
    return;
  }
  if (msg == "test") {
    runErrorTest();
    return;
  }

  unsigned long bitErrors = 0;
  Serial.print("Sent:     ");
  Serial.println(msg);
  Serial.print("Received: ");
  for (unsigned int i = 0; i < msg.length(); i++) {
    Serial.print((char)sendByte((uint8_t)msg[i], bitErrors));
  }
  Serial.println();
  Serial.print("Bit errors: ");
  Serial.println(bitErrors);
}
