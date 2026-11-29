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

	if (!szImage || !initWithSpriteFrameName(szImage))
	{
		CCLOGERROR("Missing mini icon frame: %s", szImage ? szImage : "<null>");
		return false;
	}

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
	auto poster = dynamic_cast<CharacterBase *>(sender);
	if (!poster)
		return;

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
	if (frame)
		setDisplayFrame(frame);
}

void MiniIcon::updatePosition(Vec2 location)
{
	int x = floor(location.x / 32);
	int y = floor(location.y / 32) * 5;

	setPosition(Vec2(x, y));
	if (GameLayer *game = getGameLayer())
		game->reorderChild(this, 500);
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
	hudEditDone = nullptr;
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
	// CCTouchHandler retains the delegate in cocos2d-x 2.x, so the handler must
	// be a CCObject (see HudLayer.h) and must be balanced with release(), not
	// delete. Create/register exactly one handler; onExit() releases its ref.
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
				// Nothing can dispatch the delegate; release our own reference
				// so the handler is destroyed immediately.
				_hudEditHandler->_delegate = nullptr;
				_hudEditHandler->release();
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

		// Drop the back-pointer before any pending dispatcher callback can run.
		_hudEditHandler->_delegate = nullptr;

		// removeDelegate() releases the dispatcher's retain (possibly deferred
		// while touches are being dispatched); release() balances the retain we
		// created above. The handler deletes itself once both refs are gone.
		_hudEditHandler->release();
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
	if (!texUI)
	{
		CCLOGERROR("UI.png is missing; HUD cannot be created");
		return false;
	}

	// TODO: Remove batch node when upgrading to cocos2d-x V4
	uiBatch = SpriteBatchNode::createWithTexture(texUI);
	if (!uiBatch)
	{
		CCLOGERROR("Failed to create HUD SpriteBatchNode");
		return false;
	}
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
	if (!gearMenu)
	{
		CCLOGERROR("Failed to create gear menu");
		return;
	}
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
		if (frame)
			spriteFrames.pushBack(frame);
		i += 1;
	}

	if (spriteFrames.empty())
		return;

	auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
	if (!tempAnimation)
		return;
	auto tempAction = Animate::create(tempAnimation);
	if (!tempAction)
		return;

	openingSprite = Sprite::createWithSpriteFrameName("gameStart_001.png");
	if (!openingSprite)
	{
		CCLOGERROR("Missing gameStart_001.png sprite frame");
		return;
	}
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

	// The layout editor setup must always run LAST, after every UI node has
	// been created and added.  Keeping it in one lambda also makes every early
	// "missing asset" exit below leave the HUD in a consistent state.
	auto finalize = [this]()
	{
		registerHudControls();
		applySavedHudLayout();
		initHUDEditMenu();
		_isInitPlayerHud = true;
	};

	auto game = getGameLayer();
	if (!game)
	{
		CCLOGERROR("GameLayer is not available during HUD init");
		finalize();
		return;
	}

#if DEBUG || CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID || CC_TARGET_PLATFORM == CC_PLATFORM_IOS
	mScaleX = winWidth / 570;
	mScaleY = winHeight / 320;
	// init the joyStick
	_joyStick = JoyStick::create();
	if (_joyStick)
	{
		// Slightly inset from the lower-left corner so the base is not clipped on
		// wide screens (the saved layout, when present, overrides this below).
		_joyStick->setPosition(Vec2(mScaleX * 40, mScaleY * 28));
		_joyStick->setDelegate(this);
		if (uiBatch)
			uiBatch->addChild(_joyStick);
	}
	else
	{
		CCLOGERROR("Failed to create JoyStick");
	}
#endif

	// produce status bar
	status_bar = Sprite::createWithSpriteFrameName("status_bar_bg.png");
	if (status_bar && uiBatch)
	{
		status_bar->setAnchorPoint(Vec2(0, 0));
		status_bar->setPosition(Vec2(0, winHeight - status_bar->getContentSize().height));
		uiBatch->addChild(status_bar);
	}
	else
	{
		status_bar = nullptr;
		CCLOGERROR("Missing status_bar_bg.png sprite frame");
	}

	status_hpbar = Sprite::createWithSpriteFrameName("status_hpbar.png");
	if (status_hpbar)
	{
		status_hpbar->setPosition(Vec2(53, winHeight - 54));
		addChild(status_hpbar, 40);
	}

	status_hpMark = Sprite::createWithSpriteFrameName("status_hpMark.png");
	if (status_hpMark)
	{
		status_hpMark->setAnchorPoint(Vec2(0, 0));
		status_hpMark->setPosition(Vec2(54, winHeight - 105));
		addChild(status_hpMark, 45);
	}

	Sprite *tmpSprite = Sprite::createWithSpriteFrameName("status_ckrbar.png");
	if (tmpSprite)
	{
		status_expbar = ProgressTimer::create(tmpSprite);
		if (status_expbar)
		{
			status_expbar->setType(kCCProgressTimerTypeRadial);
			status_expbar->setPercentage(0);
			status_expbar->setReverseDirection(true);
			status_expbar->setPosition(Vec2(54, winHeight - 54));
			addChild(status_expbar, 50);
		}
	}
	Sprite *pauseSprite = Sprite::createWithSpriteFrameName("minimap_bg.png");
	if (pauseSprite)
	{
		MenuItem *menu_button = MenuItemSprite::create(pauseSprite, nullptr, nullptr, this, menu_selector(HudLayer::pauseButtonClick));
		if (menu_button)
		{
			menu_button->setAnchorPoint(Vec2(1, 1));
			pauseNenu = Menu::create(menu_button, nullptr);
			if (pauseNenu)
			{
				pauseNenu->setPosition(Vec2(winWidth, winHeight));
				addChild(pauseNenu);
			}
		}
	}

	Sprite *killIcon = Sprite::createWithSpriteFrameName("kill_icon.png");
	if (killIcon)
	{
		killIcon->setAnchorPoint(Vec2(0, 1));
		killIcon->setPosition(Vec2(winWidth - 114, winHeight - 46));
		addChild(killIcon, 5000);
	}

	killLabel = CCLabelBMFont::create("0", Fonts::Default);
	if (killLabel)
	{
		killLabel->setScale(0.26f);
		killLabel->setAnchorPoint(Vec2(0, 1));
		const float killX = killIcon ? killIcon->getPositionX() + killIcon->getContentSize().width / 2 + 5 : winWidth - 100;
		killLabel->setPosition(Vec2(killX, winHeight - 56));
		addChild(killLabel, 5001);
	}

	Sprite *deadIcon = Sprite::createWithSpriteFrameName("dead_icon.png");
	if (deadIcon)
	{
		deadIcon->setAnchorPoint(Vec2(0, 1));
		deadIcon->setPosition(Vec2(winWidth - 114 + 26, winHeight - 47));
		addChild(deadIcon, 5000);
	}

	deadLabel = CCLabelBMFont::create("0", Fonts::Default);
	if (deadLabel)
	{
		deadLabel->setScale(0.26f);
		deadLabel->setAnchorPoint(Vec2(0, 1));
		const float deadX = deadIcon ? deadIcon->getPositionX() + deadIcon->getContentSize().width / 2 + 5 : winWidth - 74;
		deadLabel->setPosition(Vec2(deadX, winHeight - 56));
		addChild(deadLabel, 5001);
	}

	KonoLabel = CCLabelBMFont::create("0", Fonts::Blue);
	if (KonoLabel)
		KonoLabel->setScale(0.35f);

	AkaLabel = CCLabelBMFont::create("0", Fonts::Red);
	if (AkaLabel)
		AkaLabel->setScale(0.35f);

	if (game->playerGroup == Group::Konoha)
	{
		if (KonoLabel && AkaLabel)
		{
			KonoLabel->setAnchorPoint(Vec2(1, 1));
			AkaLabel->setAnchorPoint(Vec2(0, 1));
			KonoLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
			AkaLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
		}
	}
	else
	{
		if (KonoLabel && AkaLabel)
		{
			AkaLabel->setAnchorPoint(Vec2(1, 1));
			KonoLabel->setAnchorPoint(Vec2(0, 1));
			AkaLabel->setPosition(Vec2(winWidth - 42, winHeight - 46));
			KonoLabel->setPosition(Vec2(winWidth - 32, winHeight - 46));
		}
	}

	if (KonoLabel)
		addChild(KonoLabel, 5000);
	if (AkaLabel)
		addChild(AkaLabel, 5000);
	auto hengLabel = CCLabelBMFont::create(":", Fonts::Default);
	if (hengLabel)
	{
		hengLabel->setScale(0.5f);
		hengLabel->setAnchorPoint(Vec2(0.5f, 1));
		hengLabel->setPosition(Vec2(winWidth - 37, (KonoLabel ? KonoLabel->getPositionY() : winHeight - 46) + 2));
		addChild(hengLabel, 5000);
	}

	auto currentPlayer = game->currentPlayer;
	if (!currentPlayer)
	{
		CCLOGERROR("Current player is not ready during HUD init");
		finalize();
		return;
	}
	auto currCharName = currentPlayer->getName();
	initGearButton(currCharName);

	hpLabel = CCLabelBMFont::create(currentPlayer->getHP_Value().asString().c_str(), Fonts::Default);
	if (hpLabel)
	{
		hpLabel->setScale(0.35f);
		hpLabel->setPosition(Vec2(0, winHeight - 54));
		hpLabel->setAnchorPoint(Vec2(0, 0));
		addChild(hpLabel, 5000);
	}

	int exp = currentPlayer->getEXP() - ((currentPlayer->getLV() - 1) * 500) / 500;
	expLabel = CCLabelBMFont::create(format("{}%", exp).c_str(), Fonts::Default);
	if (expLabel)
	{
		expLabel->setScale(0.35f);
		expLabel->setPosition(Vec2(94, winHeight - 54));
		expLabel->setAnchorPoint(Vec2(0.5f, 0));
		addChild(expLabel, 5000);
	}

	gameClock = CCLabelBMFont::create("00:00", Fonts::Default);
	if (gameClock)
	{
		gameClock->setAnchorPoint(Vec2(0.5f, 0));
		gameClock->setScale(0.4f);
		gameClock->setPosition(Vec2(mScaleX * 25, 0));
		addChild(gameClock, 5000);
	}

	coinLabel = CCLabelBMFont::create(currentPlayer->getCoin_Value().asString().c_str(), Fonts::Arial);
	if (coinLabel)
	{
		coinLabel->setAnchorPoint(Vec2(0, 0));
		coinLabel->setPosition(Vec2(121, winHeight - 61));
		addChild(coinLabel, 5000);
	}

	// Every UI node is registered through this helper so a failed create()
	// can never be dereferenced later in this function. The generic reference
	// also supports RefPtr-backed fields (item2/3/4) without dropping their
	// retain/release semantics.
	auto initButton = [this](auto &button, const string &frame, ABType type)
	{
		button = ActionButton::create(frame);
		if (!button)
		{
			CCLOGERROR("Failed to create action button: %s", frame.c_str());
			return;
		}
		button->setDelegate(this);
		button->setABType(type);
		if (uiBatch)
			uiBatch->addChild(button);
	};

	// init NATTACK Button
	initButton(nAttackButton, "n_attack.png", NAttack);

	// Universal Dash button: bottom-right cluster, beside the attack button.
	// Reuses an existing UI frame so no new asset/packer entry is needed.
	auto dashSprite = Sprite::createWithSpriteFrameName("item2.png");
	if (dashSprite)
	{
		// Let MenuItemSprite opacity dim the DASH label together with the frame.
		dashSprite->setCascadeOpacityEnabled(true);
		auto dashLabel = CCLabelBMFont::create("DASH", Fonts::Default);
		if (dashLabel)
		{
			dashLabel->setScale(0.35f);
			dashLabel->setAnchorPoint(Vec2(0.5f, 0.5f));
			dashLabel->setPosition(Vec2(dashSprite->getContentSize().width / 2,
										dashSprite->getContentSize().height / 2));
			dashSprite->addChild(dashLabel, 1);
		}
		dashButton = MenuItemSprite::create(dashSprite, dashSprite, this, menu_selector(HudLayer::dashButtonClick));
		if (dashButton)
		{
			dashButton->setAnchorPoint(Vec2(0, 0));
			dashMenu = Menu::create(dashButton, nullptr);
			if (dashMenu)
			{
				dashMenu->setPosition(Vec2(0, 0));
				// Handle touches before the ActionButton delegates (-50).
				dashMenu->setTouchPriority(-60);
				addChild(dashMenu, 1000);
			}
		}
	}
	else
	{
		CCLOGERROR("Missing item2.png frame for dash button");
	}

	// init SKIll Button
	initButton(skill1Button, currCharName + "_skill1.png", SKILL1);
	initButton(skill2Button, currCharName + "_skill2.png", SKILL2);
	initButton(skill3Button, currCharName + "_skill3.png", SKILL3);
	initButton(skill4Button, currCharName + "_skill4.png", OUGIS1);
	initButton(skill5Button, currCharName + "_skill5.png", OUGIS2);

	// init Item
	initButton(item1Button, "item1.png", Item1);
	if (item1Button)
	{
		item1Button->setCD(game->_isHardCoreGame ? 5000 : 3000);
		item1Button->_cost = "50";
	}

	initButton(item2Button, "item2.png", GearItem);
	if (item2Button)
	{
		item2Button->setCD(15000);
		item2Button->_gearType = GearType::None;
		item2Button->_isLock = true;
		item2Button->setVisible(false);
	}

	initButton(item3Button, "item3.png", GearItem);
	if (item3Button)
	{
		item3Button->setCD(15000);
		item3Button->_gearType = GearType::None;
		item3Button->_isLock = true;
		item3Button->setVisible(false);
	}

	initButton(item4Button, "item4.png", GearItem);
	if (item4Button)
	{
		item4Button->setCD(15000);
		item4Button->_gearType = GearType::None;
		item4Button->_isLock = true;
		item4Button->setVisible(false);
	}

	// All remaining layout code dereferences these controls directly.  If any
	// required frame failed to load, stop here and still register what exists.
	if (!nAttackButton || !skill1Button || !skill2Button || !skill3Button ||
		!skill4Button || !skill5Button || !item1Button || !item2Button ||
		!item3Button || !item4Button)
	{
		CCLOGERROR("Incomplete HUD controls; skipping layout customisation");
		finalize();
		return;
	}

#if (CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID) || (CC_TARGET_PLATFORM == CC_PLATFORM_IOS)
	// Extra inner margin keeps every control comfortably reachable instead of
	// hugging the physical screen edges on wide devices.
	const float edgeInset = 14.0f;
	const float bottomInset = 14.0f;

	nAttackButton->setPosition(Vec2(winWidth - 60 - edgeInset, 8 + bottomInset));
	// Keep clear of the attack/skill cluster in the bottom-right corner.
	if (dashButton)
	{
		dashButton->setPosition(Vec2(winWidth - 65 - edgeInset, 145 + bottomInset));
		dashButton->setScale(0.75f);
		dashButton->setOpacity(255);
	}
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
	if (dashButton)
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
	if (!miniLayer)
	{
		CCLOGERROR("Failed to create mini map layer");
		finalize();
		return;
	}
	miniLayer->setAnchorPoint(Vec2(0, 0));
	miniLayer->setPosition(Vec2(winWidth - 112, winHeight - 38));

	for (auto tower : game->_TowerArray)
	{
		if (!tower)
			continue;
		const char *path = tower->getGroup() == currentPlayer->getGroup() ? "tower_icon1.png" : "tower_icon2.png";
		MiniIcon *mi = MiniIcon::create(path, false);
		if (!mi)
			continue;
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(tower->getSpawnPoint());
		mi->setCharId(tower->getCharId());

		_towerIconArray.push_back(mi);
	}

	for (auto player : game->_CharacterArray)
	{
		if (!player || !player->isPlayerOrCom())
			continue;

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
				path = player->getGroup() == currentPlayer->getGroup() ? "com_icon.png" : "enemy_icon.png";
			}
		}

		MiniIcon *mi = MiniIcon::create(path, true);
		if (!mi)
			continue;
		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(player->getSpawnPoint());
		mi->setCharId(player->getCharId());
	}

	addChild(miniLayer, 500);
	// Call after all addChild functions
	// thats can make ActionButton::setLock -> setMask work
	updateSpecialSkillButtons();

	// LAST: capture the layout and let the drag editor see the final nodes.
	finalize();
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
		// LV2/LV4 lock labels and the other ougis decorations are siblings, so
		// restore them together with the button.
		syncHudOverlays(entry.node);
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
	// The gameplay-time "EDIT HUD" button was moved into PauseLayer so it no
	// longer sits above the kill banner. This item is only the DONE button
	// used while the editor owns the pause.
	auto doneLabel = CCLabelBMFont::create("DONE", Fonts::Default);
	if (!doneLabel)
	{
		CCLOGERROR("Failed to create HUD edit label with font %s", Fonts::Default);
		return;
	}
	doneLabel->setScale(0.35f);
	hudEditDone = CCMenuItemLabel::create(doneLabel, this, menu_selector(HudLayer::toggleHUDEdit));
	if (!hudEditDone)
		return;
	hudEditDone->setAnchorPoint(Vec2(0.5f, 0.5f));
	hudEditDone->setPosition(Vec2(winSize.width / 2, winSize.height - 16));
	hudEditDone->setVisible(false);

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

	hudEditMenu->addChild(hudEditDone);
	if (hudEditSave)
		hudEditMenu->addChild(hudEditSave);
	if (hudEditReset)
		hudEditMenu->addChild(hudEditReset);

	hudEditMenu->setPosition(Vec2(0, 0));
	// Above the drag delegate (-1000) so menu taps win over drag claims.
	hudEditMenu->setTouchPriority(-1001);
	hudEditMenu->setVisible(false);
	addChild(hudEditMenu, 6000);
}

void HudLayer::syncHudOverlays(Node *node)
{
	// ActionButton::setPosition() already does this via virtual dispatch; the
	// explicit call makes the drag/saved-layout paths self-documenting and
	// covers any control moved without going through setPosition(Vec2).
	if (ActionButton *button = dynamic_cast<ActionButton *>(node))
		button->syncOverlayPositions();
}

bool HudLayer::editMenuHitTest(Touch *touch)
{
	if (!hudEditMenu || !touch || !hudEditMenu->isVisible())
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
	// Keep the lock label glued to the skill button while it is being dragged.
	syncHudOverlays(_draggingHudControl);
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

	if (hudEditDone)
	{
		hudEditDone->setString("DONE");
		hudEditDone->setVisible(true);
	}
	if (hudEditMenu)
		hudEditMenu->setVisible(true);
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
	if (hudEditDone)
		hudEditDone->setVisible(false);
	if (hudEditMenu)
		hudEditMenu->setVisible(false);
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
	GameLayer *game = getGameLayer();
	if (!game || !miniLayer)
		return;

	for (auto player : game->_CharacterArray)
	{
		if (!player || !player->isGuardian())
			continue;

		MiniIcon *mi = MiniIcon::create("guardian_icon.png", true);
		if (!mi)
			continue;

		mi->_delegate = miniLayer;
		miniLayer->addChild(mi);
		mi->updatePosition(player->getSpawnPoint());
		mi->setCharId(player->getCharId());
	}
}

void HudLayer::updateGears()
{
	auto createGearButton = [this](ActionButton *&button, const Vec2 &position)
	{
		button = ActionButton::create("gearbg.png");
		if (!button)
		{
			CCLOGERROR("Failed to create gear button");
			return;
		}

		button->setPosition(position);
		button->setDelegate(this);
		button->setCD(15000);
		button->setABType(GearBtn);
		button->setMarkSprite("gear_freeze.png");
		button->_gearType = GearType::None;
		addChild(button, 200);
	};

	if (!gear1Button && !gear2Button && !gear3Button)
	{
		createGearButton(gear1Button, Vec2(0, winSize.height - 92));
		createGearButton(gear2Button, Vec2(35, winSize.height - 112));
		createGearButton(gear3Button, Vec2(70, winSize.height - 92));
		return;
	}

	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer)
		return;

	int i = 0;
	for (auto gear : game->currentPlayer->getGearArray())
	{
		if (i == 0 && gear1Button && gear != gear1Button->_gearType)
		{
			gear1Button->setGearType(gear);
		}
		else if (i == 1 && gear2Button && gear != gear2Button->_gearType)
		{
			gear2Button->setGearType(gear);
		}
		else if (i == 2 && gear3Button && gear != gear3Button->_gearType)
		{
			gear3Button->setGearType(gear);
		}

		if (gear == GearType::Gear06)
		{
			ActionButton *item = getItem2Button();
			if (item && item->_gearType == GearType::None)
			{
				item->_gearType = gear;
				item->setVisible(true);
				item->_isLock = false;
			}
		}
		else if (gear == GearType::Gear00)
		{
			ActionButton *item = getItem3Button();
			if (item && item->_gearType == GearType::None)
			{
				item->_gearType = gear;
				item->_isLock = false;
				item->setVisible(true);
			}
		}
		else if (gear == GearType::Gear03)
		{
			ActionButton *item = getItem4Button();
			if (item && item->_gearType == GearType::None)
			{
				item->setVisible(true);
				item->_gearType = gear;
				item->_isLock = false;
			}
		}

		i++;
	}
}

void HudLayer::setHPLose(float percent)
{
	if (status_hpbar)
	{
		RotateTo *ra = RotateTo::create(0.2f, -((1 - percent) * 180), -((1 - percent) * 180));
		if (ra)
			status_hpbar->runAction(ra);
	}

	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer || !hpLabel)
		return;

	uint32_t hp = game->currentPlayer->getHP();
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
				if (skill4Button->ougismarkSprite)
					skill4Button->ougismarkSprite->setVisible(false);
				skill4Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill4Button));
				auto seq = newSequence(su, su->reverse(), call);
				if (seq)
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
				if (skill5Button->ougismarkSprite)
					skill5Button->ougismarkSprite->setVisible(false);
				skill5Button->_isMarkVisable = false;
				auto su = ScaleBy::create(0.2f, 1.1f);
				auto call = CallFunc::create(std::bind(&ActionButton::setProgressMark, skill5Button));
				auto seq = newSequence(su, su->reverse(), call);
				if (seq)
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
	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer || !status_expbar || !expLabel)
		return;

	int exp = game->currentPlayer->getEXP();
	int lvExp = (game->currentPlayer->getLV() - 1) * 500;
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
		if (mi && mi->getCharId() == charId)
		{
			mi->updateState();
		}
	}
}

void HudLayer::setCoin(const char *value)
{
	if (!coinLabel || !value)
		return;

	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl) + to_int(value);
	coinLabel->setString(to_cstr(tempCoin));
}

bool HudLayer::offCoin(const char *value)
{
	if (!coinLabel || !value)
		return false;

	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer)
		return false;

	auto cl = coinLabel->getString();
	int tempCoin = to_int(cl);
	if (tempCoin - to_int(value) >= 0)
	{
		tempCoin -= to_int(value);
		coinLabel->setString(to_cstr(tempCoin));
		game->currentPlayer->minusCoin(to_uint(value));
		return true;
	}
	return false;
}

void HudLayer::setReport(const string &slayer, const string &dead, uint32_t killNum)
{
	bool isDisplay = _reportListArray.empty();

	if (isDisplay)
	{
		float length = 0.0f;
		reportSprite = createReport(slayer, dead, length);
		if (reportSprite)
		{
			reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
			addChild(reportSprite, 500);

			auto su = ScaleBy::create(0.2f, 1.0f);
			auto delay = DelayTime::create(2.0f);
			auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
			auto seq = newSequence(su, su->reverse(), delay, call);
			if (seq)
				reportSprite->runAction(seq);
		}
		else
		{
			// Missing report frames must not turn into a null dereference.
			// Leave the entry pending so setReportCache() can retry later.
			isDisplay = false;
		}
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
	if (reportSprite)
	{
		reportSprite->removeFromParent();
		reportSprite = nullptr;
	}

	for (auto &data : _reportListArray)
	{
		if (data.isDisplay) // TODO: Improve performance
			continue;

		float length = 0.0f;
		reportSprite = createReport(data.slayer, data.dead, length);
		if (!reportSprite)
			continue;

		reportSprite->setPosition(Vec2(winSize.width / 2 - length / 2, winSize.height - 80));
		addChild(reportSprite, 500);

		auto su = ScaleBy::create(0.2f, 1.1f);
		auto delay = DelayTime::create(2.0f);
		auto call = CallFunc::create(std::bind(&HudLayer::setReportCache, this));
		auto seq = newSequence(su, su->reverse(), delay, call);
		if (seq)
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
					reportSPCSprite = nullptr;
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				if (reportSPCSprite)
				{
					reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 115));
					addChild(reportSPCSprite, 500);
					auto fn = FadeIn::create(0.8f);
					auto mv = MoveBy::create(0.8f, Vec2(0, 10));
					auto sp = Spawn::createWithTwoActions(fn, mv);
					auto delay2 = DelayTime::create(1.6f);
					auto call2 = CallFunc::create(std::bind(&HudLayer::clearSPCReport, this));
					auto seq2 = newSequence(sp, delay2, call2);
					if (seq2)
						reportSPCSprite->runAction(seq2);
				}
			}
			else if (num2 >= 2)
			{
				if (reportSPCSprite)
				{
					reportSPCSprite->stopAllActions();
					reportSPCSprite->removeFromParent();
					reportSPCSprite = nullptr;
				}
				reportSPCSprite = createSPCReport(data.kills, num2);
				if (reportSPCSprite)
				{
					reportSPCSprite->setScale(2.0);
					reportSPCSprite->setPosition(Vec2(winSize.width / 2, winSize.height - 105));
					addChild(reportSPCSprite, 500);
					auto st = ScaleTo::create(0.8f, 1.0f, 1.0f);
					auto call2 = CallFunc::create(std::bind(&HudLayer::stopSPCReport, this));
					auto seq2 = newSequence(st, call2);
					if (seq2)
						reportSPCSprite->runAction(seq2);

					auto shake = CCShake::create(0.2f, 4);
					if (shake)
						reportSPCSprite->runAction(RepeatForever::create(shake));

					schedule(schedule_selector(HudLayer::updateSPCReprot), 0.2f);
				}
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

	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer || !buffName || !item1Button)
		return;

	auto buffSprite = Sprite::createWithSpriteFrameName(format("{}_{}.png", game->currentPlayer->getName(), buffName).c_str());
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
	if (!bs)
		return;

	if (bs->getTag() == 0)
	{
		auto call = CallFunc::create(std::bind(&HudLayer::clearBuffDisplay, this, bs));
		auto delay = DelayTime::create(4.0f);
		bs->setTag(1);
		auto fade = FadeOut::create(0.5f);
		auto fadeseq = RepeatForever::create(newSequence(fade, fade->reverse()));
		auto seq = newSequence(delay, call);
		if (seq)
			bs->runAction(seq);
		if (fadeseq)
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
	reportSPCSprite = nullptr;

	auto ud = UserDefault::sharedUserDefault();
	bool isBrocast = ud && ud->getBoolForKey("isVoice");
	if (isBrocast && !SimpleAudioEngine::sharedEngine())
		isBrocast = false;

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
	length = 0.0f;

	Sprite *reportSprite = Sprite::create();
	if (!reportSprite)
		return nullptr;

	Sprite *slain_p = Sprite::createWithSpriteFrameName(format("{}_rp.png", slayer).c_str());
	if (!slain_p)
		return nullptr;
	slain_p->setAnchorPoint(Vec2(0, 0.5f));
	slain_p->setPosition(Vec2(0, 0));
	reportSprite->addChild(slain_p);

	Sprite *slain_pf = Sprite::createWithSpriteFrameName(format("{}_rpf.png", slayer).c_str());
	if (!slain_pf)
		return nullptr;
	slain_pf->setPosition(Vec2(slain_p->getContentSize().width, 0));
	slain_pf->setAnchorPoint(Vec2(0, 0.5f));
	reportSprite->addChild(slain_pf);

	Sprite *slain = Sprite::createWithSpriteFrameName(dead != kRoleTower ? "slain.png" : "destroy.png");
	if (!slain)
		return nullptr;
	slain->setAnchorPoint(Vec2(0, 0.5f));
	slain->setPosition(Vec2(slain_pf->getPositionX() + slain_pf->getContentSize().width, 0));
	reportSprite->addChild(slain);

	Sprite *death_pf = Sprite::createWithSpriteFrameName(format("{}_rpf.png", dead).c_str());
	if (!death_pf)
		return nullptr;
	death_pf->setAnchorPoint(Vec2(0, 0.5f));
	death_pf->setPosition(Vec2(slain->getPositionX() + slain->getContentSize().width, 0));
	reportSprite->addChild(death_pf);

	Sprite *death_p = nullptr;
	if (dead != kRoleTower)
	{
		death_p = Sprite::createWithSpriteFrameName(format("{}_rp.png", dead).c_str());
		if (!death_p)
			return nullptr;
		death_p->setAnchorPoint(Vec2(0, 0.5f));
		death_p->setPosition(Vec2(death_pf->getPositionX() + death_pf->getContentSize().width, 0));
		reportSprite->addChild(death_p);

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
	if (GameLayer *game = getGameLayer())
		game->attackButtonClick(type);
}

void HudLayer::dashButtonClick(Ref *sender)
{
	if (_isAllButtonLocked)
		return;

	GameLayer *game = getGameLayer();
	if (game && game->currentPlayer)
		game->currentPlayer->dash();
}

void HudLayer::gearButtonClick(GearType type)
{
	if (GameLayer *game = getGameLayer())
		game->gearButtonClick(type);
}

void HudLayer::attackButtonRelease()
{
	if (GameLayer *game = getGameLayer())
		game->attackButtonRelease();
}

void HudLayer::pauseButtonClick(Ref *sender)
{
	if (GameLayer *game = getGameLayer())
		game->onPause();
}

void HudLayer::gearButtonClick(Ref *sender)
{
	if (!_isAllButtonLocked)
	{
		if (GameLayer *game = getGameLayer())
			game->onGear();
	}
}

bool HudLayer::getSkillFinish()
{
	GameLayer *game = getGameLayer();
	return game ? game->getSkillFinish() : false;
}

bool HudLayer::getOugisEnable(bool isCKR2)
{
	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer)
		return false;

	if (!isCKR2)
		return game->currentPlayer->getCKR() >= 15000;

	return game->currentPlayer->getCKR2() >= 25000;
}

void HudLayer::costCKR(uint32_t value, bool isCKR2)
{
	GameLayer *game = getGameLayer();
	if (!game || !game->currentPlayer)
		return;

	if (!isCKR2)
	{
		uint32_t ckr = game->currentPlayer->getCKR();
		ckr = ckr >= value ? ckr - value : 0;

		game->currentPlayer->setCKR(ckr);
		setCKRLose(false);
	}
	else
	{
		uint32_t ckr2 = game->currentPlayer->getCKR2();
		ckr2 = ckr2 >= value ? ckr2 - value : 0;

		game->currentPlayer->setCKR2(ckr2);
		setCKRLose(true);
	}
}

void HudLayer::setOugis(const string &name, Group group)
{
	if (ougisLayer)
		return;

	GameLayer *game = getGameLayer();
	if (!game)
		return;

	ougisLayer = Layer::create();
	if (!ougisLayer)
	{
		CCLOGERROR("Failed to create ougis layer");
		return;
	}

	CCArray *childArray = getChildren();
	if (childArray)
	{
		Ref *pObject = nullptr;
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = dynamic_cast<Node *>(pObject);
			if (object)
				object->pauseSchedulerAndActions();
		}
	}

	const bool playerIsKonoha = game->playerGroup == Group::Konoha;
	const char *cutPath1 = playerIsKonoha ? "CutBg.png" : "CutBg2.png";
	const char *cutPath2 = playerIsKonoha ? "CutBg2.png" : "CutBg.png";
	const bool isKonohaGroup = group == Group::Konoha;

	int startPosY = 0;
	int startPosX = 0;
	int endPosX = 0;
	Sprite *CutBg = Sprite::createWithSpriteFrameName(isKonohaGroup ? cutPath1 : cutPath2);
	if (CutBg)
	{
		if (isKonohaGroup)
		{
			startPosY = 0;
			startPosX = -48;
			endPosX = 0;
			CutBg->setAnchorPoint(Vec2(0, 0));
		}
		else
		{
			startPosY = winSize.height / 2;
			startPosX = winSize.width + 48;
			endPosX = winSize.width;
			CutBg->setFlipX(true);
			CutBg->setAnchorPoint(Vec2(1, 0.5f));
		}

		CutBg->setPosition(Vec2(startPosX, startPosY));
		auto move = MoveTo::create(0.3f, Vec2(endPosX, startPosY));
		if (move)
			CutBg->runAction(move);
		ougisLayer->addChild(CutBg);
	}
	const float cutBgHeight = CutBg ? CutBg->getContentSize().height : 0.0f;

	Vector<SpriteFrame *> spriteFrames;
	for (int i = 1; i <= 8; i++)
	{
		auto frame = getSpriteFrame("CutLine_{:02d}.png", i);
		if (frame)
			spriteFrames.pushBack(frame);
	}

	Animate *tempAction = nullptr;
	if (!spriteFrames.empty())
	{
		auto tempAnimation = Animation::createWithSpriteFrames(spriteFrames, 0.1f);
		if (tempAnimation)
			tempAction = Animate::create(tempAnimation);
	}

	if (Sprite *CutLine = Sprite::createWithSpriteFrameName("CutLine_01.png"))
	{
		if (isKonohaGroup)
		{
			CutLine->setAnchorPoint(Vec2(0, 0));
			CutLine->setPosition(Vec2(-48, 0));
		}
		else
		{
			CutLine->setFlipX(true);
			CutLine->setAnchorPoint(Vec2(1, 0.5f));
			CutLine->setPosition(Vec2(winSize.width + 48, winSize.height / 2));
		}
		if (tempAction)
			CutLine->runAction(tempAction);
		auto move = MoveTo::create(0.3f, isKonohaGroup ? Vec2(0, 0) : Vec2(winSize.width, winSize.height / 2));
		if (move)
			CutLine->runAction(move);
		ougisLayer->addChild(CutLine);
	}

	if (Sprite *CutLineUP = Sprite::createWithSpriteFrameName("CutLineUP.png"))
	{
		if (isKonohaGroup)
		{
			CutLineUP->setAnchorPoint(Vec2(0, 0));
			CutLineUP->setPosition(Vec2(-48, 2));
		}
		else
		{
			CutLineUP->setFlipX(true);
			CutLineUP->setAnchorPoint(Vec2(1, 0.5f));
			CutLineUP->setPosition(Vec2(winSize.width + 48, winSize.height / 2 + 2));
		}
		auto move = MoveTo::create(0.3f, isKonohaGroup ? Vec2(-1, 1) : Vec2(winSize.width + 1, winSize.height / 2 + 1));
		if (move)
			CutLineUP->runAction(move);
		ougisLayer->addChild(CutLineUP);
	}

	if (Sprite *CutIn = Sprite::createWithSpriteFrameName(format("{}_CutIn.png", name).c_str()))
	{
		if (isKonohaGroup)
		{
			CutIn->setAnchorPoint(Vec2(0, 0));
			CutIn->setPosition(Vec2(-200, 10));
		}
		else
		{
			CutIn->setAnchorPoint(Vec2(1, 0));
			CutIn->setPosition(Vec2(winSize.width + 200, winSize.height / 2 + 10 - cutBgHeight / 2));
		}
		auto move = MoveTo::create(0.3f, isKonohaGroup ? Vec2(0, 10) : Vec2(winSize.width, winSize.height / 2 + 10 - cutBgHeight / 2));
		if (move)
			CutIn->runAction(move);
		ougisLayer->addChild(CutIn);
	}

	if (Sprite *CutLineDown = Sprite::createWithSpriteFrameName("CutLineDown.png"))
	{
		if (isKonohaGroup)
		{
			CutLineDown->setAnchorPoint(Vec2(0, 0));
			CutLineDown->setPosition(Vec2(-48, 0));
		}
		else
		{
			CutLineDown->setFlipX(true);
			CutLineDown->setAnchorPoint(Vec2(1, 0));
			CutLineDown->setPosition(Vec2(winSize.width + 48, winSize.height / 2 - cutBgHeight / 2));
		}
		auto move = MoveTo::create(0.3f, isKonohaGroup ? Vec2(0, 0) : Vec2(winSize.width, winSize.height / 2 - cutBgHeight / 2));
		if (move)
			CutLineDown->runAction(move);
		ougisLayer->addChild(CutLineDown);
	}

	ougisLayer->setPosition(Vec2(0, 0));
	addChild(ougisLayer, -100);

	auto delay = DelayTime::create(1.0f);
	auto call = CallFunc::create(std::bind(&HudLayer::removeOugis, this));
	auto seq = newSequence(delay, call);
	if (seq)
		ougisLayer->runAction(seq);
}

void HudLayer::removeOugis()
{
	if (ougisLayer)
	{
		ougisLayer->removeFromParent();
		ougisLayer = nullptr;
	}

	CCArray *childArray = getChildren();
	if (childArray)
	{
		Ref *pObject = nullptr;
		CCARRAY_FOREACH(childArray, pObject)
		{
			Node *object = dynamic_cast<Node *>(pObject);
			if (object)
				object->resumeSchedulerAndActions();
		}
	}

	if (GameLayer *game = getGameLayer())
		game->removeOugis();
}

void HudLayer::initSkillButtons()
{
	// TODO: For Ino ougi2 (Player can control other character's skills)
}

void HudLayer::setSkillButtons(bool isVisable)
{
	// skills
	if (skill1Button) skill1Button->setVisible(isVisable);
	if (skill2Button) skill2Button->setVisible(isVisable);
	if (skill3Button) skill3Button->setVisible(isVisable);
	if (skill4Button) skill4Button->setVisible(isVisable);
	if (skill5Button) skill5Button->setVisible(isVisable);
	// items
	if (item1Button) item1Button->setVisible(isVisable);
	ActionButton *item2 = getItem2Button();
	ActionButton *item3 = getItem3Button();
	ActionButton *item4 = getItem4Button();
	if (item2) item2->setVisible(isVisable);
	if (item3) item3->setVisible(isVisable);
	if (item4) item4->setVisible(isVisable);
}

void HudLayer::updateSkillButtons()
{
	GameLayer *game = getGameLayer();
	auto player = game ? game->currentPlayer : nullptr;
	if (!player)
		return;
	auto charName = player->getName();
	if (charName.length() == 0)
		return;

	// update avator
	auto avator = Sprite::createWithSpriteFrameName((charName + "_avator.png").c_str());
	if (avator && gearMenuSprite)
		gearMenuSprite->setNormalImage(avator);

	auto cache = SpriteFrameCache::sharedSpriteFrameCache();
	if (!cache)
		return;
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
	GameLayer *game = getGameLayer();
	auto currentPlayer = game ? game->currentPlayer : nullptr;
	if (currentPlayer == nullptr)
	{
		CCLOGERROR("Current player is null.");
		return;
	}

	if (skill1Button)
	{
		skill1Button->setDoubleSkill(currentPlayer->_sAttack1isDouble);
		skill1Button->setCD(currentPlayer->_sAttackCD1 * 1000);
		skill1Button->_isColdChanged = true;
		if (skill1Button->_isLock)
			skill1Button->unLock();
	}

	if (skill2Button)
	{
		skill2Button->setDoubleSkill(currentPlayer->_sAttack2isDouble);
		skill2Button->setCD(currentPlayer->_sAttackCD2 * 1000);
		skill2Button->_isColdChanged = true;
		if (skill2Button->_isLock)
			skill2Button->unLock();
	}

	if (skill3Button)
	{
		skill3Button->setDoubleSkill(currentPlayer->_sAttack3isDouble);
		skill3Button->setCD(currentPlayer->_sAttackCD3 * 1000);
		skill3Button->_isColdChanged = true;
		if (skill3Button->_isLock)
			skill3Button->unLock();
	}
}

void HudLayer::resetSkillButtons()
{
	if (skill1Button) skill1Button->reset();
	if (skill2Button) skill2Button->reset();
	if (skill3Button) skill3Button->reset();
	if (skill4Button) skill4Button->reset();
	if (skill5Button) skill5Button->reset();
}
