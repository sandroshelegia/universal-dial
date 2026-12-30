#pragma once
#include "firmware/mac_link.h"
#include "driver/usb_serial_jtag.h"
namespace ud::waveshare {
struct USB {
 static int read(char *data,int size){return usb_serial_jtag_read_bytes(data,size,0);}
 static int write(const char *data,int size){return usb_serial_jtag_write_bytes(data,size,0);}
};
inline MacLink<USB> usb;
}
