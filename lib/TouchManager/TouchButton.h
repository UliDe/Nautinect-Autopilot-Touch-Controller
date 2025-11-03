#pragma once
#include <TFT_eSPI.h>
#include <functional>
#include <vector>
#include <TouchShape.h>
#include <AbstractTouchButton.h>

extern TFT_eSPI tft;


class TouchButton: public AbstractTouchButton {
public:
	TouchButton(TouchShape shape, int x, int y, int w, int h, uint16_t color, String label, int id, std::function<void(int)> cb = nullptr);
	void draw() const override;
	bool contains(int tx, int ty) const override;
	void onTouch(int val) override;
	void setActive(bool state) override;
	bool getActive() const override;

	void highlight(bool state);

private:
	TouchShape shape;
	int x, y, w, h;
	uint16_t color;
	String label;
	bool isHighlighted = false;
	std::function<void(int)> callback;
	bool isActive;
};
