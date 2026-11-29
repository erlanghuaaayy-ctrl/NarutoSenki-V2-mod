#include "Core/Hero.hpp"
#include "GameLayer.h"
#include "HudLayer.h"
#include "MyUtils/CCShake.h"

MiniIcon::MiniIcon()
{
}

MiniIcon::~MiniIcon()
{
	CCNotificationCenter::sharedNotificationCenter()->removeObserver(this, "updateMap");
}

bool MiniIcon::init(const char *szImage, bool isNotification)
{
	RETURN_FALSE_IF(!Sprite::init());

	initWithSpriteFrameName(szImage);

	if (isNotification)
	{
		setAnchorPoint(Vec2(0.5f, 0));
		CCNotificationCenter::sharedNotificationCenter()->addObserver(this, callfuncO_selector(MiniIcon::updateMap), "updateMap", nullptr);
	}
	else
	{
		setAnchorPoint(Vec2(0.5f, 0.5f));
	}

	return true;
}

void MiniIcon::updateMap(Ref *sender)
{
	auto poster = (CharacterBase *)sender;

	if (getCharId() == poster->getCharId())
	{
		if (poster->getState() == State::DEAD || poster->_isVisable == false)
		{
			setVisible(false);
		}
		else
		{
			setVisible(true);
			updatePosition(poster->getPosition());
		}
	}
}

void MiniIcon::updateState()
{
	auto frame = getSpriteFrame("tower_icon3.png");
	setDisplayFrame(frame);
}

void MiniIcon::updatePosition(Vec2 location)
{
	int x = floor(location.x / 32);
	int y = floor(location.y / 32) * 5;

	setPosition(Vec2(x, y));
	getGameLayer()->reorderChild(this, 500);
}

MiniIcon *MiniIcon::create(const char *szImage, bool isNotification)
{
	MiniIcon *mi = new MiniIcon();
	if (mi && mi->init(szImage, isNotification))
	{
		mi->autorelease();
		return mi;
	}
	else
	{
		delete mi;
		return nullptr;
	}
}

HudLayer::HudLayer()
{
	status_bar = nullptr;
	status_hpbar = nullptr;
	status_hpMark = nullptr;
	status_expbar = nullptr;
	nAttackButton = nullptr;
	dashButton = nullptr;
	dashMenu = nullptr;
	skill1Button = nullptr;
	skill2Button = nullptr;
	skill3Button = nullptr;
	gearMenuSprite = nullptr;
	reportSprite = nullptr;
	hpLabel = nullptr;
	expLabel = nullptr;
	coinLabel = nullptr;
	killLabel = nullptr;
	deadLabel = nullptr;
	KonoLabel = nullptr;
	AkaLabel = nullptr;
	gameClock = nullptr;
	pauseNenu = nullptr;
	texUI = nullptr;
	uiBatch = nullptr;
	miniLayer = nullptr;
	_joyStick = nullptr;

	reportSPCSprite = nullptr;

	_isAllButtonLocked = false;

	skill4Button = nullptr;
	skill5Button = nullptr;
	ougisLayer = nullptr;

	gear1Button = nullptr;
	gear2Button = nullptr;
	gear3Button = nullptr;
	gearMenu = nullptr;

	item1Button = nullptr;
	item2Button = nullptr;
	item3Button = nullptr;
	item4Button = nullptr;
	openingSprite = nullptr;

	bcdLabel1 = nullptr;
	bcdLabel2 = nullptr;

	hudEditMenu = nullptr;
	hudEditToggle = nullptr;
	hudEditSave = nullptr;
	hudEditReset = nullptr;
	_hudEditHandler = nullptr;
}

void HudLayer::onEnter()
{
	// Fullscreen/scene transitions can tear the GameLayer down before this
	// layer is entered, so never dereference it blindly.
	GameLayer *game = getGameLayer();
	if (game && game->_isExiting)
	{
		return;
	}
	Layer::onEnter();

	// Highest-priority targeted delegate: claims touches only while editing.
	// Create/register exactly one handler; onExit() is responsible for the
	// matching removeDelegate() + delete.
	if (!_hudEditHandler)
	{
		_hudEditHandler = new HudLayoutTouchHandler();
		if (_hudEditHandler)
		{
			_hudEditHandler->_delegate = this;
			auto dispatcher = Director::sharedDirector()->getTouchDispatcher();
			if (dispatcher)
			{
				dispatcher->addTargetedDelegate(_hudEditHandler, -1000, true);
			}
			else
			{
				// Nothing can dispatch the delegate; do not leave a dangling
				// unregistered handler behind.
				_hudEditHandler->_delegate = nullptr;
				delete _hudEditHandler;
				_hudEditHandler = nullptr;
			}
		}
	}
}

void HudLayer::onExit()
{
	if (_hudEditHandler)
	{
		auto dispatcher = Director::sharedDirector()->getTouchDispatcher();
		if (dispatcher)
			dispatcher->removeDelegate(_hudEditHandler);
		_hudEditHandler->_delegate = nullptr;
		delete _hudEditHandler;
		_hudEditHandler = nullptr;
	}
	_draggingHudControl = nullptr;

	Layer::onExit();
	GameLayer *game = getGameLayer();
	if (game && game->_isExiting)
	{
		_reportListArray.clear();
		_towerIconArray.clear();
	}
}

bool HudLayer::init()
{
	RETURN_FALSE_IF(!Layer::init());

	texUI = TextureCache::sharedTextureCache()->addImage("UI.png");
	// TODO: Remove batch node when upgrading to cocos2d-x V4
	uiBatch = SpriteBatchNode::createWithTexture(texUI);
	addChild(uiBatch);

	scheduleUpdate();

	return true;
}

void HudLayer::update(float dt)
{
	if (!dashButton)
		return;

	auto layer = getGameLayer();
	auto player = layer ? layer->currentPlayer : nullptr;
	const GLubyte targetOpacity = (player && player->getDashCooldown() > 0.0f) ? 110 : 255;

	if (dashButton->getOpacity() != targetOpacity)
		dashButton->setOpacity(targetOpacity);
}

void HudLayer::JoyStickRelease()
{
	GameLayer *game = getGameLayer();
	if (game)
		game->JoyStickRelease();
}

void HudLayer::JoyStickUpdate(Vec2 direction)
{
	GameLayer *game = getGameLayer();
	if (game)
		game->JoyStickUpdate(direction);
}

void HudLayer::initGearButton(const string &charName)
{
	gearMenuSprite = MenuItemSprite::create(Sprite::createWithSpriteFrameName(format("{}_avator.png", charName).c_str()), nullptr, nullptr, this, menu_selector(HudLayer::gearButtonClick));
	if (gearMenuSprite == nullptr)
	{
		CCLOGERROR("Not found %s avator sprite", charName.c_str());
		return;
	}

	if (gearMenu)
		gearMenu->removeFromParent();
	gearMenuSprite->setAnchorPoint(Vec2(0, 0));
	gearMenu = Menu::create(gearMenuSprite, nullptr);
	gearMenu->setPosition(Vec2(0, winSize.height - gearMenuSprite->getContentSize().height));
	gearMenu->setTouchPriority(10);
	addChild(gearMenu, 100);
}

void HudLayer::playGameOpeningAnimation()
{
	Vector<SpriteFrame *> spriteFrames;
	int i = 1;
	while (i < kComCount)
	{
		auto frame = getSpriteFrame("gameStart_00{}.png", i);
		spriteFrames.pushBack(frame);
		i += 1;
	}

	auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
	auto tempAction = Animate::create(tempAnimation);

	openingSprite = Sprite::createWithSpriteFrameName("gameStart_001.png");
	openingSprite->setPosition(Vec2(winSize.width / 2 + 32, winSize.height / 2));
	addChild(openingSprite, 5000);
	openingSprite->runAction(tempAction);
}

void HudLayer::initHeroInterface()
{
	auto winWidth = winSize.width;
	auto winHeight = winSize.height;
	float mScaleX = 1.0f;
	float mScaleY = 1.0f;

#if DEBUG || CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
	mScaleX = winWidth / 570;
	mScaleY = winHeight / 320;
	// init the joyStick
	_joyStick = JoyStick::create();
	// Slightly inset from the lower-left corner so the base is not clipped on
	// wide screens (the saved layout, when present, overrides this below).
	_joyStick->setPosition(Vec2(mScaleX * 40, mScaleY * 28));
	_joyStick->setDelegate(this);
	uiBatch->addChild(_joyStick);
#endif

	// produce status bar
	status_bar = Sprite::createWithSpriteFrameName("status_bar_bg.png");
	status_bar->setAnchorPoint(Vec2(0, 0));
	status_bar->setPosition(Vec2(0, winHeight - status_bar->getContentSize().height));
	uiBatch->addChild(status_bar);

	status_hpbar = Sprite::createWithSpriteFrameName("status_hpbar.png");
	status_hpbar->setPosition(Vec2(53, winHeight - 54));
	addChild(status_hpbar, 40);

	status_hpMark = Sprite::createWithSpriteFrameName("status_hpMark.png");
	status_hpMark->setAnchorPoint(Vec2(0, 0));
	status_hpMark->setPosition(Vec2(54, winHeight - 105));
	addChild(status_hpMark, 45);

	Sprite *tmpSprite = Sprite::createWithSpriteFrameName("status_ckrbar.png");
	status_expbar = ProgressTimer::create(tmpSprite);
	status_expbar->setType(kCCProgressTimerTypeRadial);
	status_expbar->setPercentage(0);
	status_expbar->setReverseDirection(true);
	status_expbar->setPosition(Vec2(54, winHeight - 54));
	addChild(status_expbar, 50);
	MenuItem *menu_button = MenuItemSprite::create(Sprite::createWithSpriteFrameName("minimap_bg.png"), nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
	menu_button->setAnchorPoint(Vec2(1, 1));
	pauseNenu = Menu::create(menu_button, nullptr);
	pauseNenu->setPosition(Vec2(winWidth, winHeight));
	addChild(pauseNenu);

	Sprite *killIcon = Sprite::createWithSpriteFrameName("kill_icon.png");
	killIcon->setAnchorPoint(Vec2(0, 1));
	killIcon->setPosition(Vec2(winWidth - 114, winHeight - 46));
	addChild(killIcon, 5000);

	killLabel = CCLabelBMFont::create("0", Fonts::Default);
	killLabel->setScale(0.26f);
	killLabel->setAnchorPoint(Vec2(0, 1));
	killLabel->setPosition(Vec2(killIcon->getPositionX() + killIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(killLabel, 5001);

	Sprite *deadIcon = Sprite::createWithSpriteFrameName("dead_icon.png");
	deadIcon->setAnchorPoint(Vec2(0, 1));
	deadIcon->setPosition(Vec2(winWidth - 114 + 26, winHeight - 47));
	addChild(deadIcon, 5000);

	deadLabel = CCLabelBMFont::create("0", Fonts::Default);
	deadLabel->setScale(0.26f);
	deadLabel->setAnchorPoint(Vec2(0, 1));
	deadLabel->setPosition(Vec2(deadIcon->getPositionX() + deadIcon->getContentSize().width / 2 + 5, winHeight - 56));
	addChild(deadLabel, 5001);

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	KonoLabel->setScale(0.35f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	AkaLabel->setScale(0.35f);

	if (getGameLayer()->playerGroup == Group::Konoha)
	{
		KonoLabel->setAnchorPoint(Vec2(1, 1));
		AkaLabel->setAnchorPoint(Vec2(0, 1));
		KonoLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		AkaLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}
	else
	{
		AkaLabel->setAnchorPoint(Vec2(1, 1));
		KonoLabel->setAnchorPoint(Vec2(0, 1));
		AkaLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
		KonoLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
	}

	addChild(KonoLabel, 5000);
	addChild(AkaLabel, 5000);
	auto hengLabel = CCLabelBMFont::create(":", Fonts::Default);
	hengLabel->setScale(0.5f);
	hengLabel->setAnchorPoint(Vec2(0.5f, 1));
	hengLabel->setPosition(Vec2(winWidth - 37, KonoLabel->getPositionY() + 2));
	addChild(hengLabel, 5000);

	auto currentPlayer = getGameLayer()->currentPlayer;
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	hpLabel->setScale(0.35f);
	hpLabel->setPosition(Vec2(0, winHeight - 54));
	hpLabel->setAnchorPoint(Vec2(0, 0));

	addChild(hpLabel, 5000);

	int exp = currentPlayer->getEXP() - ((currentPlayer->getLV() - 1) * 500) / 500;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	expLabel->setScale(0.35f);
	expLabel->setPosition(Vec2(94, winHeight - 54));
	expLabel->setAnchorPoint(Vec2(0.5f, 0));

	addChild(expLabel, 5000);

	gameClock = CCLabelBMFont::create("00:00", Fonts::Default);
	gameClock->setAnchorPoint(Vec2(0.5f, 0));
	gameClock->setScale(0.4f);
	gameClock->setPosition(Vec2(mScaleX * 25, 0));
	addChild(gameClock, 5000);

	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), Fonts::Arial);
	coinLabel->setAnchorPoint(Vec2(0, 0));
	coinLabel->setPosition(Vec2(121, winHeight - 61));

	addChild(coinLabel, 5000);

	// init NATTACK Button
	nAttackButton = ActionButton::create("n_attack.png");
	nAttackButton->setDelegate(this);
	nAttackButton->setABType(NAttack);
	uiBatch->addChild(nAttackButton);

	// Universal Dash button: bottom-right cluster, beside the attack button.
	// Reuses an existing UI frame so no new asset/packer entry is needed.
	auto dashSprite = Sprite::createWithSpriteFrameName("item2.png");
	// Let MenuItemSprite opacity dim the DASH label together with the frame.
	dashSprite->setCascadeOpacityEnabled(true);
	auto dashLabel = CCLabelBMFont::create("DASH", Fonts::Default);
	dashLabel->setScale(0.35f);
	dashLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
	dashLabel->setPosition(Vec2(dashSprite->getContentSize().width / 2,
								dashSprite->getContentSize().height / 2));
	dashSprite->addChild(dashLabel, 1);
	dashButton = MenuItemSprite::create(dashSprite, dashSprite, this, menu_selector(HudLayer::dashButtonClick));
	dashButton->setAnchorPoint(Vec2(0, 0));
	dashMenu = Menu::create(dashButton, nullptr);
	dashMenu->setPosition(Vec2(0, 0));
	// Handle touches before the ActionButton delegates (-50).
	dashMenu->setTouchPriority(-60);
	addChild(dashMenu, 1000);

	// init SKIll Button

	skill1Button = ActionButton::create(currCharName + "_skill1.png");
	skill1Button->setDelegate(this);
	skill1Button->setABType(SKILL1);
	uiBatch->addChild(skill1Button);

	skill2Button = ActionButton::create(currCharName + "_skill2.png");
	skill2Button->setDelegate(this);
	skill2Button->setABType(SKILL2);
	uiBatch->addChild(skill2Button);

	skill3Button = ActionButton::create(currCharName + "_skill3.png");
	skill3Button->setDelegate(this);
	skill3Button->setABType(SKILL3);
	uiBatch->addChild(skill3Button);

	skill4Button = ActionButton::create(currCharName + "_skill4.png");
	skill4Button->setDelegate(this);
	skill4Button->setABType(OUGIS1);
	uiBatch->addChild(skill4Button);

	skill5Button = ActionButton::create(currCharName + "_skill5.png");
	skill5Button->setDelegate(this);
	skill5Button->setABType(OUGIS2);
	uiBatch->addChild(skill5Button);

	// init Item
	item1Button = ActionButton::create("item1.png");
	if (getGameLayer()->_isHardCoreGame)
	{
		item1Button->setCD(5000);
	}
	else
	{
		item1Button->setCD(3000);
	}

	item1Button->setDelegate(this);
	item1Button->setABType(Item1);
	item1Button->_cost = "50";
	uiBatch->addChild(item1Button);

	// init Item
	item2Button = ActionButton::create("item2.png");
	item2Button->setCD(15000);
	item2Button->setDelegate(this);
	item2Button->setABType(GearItem);
	item2Button->_gearType = GearType::None;
	item2Button->_isLock = true;
	uiBatch->addChild(item2Button);
	item2Button->setVisible(false);

	item3Button = ActionButton::create("item3.png");
	item3Button->setCD(15000);
	item3Button->setDelegate(this);
	item3Button->setABType(GearItem);
	item3Button->_gearType = GearType::None;
	item3Button->_isLock = true;
	uiBatch->addChild(item3Button);
	item3Button->setVisible(false);

	item4Button = ActionButton::create("item4.png");
	item4Button->setCD(15000);
	item4Button->setDelegate(this);
	item4Button->setABType(GearItem);
	item4Button->_gearType = GearType::None;
	item4Button->_isLock = true;
	uiBatch->addChild(item4Button);
	item4Button->setVisible(false);

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID) || (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	// Extra inner margin keeps every control comfortably reachable instead of
	// hugging the physical screen edges on wide devices.
	const float edgeInset = 14.0f;
	const float bottomInset = 14.0f;

	nAttackButton->setPosition(Vec2(winWidth - 60 - edgeInset, 8 + bottomInset));
	// Keep clear of the attack/skill cluster in the bottom-right corner.
	dashButton->setPosition(Vec2(winWidth - 65 - edgeInset, 145 + bottomInset));
	dashButton->setScale(0.75f);
	dashButton->setOpacity(255);
	skill1Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64 - edgeInset, 2 + bottomInset));
	skill2Button->setPosition(Vec2(winWidth - 95 - edgeInset, 50 + bottomInset));
	skill3Button->setPosition(Vec2(winWidth - 44 - edgeInset, 8 + bottomInset + nAttackButton->getContentSize().height + 8));
	skill4Button->setPosition(Vec2(skill1Button->getPositionX() - skill4Button->getContentSize().width - 8, 2 + bottomInset));
	skill5Button->setPosition(Vec2(skill4Button->getPositionX() - skill5Button->getContentSize().width - 8, 2 + bottomInset));

	item1Button->setPosition(Vec2(8 + edgeInset, skill3Button->getPositionY() + skill3Button->getContentSize().height + 8));
	item2Button->setPosition(Vec2(winWidth - 44 - edgeInset, skill3Button->getPositionY() + skill3Button->getContentSize().height + 8));
	if (skill5Button)
		item3Button->setPosition(Vec2(skill5Button->getPositionX() - skill5Button->getContentSize().width - 8, 2 + bottomInset));
	else if (skill4Button)
		item3Button->setPosition(Vec2(skill4Button->getPositionX() - skill4Button->getContentSize().width - 8, 2 + bottomInset));
	else
		item3Button->setPosition(Vec2(skill1Button->getPositionX() - skill1Button->getContentSize().width - 8, 2 + bottomInset));
	item4Button->setPosition(Vec2(skill2Button->getPositionX() - skill2Button->getContentSize().width - 8, skill2Button->getPositionY()));
#else
	float width = skill1Button->getContentSize().width;

	nAttackButton->setPosition(Vec2(winWidth + 100, -100));
	// Keyboard/mouse builds do not need the touch-only dash button.
	dashButton->setPosition(Vec2(winWidth + 100, -100));

	skill1Button->setPosition(Vec2(winWidth / 2 - (width + 8) * 2, 2));
	skill1Button->setScale(DESKTOP_UI_SCALE);
	skill2Button->setPosition(Vec2(winWidth / 2 - width - 8, 2));
	skill2Button->setScale(DESKTOP_UI_SCALE);
	skill3Button->setPosition(Vec2(winWidth / 2, 2));
	skill3Button->setScale(DESKTOP_UI_SCALE);
	skill4Button->setPosition(Vec2(winWidth / 2 + width + 8, 2));
	skill4Button->setScale(DESKTOP_UI_SCALE);
	skill5Button->setPosition(Vec2(winWidth / 2 + (width + 8) * 2, 2));
	skill5Button->setScale(DESKTOP_UI_SCALE);

	item1Button->setScale(DESKTOP_UI_SCALE);
	item2Button->setScale(DESKTOP_UI_SCALE);
	item3Button->setScale(DESKTOP_UI_SCALE);
	item4Button->setScale(DESKTOP_UI_SCALE);

	// Ramen	Item
	item1Button->setPosition(Vec2(8, 8 + nAttackButton->getContentSize().height + skill1Button->getContentSize().height));
	// First 	Item (Speed Up & Stealth)
	item3Button->setPosition(Vec2(winWidth - skill1Button->getContentSize().width - 64, 2));
	// Second 	Item (変わり身の術)
	item4Button->setPosition(Vec2(winWidth - 95, 50));
	// Third 	Item (Trap)
	item2Button->setPosition(Vec2(winWidth - 44, 8 + nAttackButton->getContentSize().height + 8));
#endif

	// Set mask
	skill1Button->setMarkSprite("skill_freeze.png");
	skill2Button->setMarkSprite("skill_freeze.png");
	skill3Button->setMarkSprite("skill_freeze.png");
	skill4Button->setOugisMark();
	skill5Button->setOugisMark();

	item1Button->setMarkSprite("skill_freeze.png");
	item2Button->setMarkSprite("skill_freeze.png");
	item3Button->setMarkSprite("skill_freeze.png");
	item4Button->setMarkSprite("skill_freeze.png");

	// init gear
	updateGears();
	miniLayer = Layer::create();
	miniLayer->setAnchorPoint(Vec2(0, 0));
	miniLayer->setPosition(Vec2(winWidth - 112, winHeight - 38));

	for (auto tower : getGameLayer()->_TowerArray)
	{
		const char *path = "";
		MiniIcon *mi;
		if (tower->getGroup() == currentPlayer->getGroup())
			path = "tower_icon1.png";
		else
			path = "tower_icon2.png";
		mi = MiniIcon::create(path, false);
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(tower->getSpawnPoint());
		mi->setCharId(tower->getCharId());

		_towerIconArray.push_back(mi);
	}

	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isPlayerOrCom())
		{
			MiniIcon *mi;
			const char *path = "";
			if (player->isPlayer())
			{
				path = "player_icon.png";
			}
			else if (player->isCom())
			{
				if (player->isGuardian())
				{
					path = "guardian_icon.png";
				}
				else
				{
					if (player->getGroup() == currentPlayer->getGroup())
					{
						path = "com_icon.png";
					}
					else
					{
						path = "enemy_icon.png";
					}
				}
			}

			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}

	addChild(miniLayer, 500);
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	// Capture the new (inset) layout before applying any saved overrides.
	registerHudControls();
	applySavedHudLayout();
	initHUDEditMenu();

	_isInitPlayerHud = true;
}

namespace
{
	const char *const kHudLayoutSavedKey = "hudLayoutSaved";
	const char *const kHudLayoutKeyPrefix = "hudLayout_v1_";
	const float kHudDragPadding = 10.0f;
	const float kHudScreenMargin = 6.0f;

	Vec2 clampHudPosition(Node *node, const Vec2 &pos)
	{
		if (!node)
			return pos;

		const CCSize size = node->getContentSize();
		const float w = size.width * node->getScaleX();
		const float h = size.height * node->getScaleY();
		const Vec2 anchor = node->getAnchorPoint();

		const float minX = kHudScreenMargin + anchor.x * w;
		const float maxX = winSize.width - kHudScreenMargin - (1.0f - anchor.x) * w;
		const float minY = kHudScreenMargin + anchor.y * h;
		const float maxY = winSize.height - kHudScreenMargin - (1.0f - anchor.y) * h;

		return Vec2(MIN(MAX(pos.x, minX), maxX), MIN(MAX(pos.y, minY), maxY));
	}

	string hudKeyFor(const string &key, const char *axis)
	{
		return string(kHudLayoutKeyPrefix) + key + "." + axis;
	}
}

bool HudLayoutTouchHandler::ccTouchBegan(Touch *touch, Event *event)
{
	return _delegate && _delegate->onEditTouchBegan(touch);
}

void HudLayoutTouchHandler::ccTouchMoved(Touch *touch, Event *event)
{
	if (_delegate)
		_delegate->onEditTouchMoved(touch);
}

void HudLayoutTouchHandler::ccTouchEnded(Touch *touch, Event *event)
{
	if (_delegate)
		_delegate->onEditTouchEnded(touch);
}

void HudLayoutTouchHandler::ccTouchCancelled(Touch *touch, Event *event)
{
	if (_delegate)
		_delegate->onEditTouchEnded(touch);
}

void HudLayer::registerHudControls()
{
	_hudControlEntries.clear();

	// add() is the single guarded entry point: a control that failed to be
	// created (joystick on desktop, missing sprite frame, etc.) is skipped and
	// getPosition() is never called on a null pointer.
	auto add = [this](const char *key, Node *node)
	{
		if (!node)
			return;

		HudControlEntry entry;
		entry.key = key;
		entry.node = node;
		entry.defaultPos = node->getPosition();
		_hudControlEntries.push_back(entry);
	};

	add("joystick", _joyStick);
	add("attack", nAttackButton);
	add("dash", dashButton);
	add("skill1", skill1Button);
	add("skill2", skill2Button);
	add("skill3", skill3Button);
	add("skill4", skill4Button);
	add("skill5", skill5Button);
	add("item1", item1Button);
	add("item2", item2Button);
	add("item3", item3Button);
	add("item4", item4Button);
	add("gear1", gear1Button);
	add("gear2", gear2Button);
	add("gear3", gear3Button);
}

void HudLayer::applySavedHudLayout()
{
	auto ud = UserDefault::sharedUserDefault();
	if (!ud || !ud->getBoolForKey(kHudLayoutSavedKey, false))
		return;

	for (const auto &entry : _hudControlEntries)
	{
		// Stored pointers must still be valid before touching their position.
		if (!entry.node)
			continue;

		const string xKey = hudKeyFor(entry.key, "x");
		const string yKey = hudKeyFor(entry.key, "y");
		const Vec2 saved(ud->getFloatForKey(xKey.c_str(), entry.defaultPos.x),
						 ud->getFloatForKey(yKey.c_str(), entry.defaultPos.y));
		// clampHudPosition() also re-fits old saved coordinates to the current
		// (possibly fullscreen) window size.
		entry.node->setPosition(clampHudPosition(entry.node, saved));
	}
}

void HudLayer::storeHudLayout(bool useDefaults)
{
	auto ud = UserDefault::sharedUserDefault();
	if (!ud)
		return;

	for (const auto &entry : _hudControlEntries)
	{
		if (!entry.node)
			continue;

		const Vec2 pos = useDefaults ? entry.defaultPos : entry.node->getPosition();
		ud->setFloatForKey(hudKeyFor(entry.key, "x").c_str(), pos.x);
		ud->setFloatForKey(hudKeyFor(entry.key, "y").c_str(), pos.y);
	}
	ud->setBoolForKey(kHudLayoutSavedKey, true);
	ud->flush();
}

void HudLayer::initHUDEditMenu()
{
	if (hudEditMenu)
		return;

	// Fonts::Default is the project font (Fonts/1.fnt), the same one used by
	// dashLabel. A missing/invalid .fnt makes CCLabelBMFont::create() return
	// nullptr, so every label must be checked before it reaches a menu item.
	auto toggleLabel = CCLabelBMFont::create("EDIT HUD", Fonts::Default);
	if (!toggleLabel)
	{
		CCLOGERROR("Failed to create HUD edit label with font %s", Fonts::Default);
		return;
	}
	toggleLabel->setScale(0.35f);
	hudEditToggle = CCMenuItemLabel::create(toggleLabel, this, menu_selector(HudLayer::toggleHUDEdit));
	if (!hudEditToggle)
		return;
	hudEditToggle->setAnchorPoint(Vec2(0.5f, 0.5f));
	hudEditToggle->setPosition(Vec2(winSize.width / 2, winSize.height - 16));

	auto saveLabel = CCLabelBMFont::create("SAVE", Fonts::Default);
	if (saveLabel)
	{
		saveLabel->setScale(0.32f);
		hudEditSave = CCMenuItemLabel::create(saveLabel, this, menu_selector(HudLayer::saveHUDEdit));
		if (hudEditSave)
		{
			hudEditSave->setAnchorPoint(Vec2(0.5f, 0.5f));
			hudEditSave->setPosition(Vec2(winSize.width / 2 - 38, winSize.height - 40));
			hudEditSave->setVisible(false);
		}
	}

	auto resetLabel = CCLabelBMFont::create("RESET", Fonts::Default);
	if (resetLabel)
	{
		resetLabel->setScale(0.32f);
		hudEditReset = CCMenuItemLabel::create(resetLabel, this, menu_selector(HudLayer::resetHUDEdit));
		if (hudEditReset)
		{
			hudEditReset->setAnchorPoint(Vec2(0.5f, 0.5f));
			hudEditReset->setPosition(Vec2(winSize.width / 2 + 38, winSize.height - 40));
			hudEditReset->setVisible(false);
		}
	}

	// Build with an empty menu and add only non-null items. CCMenu::create()
	// with a null first item would misread the varargs and dereference null.
	hudEditMenu = CCMenu::create();
	if (!hudEditMenu)
		return;

	hudEditMenu->addChild(hudEditToggle);
	if (hudEditSave)
		hudEditMenu->addChild(hudEditSave);
	if (hudEditReset)
		hudEditMenu->addChild(hudEditReset);

	hudEditMenu->setPosition(Vec2(0, 0));
	// Above the drag delegate (-1000) so menu taps win over drag claims.
	hudEditMenu->setTouchPriority(-1001);
	addChild(hudEditMenu, 6000);
}

bool HudLayer::editMenuHitTest(Touch *touch)
{
	if (!hudEditMenu || !touch)
		return false;

	const Vec2 p = touch->getLocation();
	Ref *obj = nullptr;
	CCArray *items = hudEditMenu->getChildren();
	CCARRAY_FOREACH(items, obj)
	{
		auto item = static_cast<MenuItem *>(obj);
		if (item && item->isVisible() && item->isEnabled() && item->boundingBox().containsPoint(p))
			return true;
	}
	return false;
}

bool HudLayer::onEditTouchBegan(Touch *touch)
{
	if (!_isEditingHUD)
		return false;

	// Let the higher-priority menu own its own taps.
	if (editMenuHitTest(touch))
		return false;

	const Vec2 p = touch->getLocation();
	_draggingHudControl = nullptr;

	// Reverse order so the visually topmost registered control wins.
	for (auto it = _hudControlEntries.rbegin(); it != _hudControlEntries.rend(); ++it)
	{
		Node *node = it->node;
		if (!node || !node->isVisible())
			continue;

		CCRect rect = node->boundingBox();
		rect.origin.x -= kHudDragPadding;
		rect.origin.y -= kHudDragPadding;
		rect.size.width += kHudDragPadding * 2;
		rect.size.height += kHudDragPadding * 2;

		if (rect.containsPoint(p))
		{
			_draggingHudControl = node;
			_dragOffset = node->getPosition() - p;
			break;
		}
	}

	// Swallow every touch while editing so paused gameplay buttons never fire.
	return true;
}

void HudLayer::onEditTouchMoved(Touch *touch)
{
	if (!_isEditingHUD || !_draggingHudControl)
		return;

	_draggingHudControl->setPosition(clampHudPosition(_draggingHudControl, touch->getLocation() + _dragOffset));
}

void HudLayer::onEditTouchEnded(Touch *touch)
{
	if (!_isEditingHUD)
		return;

	_draggingHudControl = nullptr;
	// Persist immediately so a drag survives leaving the match or the app.
	storeHudLayout(false);
}

void HudLayer::enterHUDEdit()
{
	if (_isEditingHUD)
		return;

	_isEditingHUD = true;

	GameLayer *game = getGameLayer();
	_pauseFlagBeforeEdit = game ? game->_isPause : false;
	if (game && !_pauseFlagBeforeEdit)
	{
		CCArray *children = game->getChildren();
		Ref *obj = nullptr;
		CCARRAY_FOREACH(children, obj)
		{
			auto node = static_cast<Node *>(obj);
			if (node)
				node->pauseSchedulerAndActions();
		}
		game->pauseSchedulerAndActions();
		game->_isPause = true;
		_gamePausedByEdit = true;
	}

	if (hudEditToggle)
		hudEditToggle->setString("DONE");
	if (hudEditSave)
		hudEditSave->setVisible(true);
	if (hudEditReset)
		hudEditReset->setVisible(true);
}

void HudLayer::exitHUDEdit()
{
	if (!_isEditingHUD)
		return;

	_draggingHudControl = nullptr;
	storeHudLayout(false);

	if (_gamePausedByEdit)
	{
		GameLayer *game = getGameLayer();
		if (game)
		{
			CCArray *children = game->getChildren();
			Ref *obj = nullptr;
			CCARRAY_FOREACH(children, obj)
			{
				auto node = static_cast<Node *>(obj);
				if (node)
					node->resumeSchedulerAndActions();
			}
			game->resumeSchedulerAndActions();
			game->_isPause = _pauseFlagBeforeEdit;
		}
		_gamePausedByEdit = false;
	}

	_isEditingHUD = false;
	if (hudEditToggle)
		hudEditToggle->setString("EDIT HUD");
	if (hudEditSave)
		hudEditSave->setVisible(false);
	if (hudEditReset)
		hudEditReset->setVisible(false);
}

void HudLayer::toggleHUDEdit(Ref *sender)
{
	if (_isEditingHUD)
		exitHUDEdit();
	else
		enterHUDEdit();
}

void HudLayer::saveHUDEdit(Ref *sender)
{
	storeHudLayout(false);
	exitHUDEdit();
}

void HudLayer::resetHUDEdit(Ref *sender)
{
	// Writing the captured defaults as the current layout keeps reset persistent.
	storeHudLayout(true);
	applySavedHudLayout();
}

void HudLayer::addMapIcon()
{
	for (auto player : getGameLayer()->_CharacterArray)
	{
		if (player->isGuardian())
		{
			MiniIcon *mi;
			const char *path = "guardian_icon.png";
			mi = MiniIcon::create(path, true);
			mi->_delegate = miniLayer;
			miniLayer->addChild(mi);
			mi->updatePosition(player->getSpawnPoint());
			mi->setCharId(player->getCharId());
		}
	}
}

void HudLayer::updateGears()
{
	if (!gear1Button && !gear2Button && !gear3Button)
	{
		gear1Button = ActionButton::create("gearbg.png");
		gear1Button->setPosition(Vec2(0, winSize.height - 92));
		gear1Button->setDelegate(this);
		gear1Button->setCD(15000);
		gear1Button->setABType(GearBtn);

		gear1Button->setMarkSprite("gear_freeze.png");
		gear1Button->_gearType = GearType::None;
		addChild(gear1Button, 200);

		gear2Button = ActionButton::create("gearbg.png");
		gear2Button->setPosition(Vec2(35, winSize.height - 112));
		gear2Button->setDelegate(this);
		gear2Button->setCD(15000);
		gear2Button->_gearType = GearType::None;
		gear2Button->setABType(GearBtn);
		gear2Button->setMarkSprite("gear_freeze.png");

		addChild(gear2Button, 200);

		gear3Button = ActionButton::create("gearbg.png");
		gear3Button->setPosition(Vec2(70, winSize.height - 92));
		gear3Button->setCD(15000);
		gear3Button->setDelegate(this);
		gear3Button->_gearType = GearType::None;

		gear3Button->setABType(GearBtn);
		gear3Button->setMarkSprite("gear_freeze.png");
		addChild(gear3Button, 200);

		return;
	}

	int i = 0;
	for (auto gear : getGameLayer()->currentPlayer->getGearArray())
	{
		if (gear != gear1Button->_gearType && i == 0)
		{
			gear1Button->setGearType(gear);
		}
		else if (gear != gear2Button->_gearType && i == 1)
		{
			gear2Button->setGearType(gear);
		}
		else if (gear != gear3Button->_gearType && i == 2)
		{
			gear3Button->setGearType(gear);
		}

		if (gear == GearType::Gear06 && getItem2Button()->_gearType == GearType::None)
		{
			getItem2Button()->_gearType = gear;
			getItem2Button()->setVisible(true);
			getItem2Button()->_isLock = false;
		}
		else if (gear == GearType::Gear00 && getItem3Button()->_gearType == GearType::None)
		{
			getItem3Button()->_gearType = gear;
			getItem3Button()->_isLock = false;
			getItem3Button()->setVisible(true);
		}
		else if (gear == GearType::Gear03 && getItem4Button()->_gearType == GearType::None)
		{
			getItem4Button()->setVisible(true);
			getItem4Button()->_gearType = gear;
			getItem4Button()->_isLock = false;
		}

		i++;
	}
}

void HudLayer::setHPLose(float percent)
{
	RotateTo *ra = RotateTo::create(0.2f, -((1 - percent) * 180), -((1 - percent) * 180));
	status_hpbar->runAction(ra);

	uint32_t hp = getGameLayer()->currentPlayer->getHP();
	hpLabel->setString(to_cstr(hp));
}

void HudLayer::setCKRLose(bool isCRK2)
{
	if (!isCRK2)
	{
		if (skill4Button)
		{
			if (skill4Button->lockLabel1)
			{
				skill4Button->ougismarkSprite->setVisible(false);
				skill4Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill4Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill4Button->runAction(seq);
			}
			else
			{
				skill4Button->updateProgressMark();
			}
		}
	}
	else
	{
		if (skill5Button)
		{
			if (skill5Button->lockLabel1)
			{
				skill5Button->ougismarkSprite->setVisible(false);
				skill5Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill5Button));
				auto seq = newSequence(su, su->reverse(), call);
				skill5Button->runAction(seq);
			}
			else
			{
				skill5Button->updateProgressMark();
			}
		}
	}
}

void HudLayer::setEXPLose()
{
	int exp = getGameLayer()->currentPlayer->getEXP();
	int lvExp = (getGameLayer()->currentPlayer->getLV() - 1) * 500;
	float Percent = (exp - lvExp) / 500.0f * 100;
	if (Percent > 100)
		Percent = 100;

	// RotateTo* ra=RotateTo::create(0.2f,((1-Percent/100)*90),((1-Percent/100)*90));
	// status_expbar->runAction(ra);
	status_expbar->setPercentage((1 + Percent / 100) * 50);

	if (exp >= 2500)
	{
		status_expbar->setPercentage(100);
		expLabel->setString("Max");
	}
	else
	{
		expLabel->setString(format("{}%", (int)Percent).c_str());
	}
}

void HudLayer::setTowerState(int charId)
{
	for (auto mi : _towerIconArray)
	{
		if (mi->getCharId() == charId)
		{
			mi->updateState();
		}
	}
}

void HudLayer::setCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
}

bool HudLayer::offCoin(const char *value)
{
	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (tempCoin - to_int(value) >= 0)
	{
		tempCoin -= to_int(value);
		coinLabel->setString(to_cstr(tempCoin));
		getGameLayer()->currentPlayer->minusCoin(to_uint(value));
		return true;
	}
	else
	{
		return false;
	}
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	bool isDisplay = _reportListArray.empty();

	if (isDisplay)
	{
		float length;
		reportSprite = createReport(slayer, dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.0f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);
	}

	_reportListArray.push_back({
		.slayer = slayer,
		// .char1Id = charId,
		.dead = dead,
		.num = 1,
		.kills = killNum,
		.isDisplay = isDisplay,
	});
}

void HudLayer::setReportCache()
{
	reportSprite->removeFromParent();

	for (auto &data : _reportListArray)
	{
		if (data.isDisplay) // TODO: Improve performance
			continue;

		float length;
		reportSprite = createReport(data.slayer, data.dead, length);
		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.1f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		reportSprite->runAction(seq);

		if (data.dead != kRoleTower)
		{
			int num2 = 0;
			for (auto &data2 : _reportListArray)
			{
				if (data2.slayer == data.slayer &&
					data2.dead != kRoleTower &&
					// data2.charId == data.charId &&
					data2.isDisplay)
				{
					num2 += 1;
				}
			}

			if (num2 == 1)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 115));
				addChild(reportSPCSprite, 500);
				auto fn = FadeIn::create(0.8f);
				auto mv = MoveBy::create(0.8f, Vec2(0, 10));
				auto sp = Spawn::createWithTwoActions(fn, mv);
				auto delay2 = DelayTime::create(1.6f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
				auto seq2 = newSequence(sp, delay2, call2);
				reportSPCSprite->runAction(seq2);
			}
			else if (num2 >= 2)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				reportSPCSprite->setScale(2.0);
				reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
				addChild(reportSPCSprite, 500);
				auto st = ScaleTo::create(0.8f, 1.0f, 1.0f);
				auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
				auto seq2 = newSequence(st, call2);
				reportSPCSprite->runAction(seq2);

				auto sk = RepeatForever::create(CCShake::create(0.2f, 4));
				reportSPCSprite->runAction(sk);

				schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
			}
		}

		data.isDisplay = true;
		return;
	}

	_reportListArray.clear();
}

void HudLayer::setBuffDisplay(const char *buffName, float buffStayTime)
{
	// TODO: Display buff sprite
	return;

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	float scale = 0.35f;
#else
	float scale = 0.40f;
#endif

	auto buffSprite = Sprite::createWithSpriteFrameName(format("{}_{}.png", getGameLayer()->currentPlayer->getName(), buffName).c_str());
	if (buffSprite == nullptr)
		return;
	buffSprite->setAnchorPoint(Vec2(0, 0));
	buffSprite->setPosition(Vec2(8, item1Button->getPositionY() + 76 - 28 * _buffCount));
	if (buffStayTime != 0)
	{
		if (_buffCount == 0)
		{
			bcdLabel1 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel1->setScale(scale);
			bcdLabel1->setPosition(Vec2(5, 5));
			bcdLabel1->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel1);
			schedule(schedule_selector(HudLayer::updateBuffDisplay), 1.0f);
		}
		else
		{
			bcdLabel2 = CCLabelBMFont::create(to_cstr(buffStayTime), Fonts::Default);
			bcdLabel2->setScale(scale);
			bcdLabel2->setPosition(Vec2(5, 5));
			bcdLabel2->setAnchorPoint(Vec2(0.5, 0.5));
			buffSprite->addChild(bcdLabel2);
			schedule(schedule_selector(HudLayer::updateBuffDisplay2), 1.0f);
		}
	}

	auto delay = DelayTime::create(buffStayTime - 3);
	auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, buffSprite));
	auto seq = newSequence(delay, call);
	buffSprite->runAction(seq);
	buffSprite->setTag(0);

	addChild(buffSprite, 500);
	_buffCount++;
}

void HudLayer::updateBuffDisplay(float dt)
{
	if (bcdLabel1)
	{
		int bcdValue1 = to_int(bcdLabel1->getString());
		if (bcdValue1 > 0)
		{
			bcdLabel1->setString(to_cstr(bcdValue1 - 1));
		}
		else
		{
			bcdLabel1->removeFromParent();
			bcdLabel1 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::updateBuffDisplay2(float dt)
{
	if (bcdLabel2)
	{
		int bcdValue2 = to_int(bcdLabel2->getString());
		if (bcdValue2 > 0)
		{
			bcdLabel2->setString(to_cstr(bcdValue2 - 1));
		}
		else
		{
			bcdLabel2->removeFromParent();
			bcdLabel2 = nullptr;
			_buffCount--;
		}
	}
}

void HudLayer::clearBuffDisplay(Sprite *bs)
{
	if (bs->getTag() == 0)
	{
		auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, bs));
		auto delay = DelayTime::create(4.0f);
		bs->setTag(1);
		auto fade = FadeOut::create(0.5f);
		auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
		auto seq = newSequence(delay, call);
		bs->runAction(seq);
		bs->runAction(fadeseq);
	}
	else
	{
		bs->removeFromParent();
	}
}

void HudLayer::clearSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		reportSPCSprite->removeFromParent();
		reportSPCSprite = nullptr;
	}
}

void HudLayer::stopSPCReport()
{
	if (reportSPCSprite)
	{
		reportSPCSprite->stopAllActions();
		unschedule(schedule_selector(HudLayer::updateSPCReprot));
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
		reportSPCSprite->setScale(1.0f);
		auto delay = DelayTime::create(1.6f);
		auto call = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
		reportSPCSprite->runAction(newSequence(delay, call));
	}
}

void HudLayer::updateSPCReprot(float dt)
{
	if (reportSPCSprite)
	{
		reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
	}
}

Sprite *HudLayer::createSPCReport(uint32_t killNum, int num)
{
	bool isBrocast = false;
	if (UserDefault::sharedUserDefault()->getBoolForKey("isVoice"))
	{
		isBrocast = true;
	}

	if (num == 1)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("DoubleKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("KillingSpree_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Unstoppable_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_3.ogg");
		}
		else
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Godlike_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill2_4.ogg");
		}
	}
	else if (num == 2)
	{
		if (killNum < 10)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("TripeKill_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_1.ogg");
		}
		else if (killNum < 20)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Domination_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_2.ogg");
		}
		else if (killNum < 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Rampage_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_3.ogg");
		}
		else if (killNum >= 30)
		{
			reportSPCSprite = Sprite::createWithSpriteFrameName("Holyshit_rpf.png");
			if (isBrocast)
				SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill3_4.ogg");
		}
	}
	else
	{
		reportSPCSprite = Sprite::createWithSpriteFrameName("MonsterKill_rpf.png");
		if (isBrocast)
			SimpleAudioEngine::sharedEngine()->playEffect("Audio/Menu/kill4.ogg");
	}

	return reportSPCSprite;
}

Sprite *HudLayer::createReport(const string &slayer, const string &dead, float &length)
{
	Sprite *reportSprite = Sprite::create();

	Sprite *slain_p = Sprite::createWithSpriteFrameName(format("{}_rp.png", slayer).c_str());
	slain_p->setAnchorPoint(Vec2(0, 0.5f));
	slain_p->setPosition(Vec2(0, 0));
	reportSprite->addChild(slain_p);

	Sprite *slain_pf = Sprite::createWithSpriteFrameName(format("{}_rpf.png", slayer).c_str());
	slain_pf->setPosition(Vec2(slain_p->getContentSize().width, 0));
	slain_pf->setAnchorPoint(Vec2(0, 0.5f));
	reportSprite->addChild(slain_pf);

	Sprite *slain;
	if (dead != kRoleTower)
	{
		slain = Sprite::createWithSpriteFrameName("slain.png");
		reportSprite->addChild(slain);
	}
	else
	{
		slain = Sprite::createWithSpriteFrameName("destroy.png");
		reportSprite->addChild(slain);
	}
	slain->setAnchorPoint(Vec2(0, 0.5f));
	slain->setPosition(Vec2(slain_pf->getPositionX() + slain_pf->getContentSize().width, 0));

	Sprite *death_pf = Sprite::createWithSpriteFrameName(format("{}_rpf.png", dead).c_str());
	death_pf->setAnchorPoint(Vec2(0, 0.5f));
	death_pf->setPosition(Vec2(slain->getPositionX() + slain->getContentSize().width, 0));
	reportSprite->addChild(death_pf);
	Sprite *death_p;
	if (dead != kRoleTower)
	{
		death_p = Sprite::createWithSpriteFrameName(format("{}_rp.png", dead).c_str());
		death_p->setAnchorPoint(Vec2(0, 0.5f));
		death_p->setPosition(Vec2(death_pf->getPositionX() + death_pf->getContentSize().width, 0));
		reportSprite->addChild(death_p);
	}

	if (dead != kRoleTower)
	{
		length = slain_p->getContentSize().width + slain_pf->getContentSize().width + slain->getContentSize().width + death_pf->getContentSize().width + death_p->getContentSize().width;
	}
	else
	{
		length = slain_p->getContentSize().width + slain_pf->getContentSize().width + slain->getContentSize().width + death_pf->getContentSize().width;
	}

	return reportSprite;
}

void HudLayer::attackButtonClick(ABType type)
{
	getGameLayer()->attackButtonClick(type);
}

void HudLayer::dashButtonClick(Ref *sender)
{
	if (_isAllButtonLocked)
		return;

	auto player = getGameLayer()->currentPlayer;
	if (player)
		player->dash();
}

void HudLayer::gearButtonClick(GearType type)
{
	getGameLayer()->gearButtonClick(type);
}

void HudLayer::attackButtonRelease()
{
	getGameLayer()->attackButtonRelease();
}

void HudLayer::pauseButtonClick(Ref *sender)
{
	getGameLayer()->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	if (!_isAllButtonLocked)
	{
		getGameLayer()->onGear();
	}
}

bool HudLayer::getSkillFinish()
{
	return getGameLayer()->getSkillFinish();
}

bool HudLayer::getOugisEnable(bool isCKR2)
{
	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		return ckr >= 15000;
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		return ckr2 >= 25000;
	}
}

void HudLayer::costCKR(uint32_t value, bool isCKR2)
{
	if (!isCKR2)
	{
		uint32_t ckr = getGameLayer()->currentPlayer->getCKR();
		ckr = ckr >= value ? ckr - value : 0;

		getGameLayer()->currentPlayer->setCKR(ckr);
		setCKRLose(false);
	}
	else
	{
		uint32_t ckr2 = getGameLayer()->currentPlayer->getCKR2();
		ckr2 = ckr2 >= value ? ckr2 - value : 0;

		getGameLayer()->currentPlayer->setCKR2(ckr2);
		setCKRLose(true);
	}
}

void HudLayer::setOugis(const string &name, Group group)
{
	if (!ougisLayer)
	{
		Ref *pObject;
		CCArray *childArray = getChildren();
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = (Node *)pObject;
			object->pauseSchedulerAndActions();
		}

		ougisLayer = Layer::create();
		int startPosY = 0;
		int startPosX = 0;
		int endPosX = 0;
		Sprite *CutBg;
		const char *cutPath1;
		const char *cutPath2;
		if (getGameLayer()->playerGroup == Group::Konoha)
		{
			cutPath1 = "CutBg.png";
			cutPath2 = "CutBg2.png";
		}
		else
		{
			cutPath1 = "CutBg2.png";
			cutPath2 = "CutBg.png";
		}

		bool isKonohaGroup = group == Group::Konoha;
		if (isKonohaGroup)
		{
			startPosY = 0;
			startPosX = -48;
			endPosX = 0;
			CutBg = Sprite::createWithSpriteFrameName(cutPath1);
			CutBg->setAnchorPoint(Vec2(0, 0));
		}
		else
		{
			startPosY = winSize.height / 2;
			startPosX = winSize.width + 48;
			endPosX = winSize.width;
			CutBg = Sprite::createWithSpriteFrameName(cutPath2);
			CutBg->setFlipX(true);
			CutBg->setAnchorPoint(Vec2(1, 0.5f));
		}

		CutBg->setPosition(Vec2(startPosX, startPosY));
		CutBg->runAction(MoveTo::create(0.3f, Vec2(endPosX, startPosY)));
		ougisLayer->addChild(CutBg);

		Vector<SpriteFrame *> spriteFrames;
		for (int i = 1; i <= 8; i++)
		{
			auto frame = getSpriteFrame("CutLine_{:02d}.png", i);
			spriteFrames.pushBack(frame);
		}

		auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
		auto tempAction = Animate::create(tempAnimation);

		Sprite *CutLine = Sprite::createWithSpriteFrameName("CutLine_01.png");
		if (isKonohaGroup)
		{
			CutLine->setAnchorPoint(Vec2(0, 0));
			CutLine->setPosition(Vec2(-48, 0));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLine->setFlipX(true);
			CutLine->setAnchorPoint(Vec2(1, 0.5f));
			CutLine->setPosition(Vec2(winSize.width + 48, winSize.height / 2));
			CutLine->runAction(tempAction);
			CutLine->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2)));
		}

		ougisLayer->addChild(CutLine);

		Sprite *CutLineUP = Sprite::createWithSpriteFrameName("CutLineUP.png");
		if (isKonohaGroup)
		{
			CutLineUP->setAnchorPoint(Vec2(0, 0));
			CutLineUP->setPosition(Vec2(-48, 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(-1, 1)));
		}
		else
		{
			CutLineUP->setFlipX(true);
			CutLineUP->setAnchorPoint(Vec2(1, 0.5f));
			CutLineUP->setPosition(Vec2(winSize.width + 48, winSize.height / 2 + 2));
			CutLineUP->runAction(MoveTo::create(0.3f, Vec2(winSize.width + 1, winSize.height / 2 + 1)));
		}

		ougisLayer->addChild(CutLineUP);

		Sprite *CutIn = Sprite::createWithSpriteFrameName(format("{}_CutIn.png", name).c_str());
		if (isKonohaGroup)
		{
			CutIn->setAnchorPoint(Vec2(0, 0));
			CutIn->setPosition(Vec2(-200, 10));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(0, 10)));
		}
		else
		{
			CutIn->setAnchorPoint(Vec2(1, 0));
			CutIn->setPosition(Vec2(winSize.width + 200, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2));
			CutIn->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 + 10 - CutBg->getContentSize().height / 2)));
		}
		ougisLayer->addChild(CutIn);

		Sprite *CutLineDown = Sprite::createWithSpriteFrameName("CutLineDown.png");
		if (isKonohaGroup)
		{
			CutLineDown->setAnchorPoint(Vec2(0, 0));
			CutLineDown->setPosition(Vec2(-48, 0));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(0, 0)));
		}
		else
		{
			CutLineDown->setFlipX(true);
			CutLineDown->setAnchorPoint(Vec2(1, 0));
			CutLineDown->setPosition(Vec2(winSize.width + 48, winSize.height / 2 - CutBg->getContentSize().height / 2));
			CutLineDown->runAction(MoveTo::create(0.3f, Vec2(winSize.width, winSize.height / 2 - CutBg->getContentSize().height / 2)));
		}

		ougisLayer->addChild(CutLineDown);

		ougisLayer->setPosition(Vec2(0, 0));
		addChild(ougisLayer, -100);

		auto delay = DelayTime::create(1.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
		ougisLayer->runAction(newSequence(delay, call));
	}
}

void HudLayer::removeOugis()
{
	ougisLayer->removeFromParent();
	ougisLayer = nullptr;

	Ref *pObject;
	CCArray *childArray = getChildren();
	CCARRAY_FOREACH(childArray, pObject)
	{
		Node *object = (Node *)pObject;
		object->resumeSchedulerAndActions();
	}

	getGameLayer()->removeOugis();
}

void HudLayer::initSkillButtons()
{
	// TODO: For Ino ougi2 (Player can control other character's skills)
}

void HudLayer::setSkillButtons(bool isVisable)
{
	// skills
	skill1Button->setVisible(isVisable);
	skill2Button->setVisible(isVisable);
	skill3Button->setVisible(isVisable);
	skill4Button->setVisible(isVisable);
	skill5Button->setVisible(isVisable);
	// items
	item1Button->setVisible(isVisable);
	item2Button->setVisible(isVisable);
	item3Button->setVisible(isVisable);
	item4Button->setVisible(isVisable);
}

void HudLayer::updateSkillButtons()
{
	auto player = getGameLayer()->currentPlayer;
	if (!player)
		return;
	auto charName = player->getName();
	if (charName.length() == 0)
		return;

	// update avator
	auto avator = Sprite::createWithSpriteFrameName((charName + "_avator.png").c_str());
	if (avator)
		gearMenuSprite->setNormalImage(avator);

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	SpriteFrame *frame;

#define updateButtonInfo(index)                                                    \
	frame = cache->spriteFrameByName((charName + "_skill" #index ".png").c_str()); \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
			skill##index##Button->setDisplayFrame(frame);                          \
		skill##index##Button->setCD(player->_sAttackCD##index * 1000);             \
		skill##index##Button->_isColdChanged = true;                               \
	}

#define updateOugiButtonInfo(index)                                                \
	frame = cache->spriteFrameByName((charName + "_skill" #index ".png").c_str()); \
	if (skill##index##Button)                                                      \
	{                                                                              \
		if (frame != nullptr)                                                      \
			skill##index##Button->setDisplayFrame(frame);                          \
		skill##index##Button->_isColdChanged = true;                               \
	}

	updateButtonInfo(1);
	updateButtonInfo(2);
	updateButtonInfo(3);
	updateOugiButtonInfo(4);
	updateOugiButtonInfo(5);
	updateSpecialSkillButtons();
}

void HudLayer::updateSpecialSkillButtons()
{
	auto currentPlayer = getGameLayer()->currentPlayer;
	if (currentPlayer == nullptr)
	{
		CCLOGERROR("Current player is null.");
		return;
	}

	skill1Button->setDoubleSkill(currentPlayer->_sAttack1isDouble);
	skill2Button->setDoubleSkill(currentPlayer->_sAttack2isDouble);
	skill3Button->setDoubleSkill(currentPlayer->_sAttack3isDouble);
	skill1Button->setCD(currentPlayer->_sAttackCD1 * 1000);
	skill2Button->setCD(currentPlayer->_sAttackCD2 * 1000);
	skill3Button->setCD(currentPlayer->_sAttackCD3 * 1000);
	skill1Button->_isColdChanged = true;
	skill2Button->_isColdChanged = true;
	skill3Button->_isColdChanged = true;
	if (skill1Button->_isLock)
		skill1Button->unLock();
	if (skill2Button->_isLock)
		skill2Button->unLock();
	if (skill3Button->_isLock)
		skill3Button->unLock();
}

void HudLayer::resetSkillButtons()
{
	skill1Button->reset();
	skill2Button->reset();
	skill3Button->reset();
	skill4Button->reset();
	skill5Button->reset();
}
