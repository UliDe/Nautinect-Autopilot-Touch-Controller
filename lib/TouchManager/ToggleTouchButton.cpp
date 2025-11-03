#include "ToggleTouchButton.h"
extern TFT_eSPI tft;

uint16_t const DISABLED_COL = 0x738E;
String const DISABLED_LABEL = "N.C.";


ToggleTouchButton::ToggleTouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t colorOn, uint16_t colorOff, String labelOn, String labelOff, int id, std::function<void(bool)> cb)
  : shape(shape), x(x), y(y), w(w), h(h), colorOn(colorOn), colorOff(colorOff), labelOn(labelOn), labelOff(labelOff), callback(cb) {
    this->id = id;  // ✅ geerbter Member wird hier gesetzt
	}


void ToggleTouchButton::draw() const {
  uint16_t fill = isActive ? isHighlighted ? TFT_YELLOW : (state ? colorOn : colorOff) : DISABLED_COL;
  String label = isActive ? state ? labelOn : labelOff : DISABLED_LABEL;

  tft.setTextFont(1);
  tft.setTextSize(4);
  tft.setTextColor(TFT_WHITE);
  tft.setTextDatum(MC_DATUM);

	Serial.printf("ToggleTouchButton->draw: caption: %s,  id: %d isActive: %s, status: %s\n", label, id, isActive ? "true" : "false", state ? "true" : "false");

  if (shape == TouchShape::RECT) {
    tft.fillRoundRect(x - 4, y - 4, w + 8, h + 8, 10, TFT_WHITE);
    tft.fillRoundRect(x, y, w, h, 6, fill);
    tft.drawString(label, x + w / 2, y + h / 2);
  } else if (shape == TouchShape::CIRCLE) {
    tft.fillCircle(x, y, w, TFT_WHITE);
    tft.fillCircle(x, y, w - 4, fill);
    tft.drawString(label, x, y);
  }
}

bool ToggleTouchButton::contains(int tx, int ty) const {
  if (shape == TouchShape::RECT) {
    return (tx >= x && tx <= x + w && ty >= y && ty <= y + h);
  } else if (shape == TouchShape::CIRCLE) {
    int dx = tx - x;
    int dy = ty - y;
    return (dx * dx + dy * dy <= w * w);
  }
  return false;
}

void ToggleTouchButton::onTouch(int val) {
  toggle();
  if (callback) callback(state);
	delay(500);
}

void ToggleTouchButton::toggle() {
  state = !state;
  draw();
}

void ToggleTouchButton::setActive(bool value) {
	Serial.printf("ToggleTouchButton.setActive(%s) (draw() nach dem Setzen)\n", value ? "true":"false");
	isActive = value;
	draw();
}

void ToggleTouchButton::setState(bool value) {
	Serial.printf("ToggleTouchButton.setState(%s) (draw() nach dem Setzen)\n", value ? "true":"false");
	state = value;
	draw();
}

bool ToggleTouchButton::getActive() const {
	return isActive;
};