#include <Geode/Geode.hpp>
#include <Geode/modify/GJGarageLayer.hpp>
#include <random>

using namespace geode::prelude;

static int randomInt(int from, int to) {
    static std::mt19937 gen(std::random_device{}());
    return std::uniform_int_distribution<int>(from, to)(gen);
}

// Случайный из открытых; если открытых нет, возвращает fallback
template <class F>
static int randomUnlocked(int from, int to, int fallback, F isUnlocked) {
    std::vector<int> ids;
    for (int i = from; i <= to; i++) {
        if (isUnlocked(i)) ids.push_back(i);
    }
    if (ids.empty()) return fallback;
    return ids[randomInt(0, static_cast<int>(ids.size()) - 1)];
}

static void randomizeIcons() {
    auto gm = GameManager::get();
    auto pick = [gm](IconType type, int current) {
        return randomUnlocked(1, gm->countForType(type), current, [gm, type](int id) {
            return gm->isIconUnlocked(id, type);
        });
    };
    auto set = [&](IconType type, auto setter) {
        (gm->*setter)(pick(type, gm->activeIconForType(type)));
    };
    set(IconType::Cube, &GameManager::setPlayerFrame);
    set(IconType::Ship, &GameManager::setPlayerShip);
    set(IconType::Ball, &GameManager::setPlayerBall);
    set(IconType::Ufo, &GameManager::setPlayerBird);
    set(IconType::Wave, &GameManager::setPlayerDart);
    set(IconType::Robot, &GameManager::setPlayerRobot);
    set(IconType::Spider, &GameManager::setPlayerSpider);
    set(IconType::Swing, &GameManager::setPlayerSwing);
    set(IconType::Jetpack, &GameManager::setPlayerJetpack);
}

static void randomizeColors() {
    auto gm = GameManager::get();
    gm->setPlayerColor(randomUnlocked(0, 106, 0, [gm](int id) {
        return gm->isColorUnlocked(id, UnlockType::Col1);
    }));
    gm->setPlayerColor2(randomUnlocked(0, 106, 3, [gm](int id) {
        return gm->isColorUnlocked(id, UnlockType::Col2);
    }));
}

static void refreshPreview(GJGarageLayer* layer) {
    auto gm = GameManager::get();
    auto player = layer->m_playerObject;
    if (!player) return;
    auto type = gm->m_playerIconType;
    player->updatePlayerFrame(gm->activeIconForType(type), type);
    player->setColor(gm->colorForIdx(gm->getPlayerColor()));
    player->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
}

// Окно с кнопками
class RandomPopup : public geode::Popup {
protected:
    GJGarageLayer* m_garage = nullptr;

    bool init(GJGarageLayer* garage) {
        if (!Popup::init(260.f, 190.f, "GJ_square02.png")) return false;
        m_garage = garage;
        this->setTitle("RANDOM ICONS");

        this->addButton("ICONS", 25.f, menu_selector(RandomPopup::onIcons));
        this->addButton("COLORS", -15.f, menu_selector(RandomPopup::onColors));
        this->addButton("ALL", -55.f, menu_selector(RandomPopup::onBoth));
        return true;
    }

    void addButton(char const* text, float y, SEL_MenuHandler handler) {
        auto button = CCMenuItemSpriteExtra::create(ButtonSprite::create(text), this, handler);
        m_buttonMenu->addChildAtPosition(button, Anchor::Center, {0.f, y});
    }

    void onIcons(CCObject*) {
        randomizeIcons();
        refreshPreview(m_garage);
    }

    void onColors(CCObject*) {
        randomizeColors();
        refreshPreview(m_garage);
    }

    void onBoth(CCObject*) {
        randomizeIcons();
        randomizeColors();
        refreshPreview(m_garage);
    }

public:
    static RandomPopup* create(GJGarageLayer* garage) {
        auto popup = new RandomPopup();
        if (popup->init(garage)) {
            popup->autorelease();
            return popup;
        }
        delete popup;
        return nullptr;
    }
};

// Табличка на верёвке под магазином
static CCNode* createSign() {
    auto sign = CCNode::create();
    sign->setContentSize({72.f, 50.f});

    for (float x : {20.f, 49.f}) {
        auto rope = CCLayerColor::create({120, 70, 30, 255}, 3.f, 16.f);
        rope->setPosition({x, 34.f});
        sign->addChild(rope);
    }

    auto plank = CCScale9Sprite::create("GJ_square01.png");
    plank->setContentSize({144.f, 76.f});
    plank->setScale(0.5f);
    plank->setPosition({36.f, 19.f});
    sign->addChild(plank);

    auto top = CCLabelBMFont::create("RANDOM", "bigFont.fnt");
    top->setScale(0.33f);
    top->setPosition({36.f, 27.f});
    sign->addChild(top);

    auto bottom = CCLabelBMFont::create("ICONS", "bigFont.fnt");
    bottom->setScale(0.4f);
    bottom->setPosition({36.f, 12.f});
    sign->addChild(bottom);

    return sign;
}

class $modify(RandomGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto menu = CCMenu::create();
        menu->setID("random-menu"_spr);
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto win = CCDirector::get()->getWinSize();
        CCPoint pos = {45.f, win.height - 110.f};
        if (auto shop = this->getChildByIDRecursive("shop-button")) {
            auto box = shop->boundingBox();
            auto world = shop->getParent()->convertToWorldSpace({box.getMidX(), box.getMinY()});
            pos = this->convertToNodeSpace(world);
            pos.y -= 22.f;
        }

        auto button = CCMenuItemSpriteExtra::create(
            createSign(), this, menu_selector(RandomGarageLayer::onRandomSign)
        );
        button->setPosition(pos);
        menu->addChild(button);
        return true;
    }

    void onRandomSign(CCObject*) {
        RandomPopup::create(this)->show();
    }
};
