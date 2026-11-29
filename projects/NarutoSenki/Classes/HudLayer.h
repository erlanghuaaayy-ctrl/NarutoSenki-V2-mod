#pragma once
#include "ActionButton.h"
#include "JoyStick.h"

#define DESKTOP_UI_SCALE 0.8f
#define DESKTOP_UI_MASK_SCALE 0.8f + 0.04f

class HudLayer;

// One draggable HUD control. defaultPos is captured right after the layout is
// created so "Reset" can always restore a sane, non-overlapping arrangement.
struct HudControlEntry
{
	string key;
	Node *node = nullptr;
	Vec2 defaultPos;
};

// Targeted delegate with a higher priority than every existing HUD control so
// touches can be claimed for drag & drop before buttons/joystick consume them.
//
// IMPORTANT: cocos2d-x 2.x CCTouchHandler::initWithDelegate() does
//     dynamic_cast<CCObject*>(delegate)->retain()
// without a null check. A class derived from CCTouchDelegate alone is NOT a
// CCObject, so registering it crashed with SIGSEGV as soon as HudLayer entered
// the match scene (the loading -> arena transition). Deriving from CCObject as
// well makes the dispatcher's cast (and retain/release lifecycle) valid.
class HudLayoutTouchHandler : public CCObject, public CCTouchDelegate
{
public:
	HudLayer *_delegate = nullptr;

	bool ccTouchBegan(Touch *touch, Event *event);
	void ccTouchMoved(Touch *touch, Event *event);
	void ccTouchEnded(Touch *touch, Event *event);
	void ccTouchCancelled(Touch *touch, Event *event);
};

class MiniIcon : public Sprite
{
public:
	MiniIcon();
	~MiniIcon();

	bool init(const char *szImage, bool isNotification);

	PROP(int, _charId, CharId);

	void updateMap(Ref *sender);
	void updateState();
	void updatePosition(Vec2 location);

	static MiniIcon *create(const char *szImage, bool isNotification);

	Layer *_delegate = nullptr;
};

struct ReportData
{
	string slayer;
	string dead;
	int char1Id = 0;
	uint32_t num = 0;
	uint32_t kills = 0;

	bool isDisplay = false;
};

class HudLayer : public Layer
{
public:
	HudLayer();

	Sprite *status_bar;
	Sprite *status_hpbar;
	Sprite *status_hpMark;
	ProgressTimer *status_expbar;

	ActionButton *nAttackButton;
	ActionButton *skill1Button;
	ActionButton *skill2Button;
	ActionButton *skill3Button;
	ActionButton *skill4Button;
	ActionButton *skill5Button;

	ActionButton *item1Button;
	PROP_PTR(ActionButton, item2Button, Item2Button);
	PROP_PTR(ActionButton, item3Button, Item3Button);
	PROP_PTR(ActionButton, item4Button, Item4Button);

	MenuItemSprite *gearMenuSprite;
	MenuItemSprite *dashButton;
	Menu *dashMenu;
	ActionButton *gear1Button;
	ActionButton *gear2Button;
	ActionButton *gear3Button;
	Sprite *reportSprite;
	Sprite *reportSPCSprite;

	int _buffCount = 0;

	CCLabelBMFont *hpLabel;
	CCLabelBMFont *expLabel;

	CCLabelBMFont *coinLabel;
	CCLabelBMFont *killLabel;
	CCLabelBMFont *deadLabel;

	CCLabelBMFont *KonoLabel;
	CCLabelBMFont *AkaLabel;

	CCLabelBMFont *gameClock;
	Menu *pauseNenu;
	Menu *gearMenu;

	Layer *miniLayer;
	JoyStick *_joyStick;

	Texture2D *texUI;
	SpriteBatchNode *uiBatch;

	void setHPLose(float percent);
	void setCKRLose(bool isCRK2);
	void setEXPLose();

	void initHeroInterface();
	void attackButtonClick(ABType type);
	void dashButtonClick(Ref *sender);
	void gearButtonClick(GearType type);
	void attackButtonRelease();
	void pauseButtonClick(Ref *sender);
	void gearButtonClick(Ref *sender);
	void setReport(const string &slayer, const string &dead, uint32_t killNum);
	void setReportCache();
	void setBuffDisplay(const char *buffName, float buffStayTime);
	void clearSPCReport();
	void clearBuffDisplay(Sprite *bs);

	void update(float dt);
	void updateBuffDisplay(float dt);
	void updateBuffDisplay2(float dt);
	void stopSPCReport();
	void updateSPCReprot(float dt);
	void setTowerState(int charId);
	void playGameOpeningAnimation();

	CCLabelBMFont *bcdLabel1;
	CCLabelBMFont *bcdLabel2;

	void JoyStickRelease();
	void JoyStickUpdate(Vec2 direction);
	Sprite *openingSprite;

	Sprite *createReport(const string &slayer, const string &dead, float &length);
	Sprite *createSPCReport(uint32_t killNum, int num);

	bool getSkillFinish();
	bool getOugisEnable(bool isCKR2);

	Layer *ougisLayer;
	void setOugis(const string &name, Group group);
	void removeOugis();

	bool _isAllButtonLocked;

	// ---- HUD layout editor -------------------------------------------------
	bool _isEditingHUD = false;
	CCMenu *hudEditMenu = nullptr;
	// Cocos2d-x 2.x class name: there is no v3-style MenuItemLabel alias in
	// Utils/CCDeprecated.h, so use the real CC-prefixed type here.
	// "EDIT HUD" lives in the pause menu; this item is only the in-editor DONE
	// button and stays hidden during normal gameplay.
	CCMenuItemLabel *hudEditDone = nullptr;
	CCMenuItemLabel *hudEditSave = nullptr;
	CCMenuItemLabel *hudEditReset = nullptr;
	// Owned here: allocated once in onEnter(), removed from the dispatcher and
	// deleted in onExit() before Layer::onExit() runs.
	HudLayoutTouchHandler *_hudEditHandler = nullptr;

	void toggleHUDEdit(Ref *sender);
	void saveHUDEdit(Ref *sender);
	void resetHUDEdit(Ref *sender);
	void enterHUDEdit();
	void exitHUDEdit();

	bool onEditTouchBegan(Touch *touch);
	void onEditTouchMoved(Touch *touch);
	void onEditTouchEnded(Touch *touch);

	void addMapIcon();

	void costCKR(uint32_t value, bool isCKR2);
	void setCoin(const char *value);
	bool offCoin(const char *value);

	bool init();

	void updateGears();
	void initGearButton(const string &charName);

	void initSkillButtons();
	void setSkillButtons(bool isVisable);
	void updateSkillButtons();
	void updateSpecialSkillButtons();
	void resetSkillButtons();

	CREATE_FUNC(HudLayer);

private:
	void onEnter();
	void onExit();

	bool _isInitPlayerHud = false;
	vector<ReportData> _reportListArray;
	vector<MiniIcon *> _towerIconArray;

	vector<HudControlEntry> _hudControlEntries;
	Node *_draggingHudControl = nullptr;
	Vec2 _dragOffset;
	bool _gamePausedByEdit = false;
	bool _pauseFlagBeforeEdit = false;

	void initHUDEditMenu();
	void registerHudControls();
	void applySavedHudLayout();
	void storeHudLayout(bool useDefaults);
	void syncHudOverlays(Node *node);
	bool editMenuHitTest(Touch *touch);
};
