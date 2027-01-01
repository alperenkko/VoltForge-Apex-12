#pragma once

#include <Arduino.h>
#include "config.h"

// ------------------------------------------------------------------
// Tiny text protocol over Serial1
//
//   VF,<TYPE>,<f1>,<f2>,...*XX\n
//
// XX = XOR of every character between "VF," and "*", in uppercase hex.
// Types:
//   TEL  VCU -> display : seq,speed,volt,current,soc,tBat,tMotor,tCtrl,lean,gear,brake,light,alarm,faults
//   CMD  display -> VCU : gear,light,alarm,buzzer
//   AUTH display -> VCU : uidHex,alarm
//   HB   both ways      : counter
// ------------------------------------------------------------------

static String vfBuild(const String& type, const String& payload) {
  String core = type + "," + payload;
  uint8_t x = 0;
  for (uint16_t i = 0; i < core.length(); i++) x ^= (uint8_t)core[i];
  char chk[4];
  snprintf(chk, sizeof(chk), "%02X", x);
  return String("VF,") + core + "*" + String(chk) + "\n";
}

struct VFFrame {
  String type;
  String fields[20];
  uint8_t count = 0;
};

static bool vfParse(const String& line, VFFrame& out) {
  out.count = 0;
  if (!line.startsWith("VF,")) return false;

  int star = line.indexOf('*');
  if (star < 3) return false;

  String core = line.substring(3, star);
  String chk = line.substring(star + 1);
  chk.trim();
  if (chk.length() != 2) return false;

  uint8_t given = (uint8_t)strtoul(chk.c_str(), nullptr, 16);
  uint8_t calc = 0;
  for (uint16_t i = 0; i < core.length(); i++) calc ^= (uint8_t)core[i];
  if (given != calc) return false;  // corrupted frame, drop it

  int comma = core.indexOf(',');
  if (comma < 0) {
    out.type = core;
    return true;
  }

  out.type = core.substring(0, comma);
  String rest = core.substring(comma + 1);
  int start = 0;
  while (start <= (int)rest.length() && out.count < 20) {
    int next = rest.indexOf(',', start);
    if (next < 0) {
      out.fields[out.count++] = rest.substring(start);
      break;
    }
    out.fields[out.count++] = rest.substring(start, next);
    start = next + 1;
  }
  return true;
}

static float vfF(const VFFrame& f, uint8_t i) {
  return (i < f.count) ? f.fields[i].toFloat() : 0.0f;
}

class VFLink {
 public:
  VFLink(HardwareSerial& s) : serial(s) {}

  void begin() {
    serial.begin(LINK_BAUD, SERIAL_8N1, LINK_RX_PIN, LINK_TX_PIN);
  }

  void send(const String& type, const String& payload) {
    serial.print(vfBuild(type, payload));
  }

  // Returns true once per complete, checksum-valid frame.
  bool read(VFFrame& frame) {
    while (serial.available()) {
      char c = (char)serial.read();
      if (c == '\n') {
        String line = buffer;
        buffer = "";
        line.trim();
        if (line.length()) return vfParse(line, frame);
      } else if (buffer.length() < 180) {
        buffer += c;
      }
    }
    return false;
  }

 private:
  HardwareSerial& serial;
  String buffer;
};

// ---------------- Telemetry payload --------------------------------
struct Telemetry {
  uint32_t seq = 0;
  float speed = 0;       // km/h
  float volt = 0;        // pack volts
  float current = 0;     // A, positive = discharge
  float soc = 0;         // %
  float tBat = 0;
  float tMotor = 0;
  float tCtrl = 0;
  float lean = 0;        // degrees
  uint8_t gear = 1;
  uint8_t brake = 0;     // physical brake switch
  uint8_t light = 1;
  uint8_t alarm = 0;
  uint16_t faults = 0;
};

static void decodeTelemetry(const VFFrame& f, Telemetry& t) {
  t.seq     = (uint32_t)vfF(f, 0);
  t.speed   = vfF(f, 1);
  t.volt    = vfF(f, 2);
  t.current = vfF(f, 3);
  t.soc     = vfF(f, 4);
  t.tBat    = vfF(f, 5);
  t.tMotor  = vfF(f, 6);
  t.tCtrl   = vfF(f, 7);
  t.lean    = vfF(f, 8);
  t.gear    = (uint8_t)vfF(f, 9);
  t.brake   = (uint8_t)vfF(f, 10);
  t.light   = (uint8_t)vfF(f, 11);
  t.alarm   = (uint8_t)vfF(f, 12);
  t.faults  = (uint16_t)vfF(f, 13);
}

static String encodeTelemetry(const Telemetry& t) {
  return String(t.seq) + "," + String(t.speed, 1) + "," + String(t.volt, 1) + ","
       + String(t.current, 1) + "," + String(t.soc, 0) + "," + String(t.tBat, 0) + ","
       + String(t.tMotor, 0) + "," + String(t.tCtrl, 0) + "," + String(t.lean, 1) + ","
       + String(t.gear) + "," + String(t.brake) + "," + String(t.light) + ","
       + String(t.alarm) + "," + String(t.faults);
}
