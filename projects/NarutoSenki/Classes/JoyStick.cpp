#include "JoyStick.h"
#include "HudLayer.h"

bool JoyStick::init()
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName("JoyStickBg.png");
	setAnchorPoint(Vec2(0, 0));

	_joyStickControl = Sprite::createWithSpriteFrameName("JoyStick.png");
	_joyStickControl->setAnchorPoint(Vec2(0, 0));

	_defaultPotion = Vec2(getContentSize().width / 2 - _joyStickControl->getContentSize().width / 2,
						  getContentSize().height / 2 - _joyStickControl->getContentSize().height / 2);

	_joyStickControl->setPosition(_defaultPotion);
	addChild(_joyStickControl);

	return true;
}

void JoyStick::onEnter()
{
	Sprite::onEnter();
	Director::sharedDirector()->getTouchDispatcher()->addTargetedDelegate(this, 0, true);
}

void JoyStick::onExit()
{
	Sprite::onExit();
	Director::sharedDirector()->getTouchDispatcher()->removeDelegate(this);
}

bool JoyStick::ccTouchBegan(Touch *touch, Event *event)
{
	// Only claim touches that actually land on (or very near) the joystick.
	// The old lower-left-half gate broke once the HUD became movable.
	const Vec2 curPoint = touch->getLocation();
	const float pad = 32.0f;
	const CCSize size = getContentSize();
	const Vec2 origin = convertToWorldSpace(Vec2(0, 0));
	const CCRect zone(origin.x - pad, origin.y - pad,
					size.width * getScaleX() + pad * 2,
					size.height * getScaleY() + pad * 2);

	return zone.containsPoint(curPoint);
}

void JoyStick::ccTouchMoved(Touch *touch, Event *event)
{
	if (!_delegate->_isAllButtonLocked)
	{
		updateDirectionForTouchLocation(touch);
	}
}

void JoyStick::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_delegate->_isAllButtonLocked)
	{
		_joyStickControl->setPosition(_defaultPotion);
		_delegate->JoyStickRelease();
	}
}

void JoyStick::updateDirectionForTouchLocation(Touch *touch)
{
	// Derive the center from the live node position so dragging the joystick
	// keeps direction calculation exact after a layout change.
	Vec2 startPoint = convertToWorldSpace(Vec2(getContentSize().width / 2,
											 getContentSize().height / 2));
	Vec2 curPoint = touch->getLocation();
	Vec2 sp = curPoint - startPoint;
	float distance = sp.getLength();
	float radians = sp.getAngle();
	float degrees = -1 * CC_RADIANS_TO_DEGREES(radians);

	if (degrees <= 22.5 && degrees >= -22.5)
	{
		// right
		_direction = Vec2(1.0, 0.0);
	}
	else if (degrees > 22.5 && degrees < 67.5)
	{
		// bottom right
		_direction = Vec2(1.0, -1.0);
	}
	else if (degrees >= 67.5 && degrees <= 112.5)
	{
		// bottom
		_direction = Vec2(0.0, -1.0);
	}
	else if (degrees > 112.5 && degrees < 157.5)
	{
		// bottom left
		_direction = Vec2(-1.0, -1.0);
	}
	else if (degrees >= 157.5 || degrees <= -157.5)
	{
		// left
		_direction = Vec2(-1.0, 0.0);
	}
	else if (degrees < -22.5 && degrees > -67.5)
	{
		// top right
		_direction = Vec2(1.0, 1.0);
	}
	else if (degrees <= -67.5 && degrees >= -112.5)
	{
		// top
		_direction = Vec2(0.0, 1.0);
	}
	else if (degrees < -112.5 && degrees > -157.5)
	{
		// top left
		_direction = Vec2(-1.0, 1.0);
	};

	updateJoyStick(distance, _direction);
	_delegate->JoyStickUpdate(_direction);
}

void JoyStick::updateJoyStick(float distance, Vec2 direction)
{
	if (distance < 27.5)
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * distance));
	} /*else if (distance > 96) {
		_joyStickControl->setPosition(_defaultPotion + (direction * 53));
	} */
	else
	{
		_joyStickControl->setPosition(_defaultPotion + (direction * 26.5f));
	}
}
