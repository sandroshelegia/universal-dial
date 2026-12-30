#include "driver/usb_serial_jtag.h"

// ESPHome installs the shared USB driver once, before the display starts.
// Its default 512 bytes overflow during a single render. Reserve enough for
// one 13,876-byte artwork reply plus a status update. No driver restart.
extern "C" esp_err_t __real_usb_serial_jtag_driver_install(usb_serial_jtag_driver_config_t *);
extern "C" esp_err_t __wrap_usb_serial_jtag_driver_install(usb_serial_jtag_driver_config_t *cfg) {
  auto config = *cfg;
  if (config.rx_buffer_size < 16384) config.rx_buffer_size = 16384;
  auto result = __real_usb_serial_jtag_driver_install(&config);
  if (result == ESP_ERR_NO_MEM) return __real_usb_serial_jtag_driver_install(cfg);
  return result;
}
