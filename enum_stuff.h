#pragma once

enum ConnIdx : uint8_t {
  CONN_WIFI = 0,
  CONN_MQTT,
  CONN_MDNS,
  CONN_UDP,
  CONN_COUNT
};

enum SvcIdx : uint8_t {
  SVC_WS = 0,
  SVC_MDNS,
  SVC_OTA,
  SVC_HTTP,
  SVC_COUNT
};

enum ModIdx : uint8_t {
  MOD_I2C = 0,
  MOD_SPI,
  MOD_DISPLAY,
  MOD_ONEWIRE,
  MOD_COUNT
};


struct ModuleDefinition {
  uint8_t     id;
  const char* type;
  const char* sub_type;
};

uint8_t conn_state[CONN_COUNT] = { 0 };
uint8_t svc_state[SVC_COUNT]   = { 0 };
uint8_t mod_state[MOD_COUNT]   = { 0 };

// Keep the old names working without extra storage.
#define WIFI_connected   (conn_state[CONN_WIFI])
#define MQTT_connected   (conn_state[CONN_MQTT])
#define MDNS_connected   (conn_state[CONN_MDNS])

#define WS_enabled       (svc_state[SVC_WS])
#define MDNS_enabled     (svc_state[SVC_MDNS])
#define OTA_enabled      (svc_state[SVC_OTA])
#define HTTP_enabled     (svc_state[SVC_HTTP])

#define MODULE_I2C       (mod_state[MOD_I2C])
#define MODULE_SPI       (mod_state[MOD_SPI])
#define MODULE_Display   (mod_state[MOD_DISPLAY])
#define MODULE_OneWire   (mod_state[MOD_ONEWIRE])

enum SensorBit : uint8_t {
  SENS_ADS1115 = 0,
  SENS_DS18B20,
  SENS_BMP280,
  SENS_BME280,
  SENS_BH1750,
  SENS_AHT20,
  SENS_XDB401,
  SENS_INA226,
  SENS_INA226_A,
  SENS_INA226_B,
  SENS_INA226_C
};
uint16_t sensor_modules = 0;

static inline bool sensor_present(SensorBit b)      { return (sensor_modules & (1u << b)) != 0; }
static inline void sensor_set(SensorBit b, bool on) { if (on) sensor_modules |= (1u << b); else sensor_modules &= ~(1u << b); }
