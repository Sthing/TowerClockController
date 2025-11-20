#include <TFT_eSPI.h>
#include "OpenFontRender.h"

class Button {
public:
  enum Value {
    LEFT = -100,
    RIGHT,
    BACK,
    OKAY,
    SAVE
  };
  void init(int16_t x, int16_t y, int16_t w, int16_t h, unsigned int size, const char* label, int8_t value);
  bool contains(int16_t x, int16_t y);
  void draw(TFT_eSPI &tft, OpenFontRender *ofr, uint32_t color, uint32_t textColor, uint32_t bgColor);
  int8_t getValue();
  void press(bool isPressed);
  bool justPressed();

private:
  int16_t _x, _y; // Top/left corner
  int16_t _w, _h; // Width and height
  unsigned int _size; // Font size for label
  const char* _label; // Button name - eg "1" or "Back".
  int8_t _value; // Button value
  bool _isPressed = false;
  bool _wasPressed = false;
};