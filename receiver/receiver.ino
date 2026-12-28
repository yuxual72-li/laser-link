
// Laser Link v2 - RECEIVER (Arduino Nano R4) - photoresistor version
// Listens for laser pulses from the transmitter board and decodes them back into text.
//
// Wiring (voltage divider):
//   5V -> photoresistor -> A0 -> 10k resistor -> GND
//   More light on the photoresistor = higher reading on A0.
//
// Serial Monitor: 9600 baud, line ending "Newline".
//   Received text is printed automatically.
//   When the transmitter runs "test", this board prints the bit error rate.
//   Type "raw" to print the A0 reading 5 times per second (use it to set LIGHT_THRESHOLD).
//   Type "raw" again to stop.
//
// The receiver has no shared clock with the transmitter. It waits for the
// start bit (laser turns ON), then samples each bit in the middle of its time slot.
// BIT_US and TEST_BYTES must be the same on the transmitter and the receiver.
 
const int SENSOR_PIN = A0;
 
// A0 reading above this = light. Run "raw", note the value with the laser ON and OFF,
// and set this to roughly halfway between them.
int LIGHT_THRESHOLD = 600;
 
const unsigned long BIT_US = 50000;  // 50 ms per bit = 20 bits per second (photoresistors are slow)
const unsigned int TEST_BYTES = 50;
const uint8_t TEST_START = 0x02;
const unsigned long TEST_TIMEOUT_US = BIT_US * 30;  // no start bit for this long = signal lost
 
const int NO_BYTE = -1;
const int FRAME_ERROR = -2;
const int GLITCH = -3;
 
uint16_t lfsrState;
bool rawMode = false;
 
// Same generator as the transmitter.
uint8_t nextTestByte() {
  lfsrState ^= lfsrState << 7;
  lfsrState ^= lfsrState >> 9;
  lfsrState ^= lfsrState << 8;
  return (uint8_t)(lfsrState & 0xFF);
}
 
bool lightDetected() {
  return analogRead(SENSOR_PIN) > LIGHT_THRESHOLD;
}
 
void waitUntil(unsigned long t) {
  while ((long)(micros() - t) < 0) {
  }
}
 
// Wait for a start bit, then read one byte. timeoutUs = 0 means wait forever.
int readByte(unsigned long timeoutUs) {
  unsigned long waitStart = micros();
  while (!lightDetected()) {
    if (timeoutUs > 0 && (micros() - waitStart) > timeoutUs) return NO_BYTE;
    if (Serial.available()) return NO_BYTE;  // let loop() handle typed commands
  }
  unsigned long start = micros();
 
  waitUntil(start + BIT_US / 2);
  if (!lightDetected()) return GLITCH;
 
  uint8_t data = 0;
  for (int i = 0; i < 8; i++) {
    waitUntil(start + BIT_US * (i + 1) + BIT_US / 2);
    if (lightDetected()) data |= (1 << i);
  }
 
  waitUntil(start + BIT_US * 9 + BIT_US / 2);
  if (lightDetected()) {
    while (lightDetected()) {
    }  // wait for the beam to go dark before listening again
    return FRAME_ERROR;
  }
  return data;
}
 
void runTest() {
  lfsrState = 0xACE1;
  unsigned long bitErrors = 0;
  unsigned int received = 0;
 
  for (unsigned int n = 0; n < TEST_BYTES; n++) {
    uint8_t expected = nextTestByte();
    int b = readByte(TEST_TIMEOUT_US);
    if (b == NO_BYTE) {
      Serial.print("Signal lost after ");
      Serial.print(received);
      Serial.println(" bytes.");
      break;
    }
    received++;
    if (b < 0) {
      bitErrors += 8;
    } else {
      bitErrors += __builtin_popcount((uint8_t)b ^ expected);
    }
  }
 
  unsigned long totalBits = (unsigned long)received * 8;
  Serial.println();
  Serial.print("TEST: received ");
  Serial.print(received);
  Serial.print("/");
  Serial.print(TEST_BYTES);
  Serial.print(" bytes, bit errors: ");
  Serial.print(bitErrors);
  if (totalBits > 0) {
    Serial.print("  (bit error rate = ");
    Serial.print((float)bitErrors / totalBits, 6);
    Serial.print(")");
  }
  Serial.println();
}
 
void setup() {
  Serial.begin(9600);
  Serial.println("Receiver ready (photoresistor on A0). Type \"raw\" to see light readings.");
}
 
void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd == "raw") {
      rawMode = !rawMode;
      Serial.println(rawMode ? "Raw mode ON (type raw again to stop)" : "Raw mode OFF, listening for data");
    }
    return;
  }
 
  if (rawMode) {
    Serial.println(analogRead(SENSOR_PIN));
    delay(200);
    return;
  }
 
  int b = readByte(0);
  if (b < 0) return;
  if (b == TEST_START) {
    runTest();
    return;
  }
  Serial.print((char)b);
}