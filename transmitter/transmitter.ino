// Laser Link v2 - TRANSMITTER (Arduino Uno R3)
// Sends text over a laser beam to a separate receiver board.
//
// Wiring:
//   KY-008 laser:  S -> pin 8,  - -> GND   (middle pin not connected)
//
// Serial Monitor: 9600 baud, line ending "Newline".
//   Type any message to send it.
//   "demo" -> sends "Hello Observable Space!"
//   "test" -> sends 50 pseudo-random bytes; the receiver reports the bit error rate
//   "on" / "off" -> hold the laser on or off (for aligning; watch the receiver's red LED)
//
// Frame per byte: start bit (laser ON), 8 data bits (LSB first), 2 stop bits (laser OFF).
// BIT_US must be the same on the transmitter and the receiver.

const int LASER_PIN = 8;
const unsigned long BIT_US = 50000;  // 50 ms per bit = 20 bits per second (matches the photoresistor receiver)
const unsigned int TEST_BYTES = 50;
const uint8_t TEST_START = 0x02;    // tells the receiver a test is starting

uint16_t lfsrState;

// Same pseudo-random generator as the receiver, so both sides know the expected bytes.
uint8_t nextTestByte() {
  lfsrState ^= lfsrState << 7;
  lfsrState ^= lfsrState >> 9;
  lfsrState ^= lfsrState << 8;
  return (uint8_t)(lfsrState & 0xFF);
}

void waitUntil(unsigned long t) {
  while ((long)(micros() - t) < 0) {
  }
}

void sendByte(uint8_t data) {
  unsigned long t = micros();
  digitalWrite(LASER_PIN, HIGH);  // start bit
  t += BIT_US;
  waitUntil(t);
  for (int i = 0; i < 8; i++) {
    digitalWrite(LASER_PIN, ((data >> i) & 1) ? HIGH : LOW);
    t += BIT_US;
    waitUntil(t);
  }
  digitalWrite(LASER_PIN, LOW);  // 2 stop bits
  t += 2 * BIT_US;
  waitUntil(t);
}

void sendText(const String &msg) {
  for (unsigned int i = 0; i < msg.length(); i++) {
    sendByte((uint8_t)msg[i]);
  }
  sendByte('\n');
}

void runTest() {
  Serial.print("Sending ");
  Serial.print(TEST_BYTES);
  Serial.println(" test bytes... check the receiver's Serial Monitor.");
  lfsrState = 0xACE1;
  sendByte(TEST_START);
  unsigned long startMs = millis();
  for (unsigned int n = 0; n < TEST_BYTES; n++) {
    sendByte(nextTestByte());
  }
  Serial.print("Done in ");
  Serial.print((millis() - startMs) / 1000.0, 2);
  Serial.println(" s");
}

void setup() {
  pinMode(LASER_PIN, OUTPUT);
  digitalWrite(LASER_PIN, LOW);
  Serial.begin(9600);
  Serial.println("Transmitter ready. Type a message, \"demo\", \"test\", \"on\" or \"off\".");
}

void loop() {
  if (!Serial.available()) return;

  String msg = Serial.readStringUntil('\n');
  msg.trim();
  if (msg.length() == 0) return;

  if (msg == "on") {
    digitalWrite(LASER_PIN, HIGH);
    Serial.println("Laser ON (aim it at the receiver; its red LED should change).");
    return;
  }
  if (msg == "off") {
    digitalWrite(LASER_PIN, LOW);
    Serial.println("Laser OFF.");
    return;
  }
  if (msg == "test") {
    runTest();
    return;
  }
  if (msg == "demo") {
    msg = "Hello Observable Space!";
  }

  Serial.print("Sending: ");
  Serial.println(msg);
  sendText(msg);
}