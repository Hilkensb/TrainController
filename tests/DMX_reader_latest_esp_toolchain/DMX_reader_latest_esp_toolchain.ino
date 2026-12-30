/*
  ChannelMonitor - Monitor specific DMX channels with callbacks

  This example demonstrates how to monitor specific channels and
  trigger actions when they change. Perfect for controlling outputs
  based on DMX input.

  Features:
  - Monitor specific channels (1, 2, 3, 4, 5)
  - Callback function called when monitored channels change
  - Shows old and new values
  - Ideal foundation for ESP-NOW or other triggering

  Hardware:
  - XIAO ESP32-C6 (or other ESP32 board)
  - MAX485 or MAX3485 RS485 transceiver
  - DMX controller/transmitter

  Wiring (for XIAO ESP32-C6):
  - D7 (GPIO17) → MAX485 RO pin
  - D3 (GPIO21) → MAX485 DE & RE (tied together)
  - 3.3V → MAX485 VCC
  - GND → MAX485 GND
  - MAX485 A → DMX+ (XLR pin 3)
  - MAX485 B → DMX- (XLR pin 2)
  - GND → DMX GND (XLR pin 1)

  CRITICAL: DE and RE pins on MAX485 MUST be tied together!

  Created 2024
  By ESP_DMX512_Read Library/home/boris/Arduino/libraries/ESP32_DMX512_Read/src/ESP_DMX512_Read.cpp
*/

#include <ESP_DMX512_Read.h>

// Create DMX reader
// IMPORTANT: If using channel offset, allocate extra channels!
// Example: To read channels 1-5 with offset=1, use dmx(6)
ESP_DMX512_Read dmx(192);  // 20 DMX channels (no offset)

// Define which channels to monitor
uint16_t monitoredChannels[192] = {};
const uint8_t numMonitored = 5;

// Callback function - called when any monitored channel changes
void onChannelChange(uint16_t channel, uint8_t oldValue, uint8_t newValue) {
  Serial.print(">>> CHANGE DETECTED! Channel ");
  Serial.print(channel);
  Serial.print(": ");
  Serial.print(oldValue);
  Serial.print(" -> ");
  Serial.print(newValue);
  Serial.println();

  // *** ADD YOUR TRIGGER CODE HERE ***
  // This is where you would send ESP-NOW messages,
  // control LEDs, trigger relays, etc.

  // Example: Control built-in LED on channel 1
  if (channel == 2) {
    digitalWrite(2, newValue > 127 ? HIGH : LOW);
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Serial.println("\n=== ESP_DMX512_Read - ChannelMonitor Example ===\n");

  // Initialize built-in LED for demo
  pinMode(2, OUTPUT);

  // Initialize DMX
  if (dmx.begin()) {
    Serial.println("DMX initialized successfully!");
  } else {
    Serial.println("DMX initialization failed!");
    while (1) delay(100);
  }

  for(int i=0;i<192;i++){
    monitoredChannels[i] = i;
  }

  // OPTIONAL: Channel Offset for Misaligned Controllers
  // If your controller outputs on wrong channels:
  // 1. Change dmx(20) above to dmx(21) to allocate one extra channel
  // 2. Uncomment the line below:
  // dmx.setChannelOffset(1);  // Makes getChannel(1) read DMX Channel 2

  // Set which channels to monitor
  dmx.setMonitoredChannels(monitoredChannels, 192);

  // Register callback for channel changes
  dmx.onChannelChange(onChannelChange);

  // Print configuration
  Serial.print("Monitoring channels: ");
  for (uint8_t i = 0; i < numMonitored; i++) {
    Serial.print(monitoredChannels[i]);
    if (i < numMonitored - 1) Serial.print(", ");
  }
  Serial.println("\n");

  dmx.printStatus();
  Serial.println("\nWaiting for DMX signal...");
  Serial.println("Change monitored channels to see callbacks!\n");
}

void loop() {
  // MUST call update() to receive DMX data
  // Callbacks will be triggered automatically when channels change
  dmx.update();

  // Print status every 2 seconds
  /*
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint >= 2000) {
    lastPrint = millis();

    if (dmx.isConnected()) {
      Serial.print("[");
      Serial.print(dmx.getPacketCount());
      Serial.print(" packets] Monitored values: ");

      for (uint8_t i = 0; i < numMonitored; i++) {
        uint16_t ch = monitoredChannels[i];
        Serial.print("CH");
        Serial.print(ch);
        Serial.print("=");
        Serial.print(dmx.getChannel(ch));
        Serial.print(" ");
      }
      Serial.println();
    } else {
      Serial.println("No DMX signal - check wiring!");
    }
  }*/
}
