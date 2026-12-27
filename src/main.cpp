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

// Копия таблички магазина с другой надписью
static CCSprite* createSign(CCSprite* shopSprite) {
    auto sign = CCSprite::createWithSpriteFrame(shopSprite->displayFrame());
    auto size = sign->getContentSize();

    // заплатка поверх надписи THE SHOP
    auto patch = CCScale9Sprite::create("square02b_001.png");
    patch->setColor({205, 110, 35});
    patch->setContentSize({120.f, 56.f});
    patch->setScale(0.5f);
    patch->setPosition({size.width / 2, size.height / 2 - 12.f});
    patch->setRotation(-10.f);
    sign->addChild(patch);

    char const* words[] = {"RANDOM", "ICONS"};
    for (int i = 0; i < 2; i++) {
        auto label = CCLabelBMFont::create(words[i], "bigFont.fnt");
        label->setColor({255, 235, 130});
        label->limitLabelWidth(104.f, 0.8f, 0.2f);
        label->setPosition({60.f, i == 0 ? 39.f : 16.f});
        patch->addChild(label);
    }

    return sign;
}

class $modify(RandomGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto shop = typeinfo_cast<CCMenuItemSpriteExtra*>(this->getChildByIDRecursive("shop-button"));
        if (!shop) return true;
        auto shopSprite = typeinfo_cast<CCSprite*>(shop->getNormalImage());
        if (!shopSprite) return true;

        auto menu = CCMenu::create();
        menu->setID("random-menu"_spr);
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        auto button = CCMenuItemSpriteExtra::create(
            createSign(shopSprite), this, menu_selector(RandomGarageLayer::onRandomSign)
        );
        button->setScale(shop->getScale());
        button->m_baseScale = shop->getScale();

        // в правой части экрана, симметрично магазину
        auto world = shop->getParent()->convertToWorldSpace(shop->getPosition());
        auto pos = this->convertToNodeSpace(world);
        auto win = CCDirector::get()->getWinSize();
        button->setPosition({win.width - pos.x, pos.y});
        menu->addChild(button);
        return true;
    }

    void onRandomSign(CCObject*) {
        RandomPopup::create(this)->show();
    }
};
