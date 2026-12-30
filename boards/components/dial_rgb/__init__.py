"""Give the ST7701S panel two scanout buffers on RGB boards."""
import esphome.codegen as cg
import esphome.config_validation as cv

DEPENDENCIES = ["esp32"]
CONFIG_SCHEMA = cv.Schema({})


async def to_code(config):
    cg.add_build_flag("-Wl,--wrap=esp_lcd_new_rgb_panel")
    cg.add_build_flag("-Wl,--wrap=esp_lcd_panel_draw_bitmap")
    cg.add_build_flag("-Wl,--wrap=esp_lcd_rgb_panel_restart")
