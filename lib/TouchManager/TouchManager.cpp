#include <memory>
#include "TouchManager.h"


void TouchManager::addToggleButton(TouchShape shape, int x, int y, int w, int h, uint16_t color1, uint16_t color2, String label1, String label2, int id, std::function<void(int)> cb) {
	ToggleTouchButton* const _tb = new ToggleTouchButton (shape, x, y, w, h, color1, color2, label1, label2, id, cb);
	buttons.emplace_back(std::move(_tb));
	// buttons.emplace_back(std::make_unique<ToggleTouchButton>(shape, x, y, w, h, color1, color2, label1, label2, id, toggleCb));
}

void TouchManager::addTouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t color, String label, int id, std::function<void(int)> cb) {
	TouchButton* const _touchButton = new TouchButton (shape, x, y, w, h, color, label, id, cb);
  buttons.emplace_back(std::move(_touchButton));
}


void TouchManager::drawAll(bool state) {
  for (auto& btn : buttons) {
		btn->setActive(state);		// implicit (re)draw
  }
}

void TouchManager::processTouch(int tx, int ty) {
  for (auto& btn : buttons) {
    if (!btn->getActive()) continue; // process only active Buttons
    if (btn->contains(tx, ty)) {
			btn->onTouch(btn->id);
    }
  }
}

void TouchManager::setButtonActive(int id, bool value) {
	Serial.printf("Touchmanager->setButtonActive %d -> %s\n", id, value?"true":"false");
  for (auto& btn : buttons) {
    if (btn->id == id) {
			Serial.printf("Treffer! id: %d -> setze %s\n", btn->id, value?"true":"false");
      btn->setActive(value);
    }
  }
}

void TouchManager::setButtonState(int id, bool value) {
	Serial.printf("Touchmanager->setButtonState %d -> %s\n", id, value?"true":"false");
  for (auto& btn : buttons) {
    if (btn->id == id) {
			Serial.printf("Treffer! id: %d -> setze den Status auf: %s\n", btn->id, value?"true":"false");
			btn->setState(value);
    }
  }
}
