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

class $modify(RandomGarageLayer, GJGarageLayer) {
    bool init() {
        if (!GJGarageLayer::init()) return false;

        auto menu = CCMenu::create();
        menu->setID("random-menu"_spr);
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 10);

        // ставим кнопки под кнопкой магазина
        auto win = CCDirector::get()->getWinSize();
        CCPoint pos = {40.f, win.height - 100.f};
        if (auto shop = this->getChildByIDRecursive("shop-button")) {
            auto world = shop->getParent()->convertToWorldSpace(shop->getPosition());
            pos = this->convertToNodeSpace(world);
            pos.y -= 45.f;
        }

        this->addButton(menu, "ICONS", pos, menu_selector(RandomGarageLayer::onIcons));
        this->addButton(menu, "COLORS", {pos.x, pos.y - 28.f}, menu_selector(RandomGarageLayer::onColors));
        this->addButton(menu, "ALL", {pos.x, pos.y - 56.f}, menu_selector(RandomGarageLayer::onBoth));
        return true;
    }

    void addButton(CCMenu* menu, char const* text, CCPoint pos, SEL_MenuHandler handler) {
        auto sprite = ButtonSprite::create(text);
        sprite->setScale(0.5f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, handler);
        button->setPosition(pos);
        menu->addChild(button);
    }

    void onIcons(CCObject*) {
        this->randomizeIcons();
        this->refreshPreview();
    }

    void onColors(CCObject*) {
        this->randomizeColors();
        this->refreshPreview();
    }

    void onBoth(CCObject*) {
        this->randomizeIcons();
        this->randomizeColors();
        this->refreshPreview();
    }

    void randomizeIcons() {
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

    void randomizeColors() {
        auto gm = GameManager::get();
        gm->setPlayerColor(randomUnlocked(0, 106, 0, [gm](int id) {
            return gm->isColorUnlocked(id, UnlockType::Col1);
        }));
        gm->setPlayerColor2(randomUnlocked(0, 106, 3, [gm](int id) {
            return gm->isColorUnlocked(id, UnlockType::Col2);
        }));
    }

    void refreshPreview() {
        auto gm = GameManager::get();
        if (!m_playerObject) return;
        auto type = gm->m_playerIconType;
        m_playerObject->updatePlayerFrame(gm->activeIconForType(type), type);
        m_playerObject->setColor(gm->colorForIdx(gm->getPlayerColor()));
        m_playerObject->setSecondColor(gm->colorForIdx(gm->getPlayerColor2()));
    }
};
