#include <WiFi.h>
#include <WiThrottleProtocol.h>

const char* WIFI_SSID = "MyWiFi";
const char* WIFI_PASS = "MyPassword";
const char* WT_HOST = "192.168.1.50";  // IP of the JMRI / DCC-EX server
const uint16_t WT_PORT = 12090;        // JMRI: 12090 | DCC-EX: 2560

const char* LOCO_ADDR = "S3";      // "S3" = short addr 3, "L1234" = long addr 1234
const char* TURNOUT_NAME = "LT1";  // exact system name from JMRI Turnout Table

WiFiClient TcpClient;
WiThrottleProtocol wt;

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

void connectWiThrottle() {
  Serial.printf("Connecting to WiThrottle %s:%d ...\n", WT_HOST, WT_PORT);
  if (!TcpClient.connect(WT_HOST, WT_PORT)) {
    Serial.println("!! TCP connection failed");
    return;
  }
  wt.connect(&TcpClient);
  wt.setDeviceName("ESP32 Test");
  wt.setDeviceID("ESP32DMX");
  wt.requireHeartbeat(true);
  wt.addLocomotive('0', LOCO_ADDR);  //  multi-throttle ('0'..'5')
  Serial.println("Connected to WiThrottle!");
}

void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  wt.setDelegate(&myDelegate);
  wt.setLogStream(&Serial);
  wt.setLogLevel(0);  // 0 = off, 1 = basic, 2 = verbose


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

  connectWiThrottle();

  Serial.println("\nCommands :");
  Serial.println("  s 40  -> speed 40 (0..126)");
  Serial.println("  s 0   -> stop   | e -> emergency stop");
  Serial.println("  f / r -> forward / reverse");
  Serial.println("  l     -> toggle headlights (F0)");
  Serial.println("  t / c -> turnout Throw / Close");
}


void loop() {

if (!TcpClient.connected()) {
    delay(2000);
    connectWiThrottle();
    return;
  }

  // put your main code here, to run repeatedly:
  wt.check();  // handles incoming messages & heartbeat automatically

  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) return;
    Serial.println("> " + line);

    if (line.startsWith("s ")) {
      int spd = constrain(line.substring(2).toInt(), 0, 126);
      wt.setSpeed('0', spd);
      Serial.printf("  -> Speed set to %d\n", spd);
    } else if (line == "e") {
      wt.emergencyStop('0');
      Serial.println("  -> Emergency STOP");
    } else if (line == "f") {
      wt.setDirection('0', Forward);
      Serial.println("  -> Direction: Forward");
    } else if (line == "r") {
      wt.setDirection('0', Reverse);
      Serial.println("  -> Direction: Reverse");
    } else if (line == "l") {
      wt.setFunction('0', 0, true);
      wt.setFunction('0', 0, false);
      Serial.println("  -> Toggle headlights (F0)");
    } else if (line == "t") {
      wt.setTurnout(TURNOUT_NAME, TurnoutThrow);
      Serial.printf("  -> Turnout %s: Thrown\n", TURNOUT_NAME);
    } else if (line == "c") {
      wt.setTurnout(TURNOUT_NAME, TurnoutClose);
      Serial.printf("  -> Turnout %s: Closed\n", TURNOUT_NAME);
    } else {
      Serial.println("  -> Unknown command");
    }
  }
}
