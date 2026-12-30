"""Use an RX buffer large enough for a single artwork band."""
import esphome.codegen as cg
import esphome.config_validation as cv

DEPENDENCIES = ["esp32"]
CONFIG_SCHEMA = cv.Schema({})

async def to_code(config):
    cg.add_build_flag("-Wl,--wrap=usb_serial_jtag_driver_install")
