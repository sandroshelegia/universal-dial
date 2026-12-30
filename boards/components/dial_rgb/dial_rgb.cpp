#include <atomic>
#include <cstring>
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// The stock ST7701S driver owns initialization and supplies byte-swapped
// RGB565. Its full-screen writes must never overwrite the active scanout.
namespace {
esp_lcd_panel_handle_t panel{};
void *frames[2]{};
unsigned front = 0;
std::atomic<unsigned> completed{0};
unsigned submitted = 0;
bool pending = false;
int width, height;

bool IRAM_ATTR frameComplete(esp_lcd_panel_handle_t, const esp_lcd_rgb_panel_event_data_t *, void *) {
  // With IDF bounce buffers this runs after bb_fb_index latches the next
  // frame. The preceding buffer is now safe for the drawing task to reuse.
  completed.fetch_add(1, std::memory_order_release);
  return false;
}
}

extern "C" esp_err_t __real_esp_lcd_new_rgb_panel(const esp_lcd_rgb_panel_config_t *, esp_lcd_panel_handle_t *);
extern "C" esp_err_t __wrap_esp_lcd_new_rgb_panel(const esp_lcd_rgb_panel_config_t *cfg, esp_lcd_panel_handle_t *out) {
  if (panel || cfg->num_fbs != 1 || !cfg->bounce_buffer_size_px || cfg->data_width != 16)
    return __real_esp_lcd_new_rgb_panel(cfg, out);
  auto config = *cfg;
  config.num_fbs = 2;
  // A 16-row block divides the panel exactly and gives the DMA refill
  // more time when Wi-Fi and the renderer are competing for PSRAM.
  if (cfg->timings.h_res == 480 && cfg->timings.v_res == 480)
    config.bounce_buffer_size_px = 480 * 16;
  auto err = __real_esp_lcd_new_rgb_panel(&config, out);
  if (err != ESP_OK) return err;
  err = esp_lcd_rgb_panel_get_frame_buffer(*out, 2, &frames[0], &frames[1]);
  if (err != ESP_OK) return err;
  esp_lcd_rgb_panel_event_callbacks_t callbacks{};
  callbacks.on_frame_buf_complete = frameComplete;
  err = esp_lcd_rgb_panel_register_event_callbacks(*out, &callbacks, nullptr);
  if (err != ESP_OK) return err;
  width = cfg->timings.h_res;
  height = cfg->timings.v_res;
  panel = *out;
  return ESP_OK;
}

extern "C" esp_err_t __real_esp_lcd_rgb_panel_restart(esp_lcd_panel_handle_t);
extern "C" esp_err_t __wrap_esp_lcd_rgb_panel_restart(esp_lcd_panel_handle_t handle) {
  // ST7701S requests a restart every loop. With bounce buffers the IDF
  // driver already checks the DMA completion count at each VSYNC and
  // recovers missed transfers. Avoid resetting a healthy scan.
  if (panel && handle == panel) return ESP_OK;
  return __real_esp_lcd_rgb_panel_restart(handle);
}

extern "C" esp_err_t __real_esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t, int, int, int, int, const void *);
extern "C" esp_err_t __wrap_esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t handle, int x, int y, int right, int bottom, const void *pixels) {
  if (handle != panel || !panel)
    return __real_esp_lcd_panel_draw_bitmap(handle, x, y, right, bottom, pixels);
  if (x || y || right != width || bottom != height) return ESP_ERR_NOT_SUPPORTED;
  if (pending) {
    const auto deadline = esp_timer_get_time() + 50000;
    while (completed.load(std::memory_order_acquire) == submitted) {
      if (esp_timer_get_time() >= deadline) return ESP_ERR_TIMEOUT;
      vTaskDelay(1);
    }
  }
  void *back = frames[1 - front];
  std::memcpy(back, pixels, size_t(width) * height * 2);
  const auto err = __real_esp_lcd_panel_draw_bitmap(handle, x, y, right, bottom, back);
  if (err == ESP_OK) {
    front = 1 - front;
    // Sample after submission. A racing interrupt can only make us wait
    // one extra scan, never reuse a buffer still being read.
    submitted = completed.load(std::memory_order_acquire);
    pending = true;
  }
  return err;
}
