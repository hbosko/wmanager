#ifdef ENABLE_BLINK

constexpr uint8_t ESP_led     = 0;
constexpr uint8_t ESP_buzzer  = 1;


#ifndef ARRAY_SIZE
  #define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#endif

constexpr uint8_t ESP_pin[] = { LED_BUILTIN, 2 };
constexpr uint8_t ESP_pin_size = ARRAY_SIZE(ESP_pin);

constexpr char ESP_pin_name[ESP_pin_size][10] = { "ESP_led", "ESP_free" };

unsigned long esp_LED_pm[ESP_pin_size]           = {0};
uint8_t       esp_LED_state[ESP_pin_size]        = {0};
uint8_t       esp_LED_mode[ESP_pin_size]         = {0};
uint8_t       esp_LED_counting[ESP_pin_size]     = {0};
bool          esp_LED_isPause[ESP_pin_size]      = {false};

bool          esp_LED_pauseLatched[ESP_pin_size] = {false};

#endif
