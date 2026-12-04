
constexpr char default_type[]    = "WMANAGER";
constexpr char default_subtype[] = "wmanager";

constexpr char custom_types[][8]     = { "Smart", "Dumb" };
constexpr char custom_sub_types[][8] = { "yes", "No", "etc" };

constexpr size_t CUSTOM_TYPES_size     = ARRAY_SIZE(custom_types);
constexpr size_t CUSTOM_SUB_TYPES_size = ARRAY_SIZE(custom_sub_types);

constexpr ModuleDefinition SEZNAM_MODULOV[] = {
  { 0,  default_type, default_subtype },
  { 99, "CUSTOM", "CUSTOM" }
};
constexpr size_t STEVILO_MODULOV = ARRAY_SIZE(SEZNAM_MODULOV);

const ModuleDefinition* poisci_modul(uint8_t iskana_id) {
  for (size_t i = 0; i < STEVILO_MODULOV; i++) {
    if (SEZNAM_MODULOV[i].id == iskana_id) return &SEZNAM_MODULOV[i];
  }
  return nullptr;
}

const char* MODULE_TYPE(uint8_t id) {
  if (id == 0)  return default_type;
  if (id == 99) return (custom_type[0] != '\0') ? custom_type : (const char*)"CUSTOM";
  if (id >= 1 && id <= CUSTOM_TYPES_size) return custom_types[id - 1];
  const ModuleDefinition* m = poisci_modul(id);
  return (m != nullptr) ? m->type : "Unknown";
}

const char* MODULE_sub_TYPE(uint8_t id) {
  if (id == 0)  return default_subtype;
  if (id == 99) return (custom_sub_type[0] != '\0') ? custom_sub_type : (const char*)"CUSTOM";
  if (id >= 1 && id <= CUSTOM_SUB_TYPES_size) return custom_sub_types[id - 1];
  const ModuleDefinition* m = poisci_modul(id);
  return (m != nullptr) ? m->sub_type : "Unknown";
}


void brd_json(Print& output) {
  JsonDocument doc;
  JsonObject doc_type    = doc[F("TYPE")].to<JsonObject>();
  JsonObject doc_subtype = doc[F("SUB_TYPE")].to<JsonObject>();

  char key[8];
  for (size_t i = 0; i < STEVILO_MODULOV; i++) {
    itoa(SEZNAM_MODULOV[i].id, key, 10);
    doc_type[key]    = SEZNAM_MODULOV[i].type;
    doc_subtype[key] = SEZNAM_MODULOV[i].sub_type;
  }
  for (size_t i = 0; i < CUSTOM_TYPES_size; i++) {
    itoa((int)(i + 1), key, 10);
    doc_type[key] = custom_types[i];
  }
  for (size_t i = 0; i < CUSTOM_SUB_TYPES_size; i++) {
    itoa((int)(i + 1), key, 10);
    doc_subtype[key] = custom_sub_types[i];
  }

  serializeJson(doc, output);
}


void init_MODULE_pins() {
  DEBUG_PRINTLN(F("Init GPIO pins.."));

  if (SDA_pin >= 0 && SCL_pin >= 0) {
    MODULE_I2C = 1;
    DEBUG_PRINTF_P("I2C SDA %d SCL %d\n", SDA_pin, SCL_pin);
    Wire.begin(SDA_pin, SCL_pin);
  } else {
    MODULE_I2C = 0;
    DEBUG_PRINTLN(F("I2C disabled (SDA/SCL = -1)"));
  }

}


void init_esp_settings() {
  if (!LittleFS.exists(esp_settings_path)) {
    serialize_esp_settings_to_path(esp_settings_path);
  } else {
    read_esp_settings(esp_settings_path);
  }
  init_MODULE_pins();
}


static bool apply_esp_settings_json(JsonDocument& json) {
  conf_type     = json[F("type")][F("type")]     | conf_type;
  conf_sub_type = json[F("type")][F("sub_type")] | conf_sub_type;

  const char* c_type_str = json[F("custom")][F("c_type")] | static_cast<const char*>(nullptr);
  if (c_type_str != nullptr) copy_cstr(custom_type, sizeof(custom_type), c_type_str);

  const char* c_sub_str = json[F("custom")][F("c_sub_type")] | static_cast<const char*>(nullptr);
  if (c_sub_str != nullptr) copy_cstr(custom_sub_type, sizeof(custom_sub_type), c_sub_str);

  JsonObject pinz = json[F("pin")];
  if (!pinz.isNull()) {
    Dallass_pin = pinz[F("dallas")] | Dallass_pin;
    SDA_pin     = pinz[F("sda")]    | SDA_pin;
    SCL_pin     = pinz[F("scl")]    | SCL_pin;
  }
  return true;
}


void handle_esp_settings_save(AsyncWebServerRequest* request) {
  bool dynamic_redirect = false;

  const int params = request->params();
  for (int i = 0; i < params; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    if (!is_value_param(p)) continue;

    const char* name  = p->name().c_str();
    const char* value = p->value().c_str();

    if (strcmp(name, "save") == 0) {
      JsonDocument json;
      const DeserializationError error = deserializeJson(json, value);
      if (error) {
        DEBUG_PRINTF_P("settings JSON error: %s\n", error.c_str());
        continue;
      }
      apply_esp_settings_json(json);

      serialize_esp_settings_to_path(esp_settings_path);
      notifyClients(notify_evt, "esp settings saved!");

      esp_reboot       = true;
      dynamic_redirect = true;
    }
    else if (strcmp(name, "default") == 0) {
      if (strcmp(value, "yes") == 0) {
        LittleFS.remove(esp_settings_path);
        dynamic_redirect = true;
        esp_reboot       = true;
      }
    }
  }

  if (dynamic_redirect) {
    request->redirect("/");
  } else {
    request->send(400, F("text/plain"), F("Bad Request"));
  }
}


size_t serialize_esp_settings(Print& output) {
  JsonDocument doc;

  doc[F("type")][F("type")]         = conf_type;
  doc[F("type")][F("sub_type")]     = conf_sub_type;

  doc[F("custom")][F("c_type")]     = custom_type;
  doc[F("custom")][F("c_sub_type")] = custom_sub_type;

  JsonObject pinz = doc[F("pin")].to<JsonObject>();
  pinz[F("dallas")] = Dallass_pin;
  pinz[F("scl")]    = SCL_pin;
  pinz[F("sda")]    = SDA_pin;

  #ifdef ENABLE_UDP
    JsonObject u = doc[F("udp")].to<JsonObject>();
    u[F("mode")] = Udp_mode;
    u[F("port")] = udpPort;
  #endif

  return serializeJson(doc, output);
}

void serialize_esp_settings_to_path(const char* path) {
  char tmp[24];
  if (!fs_tmp_path(path, tmp, sizeof(tmp))) return;

  File file = LittleFS.open(tmp, "w");
  if (!file) {
    DEBUG_PRINTLN(F("esp.json open for write failed"));
    return;
  }
  const size_t written = serialize_esp_settings(file);
  file.close();

  if (written == 0 || !fs_commit(tmp, path)) {
    DEBUG_PRINTLN(F("esp.json write failed, old file kept"));
    LittleFS.remove(tmp);
  }
}

void write_esp_settings(const char* path) {
  serialize_esp_settings_to_path(path);
  notifyClients(notify_evt, "brd settings saved!");
  esp_reboot = true;
}

void read_esp_settings(const char* path) {
  if (!LittleFS.exists(path)) {
    DEBUG_PRINTLN(F("esp.json missing, defaults"));
    return;
  }

  File file = LittleFS.open(path, "r");
  if (!file) {
    DEBUG_PRINTLN(F("esp.json open failed"));
    return;
  }

  JsonDocument doc;
  const DeserializationError error = deserializeJson(doc, file);
  file.close();

  if (error) {
    DEBUG_PRINTF_P("esp.json parse error: %s\n", error.c_str());
    return;
  }

  apply_esp_settings_json(doc);
}
