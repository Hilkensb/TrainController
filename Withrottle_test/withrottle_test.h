#ifndef LAYOUT_CONFIG_H
#define LAYOUT_CONFIG_H

// ================= NETWORK & SERVER =================
#define WIFI_SSID       "Home"
#define WIFI_PASS       "YOUR_WIFI_PASSWORD"
#define WT_HOST         "192.168.1.44"  // IP of the JMRI / DCC-EX server
#define WT_PORT         12090           // JMRI: 12090 | DCC-EX: 2560

// ================= LOCOMOTIVES ======================
struct Loco {
  const char* name;
  const char* addr;  // "S3" = short addr 3, "L1234" = long addr 1234
};

Loco locos[] = {
  { "BR103", "S3" },
  { "BR212", "S4" },
  { "BR80005", "S5" },
  { "BRV200", "S6" },
  { "68001", "S7" },
  { "BR211", "S8" },
  { "BR50058", "S9" },
  { "BR051 628", "S10" },
  { "BR218", "S11" },
};

// ================= TURNOUTS =========================
const char* turnouts[] = {
  "DT0", "DT1", "DT2", "DT3", "DT4", "DT5", "DT6", "DT7", "DT8",
  "DT16", "DT17", "DT18", "DT20", "DT21", "DT22", "DT23", "DT24", "DT25",
  "DT27", "DT28", "DT29", "DT30", "DT31", "DT32", "DT33", "DT34"
};

// ================= COUNTS ===========================
#define MAX_PER_CONN 6 // this a constraint  because of the library withrottle protocol for ESP.
#define NUM_LOCOS ((int)(sizeof(locos) / sizeof(locos[0])))
#define NUM_TURNOUTS ((int)(sizeof(turnouts) / sizeof(turnouts[0])))
// this defines how many clients needs to connect according to MAX_PER_CONN
// Need to understand why it is limited to 6 (plain tcp socket impmmentatino without lib would support more)
#define NUM_WT_CONNS ((NUM_LOCOS + MAX_PER_CONN - 1) / MAX_PER_CONN)

#endif