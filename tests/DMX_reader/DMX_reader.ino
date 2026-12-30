#include <esp_dmx.h>

#define DMX_VDCP174_NB_CHANNELS 16  // max is 192

const dmx_port_t DMX_PORT = DMX_NUM_1;
const int TX_PIN = 17;  // unused for the moment
const int RX_PIN = 16;  // connected to MAX3485 RO

// dmx data array of maxium possible size (only 193 channels in our cases (0 included ))
uint8_t dmxData[DMX_PACKET_SIZE];
unsigned long lastPrint = 0;

// Previous DMX value 
static uint8_t prev[DMX_VDCP174_NB_CHANNELS + 1] = { 0 };

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Serial.println("DMX Receiver Test Ready...");

  //config dmx
  dmx_config_t config = DMX_CONFIG_DEFAULT;
  dmx_driver_install(DMX_PORT, &config, nullptr, 0);
  dmx_set_pin(DMX_PORT, TX_PIN, RX_PIN, DMX_PIN_NO_CHANGE);
}

void loop() {
  // put your main code here, to run repeatedly:
  dmx_packet_t packet;
  // if packet is received then read the data for all ch/home/boris/Desktop/TrainController/tests/DMX_reader_latest_esp_toolchain/DMX_reader_latest_esp_toolchain.inoannels till DMX_VDCP174_NB_CHANNELS
  if (dmx_receive(DMX_PORT, &packet, pdMS_TO_TICKS(100))) {
    if (!packet.err) {
      dmx_read(DMX_PORT, dmxData, packet.size);
      for (int ch = 1; ch <= DMX_VDCP174_NB_CHANNELS; ch++) {
        if (dmxData[ch] != prev[ch]) {
          prev[ch] = dmxData[ch];
          Serial.printf("Ch %d -> %d\n", ch, dmxData[ch]);
        }
      }
      Serial.println();
    }
  }
}
