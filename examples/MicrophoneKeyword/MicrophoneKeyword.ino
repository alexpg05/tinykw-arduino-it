/*
  TinyKW - keyword spotting from an I2S microphone (e.g. INMP441)

  Wiring (Arduino Nano ESP32):
    mic SCK -> D2
    mic WS  -> D3
    mic SD  -> D4
    mic VDD -> 3V3
    mic GND -> GND
    mic L/R -> GND (left channel)
*/

#include <ESP_I2S.h>
#include <tinykw.h>

const int PIN_SCK = D2;
const int PIN_WS  = D3;
const int PIN_SD  = D4;

// Keyword encodings can be retrieved from https://tinykw.com/encoder
// "ciao mondo" (Italian)
const uint8_t KEYWORD[48] = {
  0xc5, 0x2f, 0xdf, 0x4d, 0xe8, 0x1e, 0x4d, 0x87,
  0x61, 0x49, 0x8c, 0x24, 0x58, 0x14, 0xc0, 0xe0,
  0xa9, 0xea, 0x98, 0x13, 0xc8, 0x15, 0x26, 0x4c,
  0x05, 0xea, 0x25, 0xf2, 0xe2, 0xdb, 0x5a, 0x67,
  0x33, 0x92, 0x75, 0xf1, 0x95, 0x65, 0xb8, 0xc3,
  0x9d, 0xf5, 0x8a, 0x7a, 0x1f, 0x5b, 0xaf, 0x3f
};

// 0-255: higher = fewer false detections, lower = fewer missed detections
// It is recommended to start mid-range at 128.
const uint8_t DETECTION_THRESHOLD = 128;

I2SClass i2s;
static tkw_context ctx;

int32_t rawSamples[TKW_AUDIO_FRAME_SIZE];
int16_t samples[TKW_AUDIO_FRAME_SIZE];

// Callback called when keyword is detected.
void onDetection(uint8_t id, void* userCtx) {
  Serial.println("ciao mondo detected!");
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));  // toggle the LED
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  i2s.setPins(PIN_SCK, PIN_WS, -1, PIN_SD);
  if (!i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT, I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT)) {
    Serial.println("Failed to start I2S");
    while (true) {}
  }

  tkw_init(&ctx);
  uint8_t id;
  tkw_status status = tkw_add_keyword(KEYWORD, DETECTION_THRESHOLD, &id, &ctx);
  if (status != TKW_OK) {
    Serial.printf("tkw_add_keyword: %s\n", tkw_status_string(status));
    while (true) {}
  }
  tkw_set_callback(onDetection, NULL, &ctx);

  Serial.println("Say \"ciao mondo\"");
}

// Audio must be read every 30 ms so blocking the loop should be avoided (no delay())
void loop() {
  // read one 30 ms frame (480 samples at 16 kHz)
  i2s.readBytes((char*)rawSamples, sizeof(rawSamples));

  // the mic sends 24-bit samples in 32-bit slots: keep the top 16 bits
  for (int i = 0; i < TKW_AUDIO_FRAME_SIZE; i++) {
    samples[i] = rawSamples[i] >> 16;
  }

  // will call onDetection() when a keyword is detected
  tkw_process_frame(samples, TKW_AUDIO_FRAME_SIZE, &ctx);
}
