#include "JoyStick.h"
#include "HudLayer.h"

namespace
{
	// A touch exactly on the joystick centre has no direction. Keep this
	// threshold well above zero so no angle/normalization divides by ~0.
	const float kJoyStickDirectionEpsilon = 0.0001f;
}

JoyStick::JoyStick()
	: _direction(0.0f, 0.0f)
	, _joyStickControl(nullptr)
	, _defaultPotion(0.0f, 0.0f)
	, _delegate(nullptr)
{
}

bool JoyStick::init()
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName("JoyStickBg.png");
	setAnchorPoint(Vec2(0, 0));

	_joyStickControl = Sprite::createWithSpriteFrameName("JoyStick.png");
	if (!_joyStickControl)
	{
		CCLOGERROR("Missing JoyStick.png sprite frame");
		return false;
	}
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
	auto dispatcher = Director::sharedDirector()->getTouchDispatcher();
	if (dispatcher)
		dispatcher->addTargetedDelegate(this, 0, true);
}

void JoyStick::onExit()
{
	Sprite::onExit();
	auto dispatcher = Director::sharedDirector()->getTouchDispatcher();
	if (dispatcher)
		dispatcher->removeDelegate(this);
}

bool JoyStick::ccTouchBegan(Touch *touch, Event *event)
{
	// Only claim touches that actually land on (or very near) the joystick.
	// The old lower-left-half gate broke once the HUD became movable.
	if (!touch || !getParent() || !_joyStickControl)
		return false;

	const Vec2 curPoint = touch->getLocation();
	const float pad = 32.0f;
	const CCSize size = getContentSize();
	if (size.width <= 0.0f || size.height <= 0.0f)
		return false;

	// convertToWorldSpace() walks the parent chain; never call it while this
	// sprite is detached from the HUD (e.g. during fullscreen teardown).
	const Vec2 origin = convertToWorldSpace(Vec2(0, 0));
	const CCRect zone(origin.x - pad, origin.y - pad,
					  size.width * getScaleX() + pad * 2,
					  size.height * getScaleY() + pad * 2);

	return zone.containsPoint(curPoint);
}

void JoyStick::ccTouchMoved(Touch *touch, Event *event)
{
	if (!_delegate || _delegate->_isAllButtonLocked)
		return;

	updateDirectionForTouchLocation(touch);
}

void JoyStick::ccTouchEnded(Touch *touch, Event *event)
{
	if (!_delegate || _delegate->_isAllButtonLocked)
		return;

	if (_joyStickControl)
		_joyStickControl->setPosition(_defaultPotion);
	_delegate->JoyStickRelease();
}

void JoyStick::updateDirectionForTouchLocation(Touch *touch)
{
	if (!touch || !_delegate || !_joyStickControl || !getParent())
		return;

	const CCSize size = getContentSize();
	if (size.width <= 0.0f || size.height <= 0.0f)
		return;

	// Derive the centre from the live node position so dragging the joystick
	// keeps direction calculation exact after a layout change.
	const Vec2 startPoint = convertToWorldSpace(Vec2(size.width / 2,
													size.height / 2));
	const Vec2 sp = touch->getLocation() - startPoint;
	const float distance = sp.getLength();

	// Zero-length vectors have an undefined angle; stop movement instead of
	// feeding a bogus direction (or dividing by distance) into the delegate.
	if (distance <= kJoyStickDirectionEpsilon)
	{
		_joyStickControl->setPosition(_defaultPotion);
		_delegate->JoyStickRelease();
		return;
	}

	const float radians = sp.getAngle();
	const float degrees = -1 * CC_RADIANS_TO_DEGREES(radians);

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
	if (!_joyStickControl)
		return;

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
