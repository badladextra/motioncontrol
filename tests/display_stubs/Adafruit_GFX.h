#pragma once
#include <stdint.h>
struct GFXcanvas16 {uint16_t pixels[5400]{};GFXcanvas16(int,int){}uint16_t* getBuffer(){return pixels;}void fillScreen(uint16_t){}void setTextWrap(bool){}void setTextColor(uint16_t){}void setTextSize(uint8_t){}void setCursor(int,int){}void print(const char*){}};
