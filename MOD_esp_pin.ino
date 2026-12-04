#ifdef ENABLE_BLINK

void init_ESP_PIN() {
  for (uint8_t i = 0; i < ESP_pin_size; i++) {
    pinMode(ESP_pin[i], OUTPUT);
    digitalWrite(ESP_pin[i], LOW);
  }
}

static inline void ESP_pin_static(uint8_t pin, uint8_t st) {
  if (pin >= ESP_pin_size) return;
  digitalWrite(ESP_pin[pin], st ? HIGH : LOW);
}

void wifiConnectingLedStatus() {
  if (apActive) {
    esp_blink_mode(ESP_led, blink_AP_ACTIVE);
    return;
  }
  if (esp_LED_mode[ESP_led] == blink_MSG) return;

  switch (WiFi.status()) {
    case WL_CONNECTED:    esp_blink_mode(ESP_led, blink_STANDBY);    break;
    case WL_DISCONNECTED: esp_blink_mode(ESP_led, blink_DISCONECTED); break;
    default: break;
  }
}

void esp_blink_mode(uint8_t pin, uint8_t mode) {
  if (pin >= ESP_pin_size) return;
  if (esp_LED_mode[pin] == mode) return;

  esp_LED_mode[pin]     = mode;
  esp_LED_counting[pin] = 0;
  esp_LED_isPause[pin]  = false;
  esp_LED_pauseLatched[pin] = false;
  esp_LED_pm[pin]       = millis(); 

  if (mode == blink_OFF)      ESP_pin_static(pin, LOW);
  else if (mode == blink_ON)  ESP_pin_static(pin, HIGH);
}

void ESP_Blink_Engine(uint8_t fpin, unsigned int OnTime, unsigned int OffTime, bool isPause) {
  if (fpin >= ESP_pin_size) return;
  const unsigned long now = millis();

  const unsigned long interval = esp_LED_state[fpin] ? OnTime : OffTime;
  if (now - esp_LED_pm[fpin] < interval) return;

  esp_LED_pm[fpin]    = now;
  esp_LED_state[fpin] = esp_LED_state[fpin] ? LOW : HIGH;
  esp_LED_counting[fpin]++;

  if (!isPause) {
    esp_LED_pauseLatched[fpin] = false;
    ESP_pin_static(fpin, esp_LED_state[fpin]);
  } else {
    esp_LED_pauseLatched[fpin] = true;
    ESP_pin_static(fpin, LOW);
  }
}

void run_ESP_Blink() {
  for (uint8_t pin = 0; pin < ESP_pin_size; pin++) {
    if (esp_LED_isPause[pin]) continue;

    switch (esp_LED_mode[pin]) {
      case blink_STANDBY:

        ESP_Blink_Engine(pin, TEN_SECOND, 50, false);
        break;

      case blink_MSG:   // 3 quick flashes, then off
        ESP_Blink_Engine(pin, 50, 50, false);
        if (esp_LED_counting[pin] >= 6) {
          esp_LED_counting[pin] = 0;
          esp_LED_mode[pin]     = blink_OFF;
          ESP_pin_static(pin, LOW);
        }
        break;

      case blink_AP_ACTIVE: // fast, then slow
        if (esp_LED_counting[pin] < 6) ESP_Blink_Engine(pin, QTR_SECOND, QTR_SECOND, false);
        else                           ESP_Blink_Engine(pin, ONE_SECOND, ONE_SECOND, true);
        if (esp_LED_counting[pin] >= 10) esp_LED_counting[pin] = 0;
        break;

      case blink_OPEN:   ESP_Blink_Engine(pin, TWO_SECOND, QTR_SECOND, false); break;
      case blink_CLOSE:  ESP_Blink_Engine(pin, QTR_SECOND, TWO_SECOND, false); break;
      case blink_RUNNING: ESP_Blink_Engine(pin, HALF_SECOND, HALF_SECOND, false); break;

      case blink_WARNING:
        if (esp_LED_counting[pin] <= 5) ESP_Blink_Engine(pin, ONE_SECOND, QTR_SECOND, false);
        else                            ESP_Blink_Engine(pin, ONE_SECOND, ONE_SECOND, true);
        if (esp_LED_counting[pin] >= 16) esp_LED_counting[pin] = 0;
        break;

      case blink_CRITICAL:
        if (esp_LED_counting[pin] <= 5) ESP_Blink_Engine(pin, HALF_SECOND, HALF_SECOND, false);
        else                            ESP_Blink_Engine(pin, ONE_SECOND, ONE_SECOND, true);
        if (esp_LED_counting[pin] >= 20) esp_LED_counting[pin] = 0;
        break;

      case blink_ERROR:
        if (esp_LED_counting[pin] <= 5) ESP_Blink_Engine(pin, ONE_SECOND, ONE_SECOND, false);
        else                            ESP_Blink_Engine(pin, 100, HALF_SECOND, false);
        if (esp_LED_counting[pin] >= 40) esp_LED_counting[pin] = 0;
        break;

      case blink_DISCONECTED:
        if (esp_LED_counting[pin] <= 5) ESP_Blink_Engine(pin, ONE_SECOND, 100, false);
        else if (esp_LED_counting[pin] < 25) ESP_Blink_Engine(pin, 100, 100, false);
        else                            ESP_Blink_Engine(pin, TWO_SECOND, TWO_SECOND, true);
        if (esp_LED_counting[pin] >= 30) esp_LED_counting[pin] = 0;
        break;

      default:
        break;
    }
  }
}

#endif
