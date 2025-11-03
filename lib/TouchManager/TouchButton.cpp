#include "TouchButton.h"

uint16_t const DISABLED_COL = 0x738E;
String const DISABLED_LABEL = "N.C.";

TouchButton::TouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t color, String label, int id, std::function<void(int)> cb)
  : shape(shape), x(x), y(y), w(w), h(h), color(color), label(label), callback(cb) {
		this->id = id;	// id is memeber of abstrace base class ...
	}

void TouchButton::draw() const {
  uint16_t fill = isHighlighted ? TFT_YELLOW : isActive ? color: DISABLED_COL;
  uint16_t border = TFT_WHITE;
  String caption = isActive ? label : (shape == TouchShape::RECT ?  DISABLED_LABEL : label);

  tft.setTextFont(1);
  tft.setTextSize(4);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM);
	
	Serial.printf("TouchButton->draw: caption: %s id: %d isActive: %s\n", caption, id, isActive ? "true" : "false");

  if (shape == TouchShape::RECT) {
    tft.fillRoundRect(x - 4, y - 4, w + 8, h + 8, 10, border);  // Rahmen
    tft.fillRoundRect(x, y, w, h, 6, fill);                    // Buttonfläche
    tft.drawString(caption, x + w / 2, y + h / 2);
  } 
  else 
    if (shape == TouchShape::CIRCLE) {
      tft.fillCircle(x, y, w, border);  // w = Radius
      tft.fillCircle(x, y, w-4, fill);  // w = Radius
      tft.drawString(caption, x, y);
  }
}

void TouchButton::highlight(bool state) {
  isHighlighted = state;
	draw();
}

bool TouchButton::getActive() const {
	return isActive;
}

void TouchButton::setActive(bool state) {
	isActive = state;
	draw();
}

void TouchButton::onTouch(int val) {
	highlight(true);
	delay(150);  // visual feedback
	highlight(false);
	if (callback) callback (val);
}

bool TouchButton::contains(int tx, int ty) const {
  if (shape == TouchShape::RECT) {
		return (tx >= x && tx <= x + w && ty >= y && ty <= y + h);
  } 
  else 
    if (shape == TouchShape::CIRCLE) {
      int dx = tx - x;
      int dy = ty - y;
      return (dx * dx + dy * dy <= w * w);
    }

  return false;
}
