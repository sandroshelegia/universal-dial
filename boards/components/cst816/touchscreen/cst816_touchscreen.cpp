// SPDX-License-Identifier: GPL-3.0-only
// Derived from ESPHome 2026.11.1. Copyright (c) 2019 ESPHome.
// Modified 2026-12-28 by Unified Dial contributors. Asynchronous controller reset and probe retries.
#include "cst816_touchscreen.h"
#include "esphome/core/helpers.h"

namespace esphome::cst816 {

void CST816Touchscreen::continue_setup_() {
  ++this->attempts_;
  this->chip_id_ = 0;
  // The CST826 can briefly return 0 or 0xff while coming out of reset.
  if ((!this->read_byte(REG_CHIP_ID, &this->chip_id_) ||
       (this->chip_id_ == 0 && !this->read_byte(REG_FACTORY_ID, &this->chip_id_))) &&
      !this->skip_probe_) {
    this->retry_probe_();
    return;
  }

  switch (this->chip_id_) {
    case CST716_CHIP_ID:
    case CST816S_CHIP_ID:
    case CST816D_CHIP_ID:
    case CST816T_CHIP_ID:
    case CST820_CHIP_ID:
    case CST826_CHIP_ID:
    case CST836_CHIP_ID:
      break;
    default:
      if (!this->skip_probe_) {
        this->retry_probe_();
        return;
      }
  }
  if (!this->write_byte(REG_IRQ_CTL, IRQ_EN_MOTION) && !this->skip_probe_) {
    this->retry_probe_();
    return;
  }
  if (this->interrupt_pin_ != nullptr) {
    this->interrupt_pin_->setup();
    this->attach_interrupt_(this->interrupt_pin_, gpio::INTERRUPT_FALLING_EDGE);
  }

  this->ready_ = true;
  ESP_LOGI(TAG, "Touch ready, chip 0x%02X on attempt %u", this->chip_id_, unsigned(this->attempts_));
  if (this->x_raw_max_ == this->x_raw_min_) {
    this->x_raw_max_ = this->display_->get_native_width();
  }
  if (this->y_raw_max_ == this->y_raw_min_) {
    this->y_raw_max_ = this->display_->get_native_height();
  }
}

// Waveshare local change to ESPHome 2026.11.1. Retry asynchronously,
// keeping the interrupt detached until the chip is identified and armed.
void CST816Touchscreen::retry_probe_() {
  ESP_LOGW(TAG, "Touch probe %u failed, ID 0x%02X", unsigned(this->attempts_), this->chip_id_);
  if (this->attempts_ >= 8) {
    this->status_set_error(LOG_STR("Touch controller did not initialize after retries"));
    this->mark_failed();
    return;
  }
  if (this->attempts_ == 3 || this->attempts_ == 6) {
    this->set_timeout(120, [this]() { this->setup(); });
  } else {
    this->set_timeout(65, [this]() { this->continue_setup_(); });
  }
}

void CST816Touchscreen::setup() {
  if (this->reset_pin_ != nullptr) {
    pulse_reset(this->reset_pin_, {.high_before_ms = 5, .low_ms = 5});
    this->set_timeout(80, [this] { this->continue_setup_(); });
  } else {
    this->continue_setup_();
  }
}

void CST816Touchscreen::update_touches() {
  uint8_t data[13];
  if (!this->read_bytes(REG_STATUS, data, sizeof data)) {
    this->status_set_warning();
    return;
  }
  // The low nibble is the touch count. CST816/CST820 are single-touch;
  // CST826/CST836 can report two points, but this driver only reads the first
  // point. Some CST8xx controllers report an all-0xFF frame when idle or after
  // disabling auto-sleep: the count lands above two and the coordinates are
  // the 0xFFF sentinel, so both guards below reject it.
  uint8_t num_of_touches = data[REG_TOUCH_NUM] & 0x0F;
  if (num_of_touches == 0) {
    return;
  }
  if (num_of_touches > 2) {
    return;
  }

  uint16_t x = encode_uint16(data[REG_XPOS_HIGH] & 0xF, data[REG_XPOS_LOW]);
  uint16_t y = encode_uint16(data[REG_YPOS_HIGH] & 0xF, data[REG_YPOS_LOW]);
  if (x == 0x0FFF || y == 0x0FFF) {
    return;
  }
  ESP_LOGV(TAG, "Read touch %d/%d", x, y);
  if (!this->seen_contact_) {
    this->seen_contact_ = true;
    ESP_LOGI(TAG, "First touch detected");
  }
  this->add_raw_touch_position_(0, x, y);
}

void CST816Touchscreen::dump_config() {
  ESP_LOGI(TAG, "Touch chip 0x%02X, attempts %u, contact seen %s", this->chip_id_, unsigned(this->attempts_),
           this->seen_contact_ ? "yes" : "no");
  ESP_LOGCONFIG(TAG,
                "CST816 Touchscreen:\n"
                "  X Raw Min: %d, X Raw Max: %d\n"
                "  Y Raw Min: %d, Y Raw Max: %d",
                this->x_raw_min_, this->x_raw_max_, this->y_raw_min_, this->y_raw_max_);
  LOG_I2C_DEVICE(this);
  LOG_PIN("  Interrupt Pin: ", this->interrupt_pin_);
  LOG_PIN("  Reset Pin: ", this->reset_pin_);
  const char *name;
  switch (this->chip_id_) {
    case CST716_CHIP_ID:
      name = "CST716";
      break;
    case CST816S_CHIP_ID:
      name = "CST816S";
      break;
    case CST816D_CHIP_ID:
      name = "CST816D";
      break;
    case CST816T_CHIP_ID:
      name = "CST816T";
      break;
    case CST820_CHIP_ID:
      name = "CST820";
      break;
    case CST826_CHIP_ID:
      name = "CST826";
      break;
    case CST836_CHIP_ID:
      name = "CST836";
      break;
    default:
      name = "Unknown";
      break;
  }
  ESP_LOGCONFIG(TAG, "  Chip type: %s", name);
}

}  // namespace esphome::cst816
