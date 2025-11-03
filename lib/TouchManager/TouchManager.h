#pragma once
#include <memory>
#include <ButtonType.h>
#include "TouchButton.h"
#include "ToggleTouchButton.h"
// #include "ToggleTouchButton.h"

class TouchManager {
private:
  // std::vector<AbstractTouchButton*> buttons;
	std::vector<std::unique_ptr<AbstractTouchButton>> buttons;	

public:
	void addTouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t color, String label, int id, std::function<void(int)> cb);
	void addToggleButton(TouchShape shape, int x, int y, int w, int h, uint16_t color1, uint16_t color2, String label1, String label2, int id, std::function<void(int)> cb = nullptr);
  void setButtonActive(int id, bool value);
	void setButtonState(int id, bool value);
  void drawAll(bool state=true);
  void processTouch(int tx, int ty);
};
