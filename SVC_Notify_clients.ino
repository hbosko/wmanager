
void notifyClients(const char* topic, const char* msg) {
  #ifdef ENABLE_webSockets
    if (topic == nullptr || msg == nullptr) return;
    if (ws.count() == 0) return;

    char frame[1256];
    const int n = snprintf(frame, sizeof(frame), "%s\n%s", topic, msg);
    if (n <= 0) return;
    ws.textAll(frame, (n < (int)sizeof(frame)) ? (size_t)n : sizeof(frame) - 1);
  #else
    (void)topic;
    (void)msg;
  #endif
}
