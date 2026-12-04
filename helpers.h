#pragma once

bool esp_reboot = false;

constexpr size_t JSON_SCRATCH_SIZE = 1280;
char json_scratch[JSON_SCRATCH_SIZE];

char clean_board_name[32] = "";

static inline void copy_cstr(char* dst, size_t dst_len, const char* src) {
  if (dst == nullptr || dst_len == 0) return;
  if (src == nullptr) { dst[0] = '\0'; return; }
  strncpy(dst, src, dst_len - 1);
  dst[dst_len - 1] = '\0';
}

static inline bool is_value_param(const AsyncWebParameter* p) {
  return p != nullptr && !p->isFile();
}

static inline void html_escape(const char* in, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  size_t o = 0;
  for (const char* p = in; p != nullptr && *p != '\0' && o + 7 < out_len; p++) {
    const char* rep = nullptr;
    switch (*p) {
      case '&':  rep = "&amp;";  break;
      case '<':  rep = "&lt;";   break;
      case '>':  rep = "&gt;";   break;
      case '"':  rep = "&quot;"; break;
      case '\'': rep = "&#39;";  break;
      default: break;
    }
    if (rep != nullptr) { const size_t n = strlen(rep); memcpy(out + o, rep, n); o += n; }
    else                { out[o++] = *p; }
  }
  out[o] = '\0';
}

struct BufPrint : Print {
  char*  buf;
  size_t cap;
  size_t len;
  bool   overflow;
  BufPrint(char* b, size_t c) : buf(b), cap(c), len(0), overflow(false) {}
  size_t write(uint8_t ch) override {
    if (buf == nullptr || len + 1 >= cap) { overflow = true; return 0; }
    buf[len++] = (char)ch;
    return 1;
  }
  size_t write(const uint8_t* data, size_t n) override {
    if (buf == nullptr) { overflow = true; return 0; }
    const size_t room = (cap > len + 1) ? (cap - 1 - len) : 0;
    if (n > room) { n = room; overflow = true; }
    memcpy(buf + len, data, n);
    len += n;
    return n;
  }
};

// ---------------------------------------------------------------------------
// JsonOut - streaming JSON writer.
//
// ArduinoJson 7 allocates every key copied from F() and every String value on
// the heap, one malloc each, and frees them all again when the document dies.
// For a status document that is built every 30 s that is ~70 small allocations
// per call: exactly the pattern that fragments the heap of an ESP8266 over a
// few days. This writer allocates nothing; it formats straight into the Print
// (an AsyncResponseStream, a UDP packet or a BufPrint).
//
// Keys are flash strings (F("key")), values are RAM strings/numbers. Nesting is
// limited to JSON_OUT_DEPTH levels.
//   JsonOut j(out);
//   j.obj();                         // {
//   j.s(F("name"), "x");             //   "name":"x"
//   j.obj(F("udp")); j.u(F("port"), 4211); j.end();
//   j.end();                         // }
// ---------------------------------------------------------------------------
class JsonOut {
 public:
  static constexpr uint8_t JSON_OUT_DEPTH = 6;
  typedef const __FlashStringHelper* Key;

  explicit JsonOut(Print& o) : _o(o) {}

  void obj(Key k = nullptr) { lead(k); _o.write((uint8_t)'{'); push('}'); }
  void arr(Key k = nullptr) { lead(k); _o.write((uint8_t)'['); push(']'); }
  void end() {
    if (_depth == 0) return;
    _o.write((uint8_t)_close[_depth - 1]);
    _depth--;
  }

  void s(Key k, const char* v) {
    lead(k);
    quoted(v);
  }
  void i(Key k, long v)           { lead(k); _o.print(v); }
  void u(Key k, unsigned long v)  { lead(k); _o.print(v); }
  void b(Key k, bool v)           { lead(k); _o.print(v ? F("true") : F("false")); }
  void f(Key k, float v, uint8_t digits = 2) { lead(k); _o.print(v, digits); }

 private:
  Print&  _o;
  uint8_t _depth = 0;
  char    _close[JSON_OUT_DEPTH];
  bool    _comma[JSON_OUT_DEPTH + 1] = {};

  void push(char c) {
    if (_depth < JSON_OUT_DEPTH) _close[_depth] = c;
    _depth++;
    if (_depth <= JSON_OUT_DEPTH) _comma[_depth] = false;
  }
  void lead(Key k) {
    if (_depth <= JSON_OUT_DEPTH && _comma[_depth]) _o.write((uint8_t)',');
    if (_depth <= JSON_OUT_DEPTH) _comma[_depth] = true;
    if (k != nullptr) {
      _o.write((uint8_t)'"');
      _o.print(k);
      _o.write((uint8_t)'"');
      _o.write((uint8_t)':');
    }
  }
  void quoted(const char* v) {
    _o.write((uint8_t)'"');
    if (v != nullptr) {
      const char* run = v;
      for (const char* p = v;; p++) {
        const uint8_t c = (uint8_t)*p;
        const bool special = (c == '"' || c == '\\' || c < 0x20);
        if (special || c == 0) {
          if (p > run) _o.write((const uint8_t*)run, (size_t)(p - run));
          if (c == 0) break;
          if (c == '"' || c == '\\') { _o.write((uint8_t)'\\'); _o.write(c); }
          else { char e[7]; snprintf(e, sizeof(e), "\\u%04x", (unsigned)c); _o.write((const uint8_t*)e, 6); }
          run = p + 1;
        }
      }
    }
    _o.write((uint8_t)'"');
  }
};

// ---------------------------------------------------------------------------
// Crash-safe file replace. Writing a config with LittleFS.open(path, "w")
// truncates it first: a reset or a brown-out while the new content is being
// written leaves a half file (wifi.json -> the board falls back to the AP
// portal, esp.json -> defaults). The content goes to "<path>.tmp" instead and is
// renamed over the target only once it is complete.
// ---------------------------------------------------------------------------
constexpr char TMP_SUFFIX[] = ".tmp";

static inline bool fs_tmp_path(const char* path, char* out, size_t out_len) {
  const int n = snprintf(out, out_len, "%s%s", path, TMP_SUFFIX);
  return n > 0 && (size_t)n < out_len;
}

static inline bool fs_commit(const char* tmp, const char* path) {
  if (LittleFS.rename(tmp, path)) return true;
  LittleFS.remove(path);
  if (LittleFS.rename(tmp, path)) return true;
  LittleFS.remove(tmp);
  return false;
}

static inline void ip_to_cstr(const IPAddress& ip, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  snprintf(out, out_len, "%u.%u.%u.%u",
           (unsigned)ip[0], (unsigned)ip[1], (unsigned)ip[2], (unsigned)ip[3]);
}

#if defined(ESP32)
const char* getResetReason_esp32() {
  switch (esp_reset_reason()) {
    case ESP_RST_UNKNOWN:   return "Unknown";
    case ESP_RST_POWERON:   return "Power_on";
    case ESP_RST_EXT:       return "External";
    case ESP_RST_SW:        return "esp_restart()";
    case ESP_RST_PANIC:     return "Crash/Panic";
    case ESP_RST_INT_WDT:   return "Interrupt Watchdog";
    case ESP_RST_TASK_WDT:  return "Task Watchdog";
    case ESP_RST_WDT:       return "RST_WDT";
    case ESP_RST_DEEPSLEEP: return "Deep Sleep";
    case ESP_RST_BROWNOUT:  return "Brownout reset";
    case ESP_RST_SDIO:      return "Reset SDIO";
    default:                return "Undefined";
  }
}
#endif

// RSSI -> 0..100 %, clamped.
int8_t getRSSIasQuality(int8_t rssi) {
  int q = 2 * ((int)rssi + 100);
  if (q > 100) q = 100;
  if (q < 0)   q = 0;
  return (int8_t)q;
}

float formatBytesToFloat(size_t bytes) {
  if (bytes < 1024UL)            return (float)bytes;
  if (bytes < (1024UL * 1024UL)) return (float)(bytes / 1024.0);
  return (float)(bytes / 1024.0 / 1024.0);
}

void formatBytesToString(size_t bytes, char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  if (bytes < 1024UL) {
    snprintf(out, out_len, "%lu B", (unsigned long)bytes);
  } else if (bytes < (1024UL * 1024UL)) {
    snprintf(out, out_len, "%.2f KB", bytes / 1024.0);
  } else if (bytes < (1024UL * 1024UL * 1024UL)) {
    snprintf(out, out_len, "%.2f MB", bytes / 1024.0 / 1024.0);
  } else {
    snprintf(out, out_len, "%.2f GB", bytes / 1024.0 / 1024.0 / 1024.0);
  }
}

// "0000-00:00:00" (days-hours:minutes:seconds)
void getUptime(char* out, size_t out_len) {
  if (out == nullptr || out_len == 0) return;
  unsigned long total_seconds = millis() / 1000UL;

  const unsigned long days  = total_seconds / 86400UL;
  total_seconds %= 86400UL;
  const unsigned long hours = total_seconds / 3600UL;
  total_seconds %= 3600UL;
  const unsigned long mins  = total_seconds / 60UL;
  const unsigned long secs  = total_seconds % 60UL;

  snprintf(out, out_len, "%04lu-%02lu:%02lu:%02lu", days, hours, mins, secs);
}

void deleteFile(const char* path) {
  if (path != nullptr) LittleFS.remove(path);
}

// Board name without the "_GENERIC" tail, without building a String.
void initCleanBoardName() {
  copy_cstr(clean_board_name, sizeof(clean_board_name), ARDUINO_BOARD);
  char* cut = strstr(clean_board_name, "_GENERIC");
  if (cut != nullptr) *cut = '\0';
  size_t n = strlen(clean_board_name);
  while (n > 0 && clean_board_name[n - 1] == ' ') clean_board_name[--n] = '\0';
}


#ifndef ARDUINO_BOARD
  #if defined(ESP8266)
    #define ARDUINO_BOARD "ESP8266_GENERIC"
  #else
    #define ARDUINO_BOARD "ESP32"
  #endif
#endif
