#pragma once
#include <TouchButton.h>

class ToggleTouchButton : public AbstractTouchButton {
public:
  ToggleTouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t colorOn, uint16_t colorOff, String labelOn, String labelOff, int id, std::function<void(bool)> cb = nullptr);

  void draw() const override;
  bool contains(int tx, int ty) const override;
  void onTouch(int val) override;
  void toggle();
  void setActive(bool value) override;
  bool getActive() const override;
	void setState(bool value) override;

private:
  TouchShape shape;
  int x, y, w, h;
  uint16_t colorOn, colorOff;
  String labelOn, labelOff;
  bool state = false;
  bool isHighlighted = false;
  bool isActive = true;
  std::function<void(bool)> callback;
};
