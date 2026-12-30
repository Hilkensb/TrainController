#include <Dmx_ESP32.h>

#define DMX_VDCP174_NB_CHANNELS 16  // max is 192

HardwareSerial* DMX_PORT = &Serial1;
const int TX_PIN = 17;  // unused for the moment
const int RX_PIN = 16;  // connected to MAX3485 RO

dmxRx dmx(DMX_PORT, RX_PIN);

// dmx data array of maxium possible size (only 193 channels in our cases (0 included ))
uint8_t dmxData[DMX_CHANNELS];
unsigned long lastPrint = 0;

// Previous DMX value 
static uint8_t prev[DMX_VDCP174_NB_CHANNELS + 1] = { 0 };

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("DMX Receiver Test Ready...");

  //config dmx
  dmx.configure();
  dmx.start();
}

void loop() {
  // put your main code here, to run repeatedly:
  // if packet is received then read the data for all channels till DMX_VDCP174_NB_CHANNELS
  if (dmx.hasUpdated(100)) {
    dmx.readBytes(dmxData, DMX_CHANNELS, 0);
    for (int ch = 1; ch <= DMX_VDCP174_NB_CHANNELS; ch++) {
      if (dmxData[ch] != prev[ch]) {
        prev[ch] = dmxData[ch];
        Serial.printf("Ch %d -> %d\n", ch, dmxData[ch]);
      }
    }
    Serial.println();
  }
}