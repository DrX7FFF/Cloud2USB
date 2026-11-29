#include "nettest.h"
#include "card.h"
#include "storage.h"
#include <WiFi.h>

static WiFiServer servers[] = {WiFiServer(5001), WiFiServer(5002), WiFiServer(5003), WiFiServer(5004)};
static uint8_t buf[8192];
static const char *PATH = "/Cloud2USB/test.bin";

void startNetTest() { for (auto &s : servers) s.begin(); }

void handleNetTest() {
  for (int i = 0; i < 4; i++) {
    WiFiClient c = servers[i].accept();
    if (!c) continue;
    File f;
    if (i >= 2 && mode() != Mode::Network) { c.stop(); continue; }
    if (i == 2) f = CARD.open(PATH, FILE_WRITE);
    if (i == 3) f = CARD.open(PATH, FILE_READ);
    if (i == 0)
      for (uint32_t n = 0; n < 8 * 1048576 && c.connected();) n += c.write(buf, sizeof buf);
    if (i == 1 || i == 2)
      while (c.connected() || c.available()) {
        int n = c.read(buf, sizeof buf);
        if (n > 0 && f) f.write(buf, n);
      }
    if (i == 3)
      for (size_t n; f && (n = f.read(buf, sizeof buf)) > 0 && c.write(buf, n) == n;);
    if (f) f.close();
    if (i == 3) CARD.remove(PATH);
    c.stop();
  }
}
