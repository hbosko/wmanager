#pragma once
#ifdef ENABLE_MQTT

  constexpr size_t MQTT_INFO_BUF_SIZE = JSON_SCRATCH_SIZE;

  extern bool       reconnectMqtt;
  extern uint32_t   lastReconnectMQTT;
  extern const char sTopicFormat[];

#endif