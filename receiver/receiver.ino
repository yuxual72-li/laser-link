// Laser Link v2 - RECEIVER (Arduino Uno R4)
// Listens for laser pulses from the transmitter board and decodes them back into text.
//
// Wiring:
//   Laser receiver module:  VCC -> 5V,  OUT -> pin 2,  GND -> GND
//
// Serial Monitor: 9600 baud.
//   Received text is printed automatically.
//   When the transmitter runs "test", this board prints the bit error rate.
//
// The receiver has no shared clock with the transmitter. It waits for the
// start bit (laser turns ON), then samples each bit in the middle of its time slot.
// BIT_US must be the same on the transmitter and the receiver.

const int SENSOR_PIN = 2;

// Some receiver modules read HIGH when lit, others read LOW.
// If you get garbage or nothing, flip this and re-upload.
const bool LIGHT_READS_HIGH = true;

const unsigned long BIT_US = 5000;  // must match the transmitter
const unsigned int TEST_BYTES = 500;
const uint8_t TEST_START = 0x02;
const unsigned long TEST_TIMEOUT_US = 500000;  // 0.5 s with no byte = signal lost

const int NO_BYTE = -1;      // timed out waiting for a start bit
const int FRAME_ERROR = -2;  // stop bit was not dark
const int GLITCH = -3;       // light vanished before the middle of the start bit

uint16_t lfsrState;
unsigned long framingErrors = 0;

// Same generator as the transmitter.
uint8_t nextTestByte() {
  lfsrState ^= lfsrState << 7;
  lfsrState ^= lfsrState >> 9;
  lfsrState ^= lfsrState << 8;
  return (uint8_t)(lfsrState & 0xFF);
}

bool lightDetected() {
  int v = digitalRead(SENSOR_PIN);
  return LIGHT_READS_HIGH ? (v == HIGH) : (v == LOW);
}

void waitUntil(unsigned long t) {
  while ((long)(micros() - t) < 0) {
  }
}

// Wait for a start bit, then read one byte.
// timeoutUs = 0 means wait forever.
int readByte(unsigned long timeoutUs) {
  unsigned long waitStart = micros();
  while (!lightDetected()) {
    if (timeoutUs > 0 && (micros() - waitStart) > timeoutUs) return NO_BYTE;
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
    framingErrors++;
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
      bitErrors += 8;  // count a broken frame as a fully wrong byte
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
  pinMode(SENSOR_PIN, INPUT);
  Serial.begin(9600);
  Serial.println("Receiver ready. Waiting for laser data...");
}

void loop() {
  int b = readByte(0);
  if (b == GLITCH || b == FRAME_ERROR) return;
  if (b == TEST_START) {
    runTest();
    return;
  }
  Serial.print((char)b);
}
