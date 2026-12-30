#include <WiFi.h>
#include <WiThrottleProtocol.h>
#include "withrottle_test.h"

WiFiClient         TcpClient[NUM_WT_CONNS];
WiThrottleProtocol wt[NUM_WT_CONNS];

// there is some addition loco index , this is not mandatory but since test is via serail , it allows to test locos individually
int activeLoco    = 0;  // index in locos[] (0..NUM_LOCOS-1)
int activeTurnout = 0;  // index in turnouts[] (0..NUM_TURNOUTS-1)


// can be an empty class but has to be created and instancied even empty because NULL raises error
class MyDelegate : public WiThrottleProtocolDelegate {
  void receivedVersion(String version) override {
    Serial.println("Server WiThrottle v" + version);
  }
  void receivedRosterEntry(int idx, String name, int addr, char len) override {
    Serial.printf("  Roster[%d]: %s (%c%d)\n", idx, name.c_str(), len, addr);
  }
  void receivedTurnoutEntry(int idx, String sysName, String userName, int state) override {
    Serial.printf("  Turnout[%d]: %s (%s) state=%d\n", idx, sysName.c_str(), userName.c_str(), state);
  }
};
MyDelegate myDelegate;
WiThrottleProtocolDelegate emptyDelegate; // used on extra connections so roster only prints once

void connectWiThrottle(int i) {
  Serial.printf("Connecting WiThrottle[%d] to %s:%d ...\n", i, WT_HOST, WT_PORT);
  if (!TcpClient[i].connect(WT_HOST, WT_PORT)) {
    Serial.printf("!! WiThrottle[%d] TCP connection failed\n", i);
    return;
  }
  wt[i].connect(&TcpClient[i]);
  wt[i].setDeviceName("ESP32 Test " + String(i + 1));
  wt[i].setDeviceID("ESP32DMX" + String(i + 1));
  wt[i].requireHeartbeat(true);

  // Assign this connection's slice of locos (up to MAX_PER_CONN per connection)
  for (int idx = 0; idx < NUM_LOCOS; idx++) {
    if (idx / MAX_PER_CONN == i) {
      char slot = '0' + (idx % MAX_PER_CONN);
      wt[i].addLocomotive(slot, locos[idx].addr);
    }
  }
  Serial.printf("WiThrottle[%d] connected!\n", i);
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
    for (int i = 0; i < NUM_WT_CONNS; i++) {
    wt[i].setDelegate(i == 0 ? (WiThrottleProtocolDelegate*)&myDelegate : &emptyDelegate);
    wt[i].setLogStream(&Serial);
    wt[i].setLogLevel(0);  // 0 = off, 1 = basic, 2 = verbose
  }


  Serial.printf("Connecting to WiFi %s ", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  //disable sleep
  WiFi.setSleep(false);
  //connect to AP
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }

  Serial.printf("\nWiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
  //wait for init wifi to be prorpely done and connect with IP stack updated.
  delay(500);

  for (int i = 0; i < NUM_WT_CONNS; i++) {
    connectWiThrottle(i);
  }
  
  Serial.printf("\nReady (%d locos across %d connection(s), %d turnouts)\n",
                NUM_LOCOS, NUM_WT_CONNS, NUM_TURNOUTS);
  Serial.println("Commands :");
  Serial.println("  loco 8 -> select loco index 8");
  Serial.println("  s 40   -> speed 40 (0..126) | e -> emergency stop");
  Serial.println("  f / r  -> forward / reverse | l -> toggle headlights (F0)");
  Serial.println("  t / c  -> turnout Throw / Close (or 't 5' for turnouts[5])");
}



void loop() {
  // put your main code here, to run repeatedly:

for (int i = 0; i < NUM_WT_CONNS; i++) {
    if (!TcpClient[i].connected()) {
      delay(2000);
      connectWiThrottle(i);
      return;
    }
    wt[i].check();  // handles incoming messages & heartbeat automatically
  }
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    Serial.println("> " + line);

// there is some addition loco index , this is not mandatory but since test is via serail , it allows to test locos individually
    int  c    = activeLoco / MAX_PER_CONN;
    char slot = '0' + (activeLoco % MAX_PER_CONN);

    if (line.startsWith("loco ")) {
      String arg = line.substring(5);
      arg.trim();
      int idx = -1;

      for (int i = 0; i < NUM_LOCOS; i++) {
        if (arg.equalsIgnoreCase(locos[i].addr)) {
          idx = i;
          break;
        }
      }

      if (idx != -1) {
        activeLoco = idx;
        Serial.printf("  -> Active loco: [%d] %s (%s) [conn %d, slot %c]\n",
                      idx, locos[idx].name, locos[idx].addr,
                      idx / MAX_PER_CONN, '0' + (idx % MAX_PER_CONN));
      } else {
        Serial.println("  -> Loco address not found");
      }
    } else if (line.startsWith("s ")) {
      int spd = constrain(line.substring(2).toInt(), 0, 126);
      wt[c].setSpeed(slot, spd);
      Serial.printf("  -> %s speed = %d\n", locos[activeLoco].name, spd);
    } else if (line == "e") {
      wt[c].emergencyStop(slot);
      Serial.printf("  -> %s Emergency STOP\n", locos[activeLoco].name);
    } else if (line == "f") {
      wt[c].setDirection(slot, Forward);
      Serial.printf("  -> %s Direction: Forward\n", locos[activeLoco].name);
    } else if (line == "r") {
      wt[c].setDirection(slot, Reverse);
      Serial.printf("  -> %s Direction: Reverse\n", locos[activeLoco].name);
    } else if (line == "l") {
      wt[c].setFunction(slot, 0, true);
      wt[c].setFunction(slot, 0, false);
      Serial.printf("  -> %s Toggle headlights (F0)\n", locos[activeLoco].name);
    } else if (line == "t" || line.startsWith("t ")) {
      int idx = (line.length() > 2) ? line.substring(2).toInt() : activeTurnout;
      if (idx >= 0 && idx < NUM_TURNOUTS) {
        wt[0].setTurnout(turnouts[idx], TurnoutThrow);
        Serial.printf("  -> Turnout %s: Thrown\n", turnouts[idx]);
      }
    } else if (line == "c" || line.startsWith("c ")) {
      int idx = (line.length() > 2) ? line.substring(2).toInt() : activeTurnout;
      if (idx >= 0 && idx < NUM_TURNOUTS) {
        wt[0].setTurnout(turnouts[idx], TurnoutClose);
        Serial.printf("  -> Turnout %s: Closed\n", turnouts[idx]);
      }
    } else {
      Serial.println("  -> Unknown command");
    }
  }
}
