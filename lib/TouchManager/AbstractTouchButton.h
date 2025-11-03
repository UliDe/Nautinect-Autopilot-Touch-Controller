#pragma once
#include <TouchShape.h>

class AbstractTouchButton {
public:
	int id;
	virtual void draw() const = 0;
	virtual bool contains(int x, int y) const = 0;
	virtual void onTouch(int val) {};		// <--optional function
	virtual void setActive(bool state) = 0;
	virtual bool getActive() const = 0;
	virtual void setState(bool state) {};	// default behaviour: do nothing 
	virtual ~AbstractTouchButton() {}
};
