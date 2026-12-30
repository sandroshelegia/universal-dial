// Exercise the firmware's actual USB protocol over stdin/stdout with a fake clock.
#include <ArduinoJson.h>
#include <zlib.h>
#include <cstdlib>
#include <iostream>
#include <string>
#include "mac_media.h"

uint32_t esp_random() {
  static uint32_t seed = 0x41;
  return ++seed;
}
constexpr int MALLOC_CAP_SPIRAM = 0, MALLOC_CAP_8BIT = 0;
void *heap_caps_malloc(size_t n, int) { return std::malloc(n); }
uint32_t esp_crc32_le(uint32_t crc, const uint8_t *p, size_t n) {
  return crc32(crc, p, n);
}
namespace esphome::json {
template<class Handler> bool parse_json(const uint8_t *p, size_t n, Handler handler) {
  JsonDocument doc;
  if (deserializeJson(doc, p, n)) return false;
  return handler(doc.as<JsonObject>());
}
}
namespace ud {
struct Contact {
  bool held = false;
  void cancel() { held = false; }
} contact;
struct UI {
  enum class Page { Mac };
  Media mac;
  bool dirty = false;
  bool hasMac() const { return true; }
  Page page() const { return Page::Mac; }
  bool macClock() const { return false; }
  bool macVisible() const { return true; }
} ui;
UI *screen = &ui;
}
#include "mac_link.h"

struct Port {
  static inline std::string input;
  static int write(const char *data, int n) {
    std::cout.write(data, n);
    return n;
  }
  static int read(char *out, int n) {
    int take = std::min<int>(n, input.size());
    std::memcpy(out, input.data(), take);
    input.erase(0, take);
    return take;
  }
};

int main() {
  ud::MacLink<Port> link;
  auto &m = ud::ui.mac;
  uint32_t now = 1;
  link.tick(now);
  std::string line;
  while (std::getline(std::cin, line)) {
    if (line == "level") m.request("level", 32, now);
    else if (line == "switch") m.switchSource();
    else if (line == "disconnect") now += 4100;
    else Port::input = line + "\n";
    do { link.tick(++now); } while (!Port::input.empty());
    std::cout << "END " << m.online() << " " << m.covers[0].ready() << " "
              << m.volume << " " << m.tracks[0].title << std::endl;
  }
}
