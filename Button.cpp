#include "Button.h"

void Button::init(int16_t x, int16_t y, int16_t w, int16_t h, unsigned int size, const char* label, int8_t value) {
  _x = x;
  _y = y;
  _w = w;
  _h = h;
  _size = size;
  _label = label;
  _value = value;
}

bool Button::contains(int16_t x, int16_t y) {
  return _x <= x 
    && x < (_x + _w) 
    && _y <= y
    && y < (_y + _h);
}

void Button::draw(TFT_eSPI &tft, OpenFontRender *ofr, uint32_t color, uint32_t textColor, uint32_t bgColor) {
  tft.fillSmoothRoundRect(_x, _y, _w, _h, 5, color, bgColor);
  ofr->setDrawer(tft);
  ofr->setFontSize(_size);
  ofr->setAlignment(Align::MiddleCenter);
  ofr->setFontColor(textColor, color);
  ofr->setCursor(_x + _w/2, _y + _h/2 - 8);
  ofr->printf("%s", _label);
}

int8_t Button::getValue() {
  return _value;
}

void Button::press(bool isPressed) {
  _wasPressed = _isPressed;
  _isPressed = isPressed;
}

bool Button::justPressed() {
  return _isPressed && ! _wasPressed;
}
