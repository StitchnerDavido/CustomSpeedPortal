#include <Geode/Geode.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>

using namespace geode::prelude;

class SpeedManager : public cocos2d::CCNode {
private:
    static SpeedManager* s_instance;
    float m_customSpeed = 1.0f;
    bool m_enabled = true;
    CCLabelBMFont* m_speedLabel = nullptr;
    CCLayer* m_displayLayer = nullptr;
    
public:
    static SpeedManager* get() {
        if (!s_instance) {
            s_instance = new SpeedManager();
            s_instance->init();
            s_instance->autorelease();
        }
        return s_instance;
    }
    
    bool init() {
        loadSettings();
        return true;
    }
    
    void loadSettings() {
        auto mod = Mod::get();
        m_customSpeed = static_cast<float>(mod->getSettingValue<double>("custom-speed").value_or(1.0));
        m_enabled = mod->getSettingValue<bool>("enabled").value_or(true);
    }
    
    void saveSettings() {
        auto mod = Mod::get();
        mod->setSettingValue("custom-speed", static_cast<double>(m_customSpeed));
        mod->setSettingValue("enabled", m_enabled);
    }
    
    void setSpeed(float speed) {
        m_customSpeed = std::clamp(speed, 0.1f, 20.0f);
        updateSpeedLabel();
        saveSettings();
    }
    
    float getSpeed() const {
        return m_customSpeed;
    }
    
    void setEnabled(bool enabled) {
        m_enabled = enabled;
        if (m_speedLabel) {
            m_speedLabel->setVisible(enabled);
        }
        saveSettings();
    }
    
    bool isEnabled() const {
        return m_enabled;
    }
    
    void updateSpeedLabel() {
        if (m_speedLabel && m_enabled) {
            std::string speedText;
            if (m_customSpeed >= 10.0f) {
                speedText = fmt::format("{:.0f}x", m_customSpeed);
            } else if (m_customSpeed >= 1.0f) {
                speedText = fmt::format("{:.1f}x", m_customSpeed);
            } else {
                speedText = fmt::format("{:.2f}x", m_customSpeed);
            }
            
            m_speedLabel->setString(speedText.c_str());
            
            if (m_customSpeed < 1.0f) {
                m_speedLabel->setColor({255, 100, 100});
            } else if (m_customSpeed < 4.0f) {
                m_speedLabel->setColor({255, 255, 100});
            } else if (m_customSpeed < 10.0f) {
                m_speedLabel->setColor({100, 255, 100});
            } else {
                m_speedLabel->setColor({100, 100, 255});
            }
        }
    }
    
    void createDisplay(CCLayer* layer) {
        if (!layer || !m_enabled) return;
        
        m_displayLayer = layer;
        m_speedLabel = CCLabelBMFont::create("1.0x", "bigFont.fnt");
        m_speedLabel->setPosition(80, 280);
        m_speedLabel->setScale(0.4f);
        m_speedLabel->setOpacity(200);
        m_speedLabel->setVisible(m_enabled);
        
        layer->addChild(m_speedLabel, 999);
        updateSpeedLabel();
    }
    
    void removeDisplay() {
        if (m_speedLabel && m_speedLabel->getParent()) {
            m_speedLabel->removeFromParent();
        }
        m_speedLabel = nullptr;
        m_displayLayer = nullptr;
    }
    
    void applySpeed(PlayerObject* player) {
        if (!m_enabled || !player || m_customSpeed == 1.0f) return;
        player->m_playerSpeed *= m_customSpeed;
        player->m_playerSpeed = std::clamp(player->m_playerSpeed, 0.01f, 100.0f);
    }
};

SpeedManager* SpeedManager::s_instance = nullptr;

class SpeedSettingsLayer : public FLAlertLayer {
protected:
    CCMenu* m_buttonMenu;
    Slider* m_speedSlider;
    CCLabelBMFont* m_speedValueLabel;
    
    bool setup() override {
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        
        auto bg = CCScale9Sprite::create("GJ_square01.png", {0, 0, 80, 80});
        bg->setContentSize({400.f, 280.f});
        bg->setPosition(winSize.width / 2, winSize.height / 2);
        this->addChild(bg, -1);
        
        auto title = CCLabelBMFont::create("Custom Speed Portal", "bigFont.fnt");
        title->setPosition(winSize.width / 2, winSize.height / 2 + 110);
        title->setScale(0.7f);
        this->addChild(title);
        
        m_buttonMenu = CCMenu::create();
        m_buttonMenu->setPosition(0, 0);
        this->addChild(m_buttonMenu);
        
        auto manager = SpeedManager::get();
        
        createToggle("Enabled", manager->isEnabled(),
            menu_selector(SpeedSettingsLayer::onToggleEnabled),
            {winSize.width / 2 - 140, winSize.height / 2 + 60});
        
        m_speedSlider = Slider::create(this, menu_selector(SpeedSettingsLayer::onSpeedChanged), 1.0f);
        m_speedSlider->setPosition(winSize.width / 2, winSize.height / 2 + 10);
        m_speedSlider->setValue((manager->getSpeed() - 0.1f) / 19.9f);
        m_buttonMenu->addChild(m_speedSlider);
        
        m_speedValueLabel = CCLabelBMFont::create("1.0x SPEED", "bigFont.fnt");
        m_speedValueLabel->setPosition(winSize.width / 2, winSize.height / 2 + 35);
        m_speedValueLabel->setScale(0.6f);
        m_speedValueLabel->setColor({255, 255, 100});
        this->addChild(m_speedValueLabel);
        
        auto resetBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Reset to 1x"),
            this,
            menu_selector(SpeedSettingsLayer::onReset)
        );
        resetBtn->setPosition(winSize.width / 2, winSize.height / 2 - 40);
        m_buttonMenu->addChild(resetBtn);
        
        auto closeBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png"),
            this,
            menu_selector(SpeedSettingsLayer::onClose)
        );
        closeBtn->setPosition(winSize.width / 2 + 180, winSize.height / 2 + 110);
        m_buttonMenu->addChild(closeBtn);
        
        this->setKeypadEnabled(true);
        return true;
    }
    
    void createToggle(const char* label, bool enabled, SEL_MenuHandler callback, CCPoint pos) {
        auto toggle = CCMenuItemToggler::createWithStandardSprites(this, callback, 0.8f);
        toggle->setPosition(pos);
        toggle->toggle(enabled);
        m_buttonMenu->addChild(toggle);
        
        auto labelText = CCLabelBMFont::create(label, "goldFont.fnt");
        labelText->setPosition(pos.x + 70, pos.y);
        labelText->setScale(0.5f);
        this->addChild(labelText);
    }
    
    void updateSpeedDisplay(float speed) {
        std::string speedText;
        if (speed >= 10.0f) {
            speedText = fmt::format("{:.0f}x SPEED", speed);
        } else if (speed >= 1.0f) {
            speedText = fmt::format("{:.1f}x SPEED", speed);
        } else {
            speedText = fmt::format("{:.2f}x SPEED", speed);
        }
        m_speedValueLabel->setString(speedText.c_str());
    }
    
    void onToggleEnabled(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        SpeedManager::get()->setEnabled(toggle->isOn());
    }
    
    void onSpeedChanged(CCObject* sender) {
        auto slider = static_cast<Slider*>(sender);
        float sliderValue = slider->getValue();
        float speed = 0.1f + (sliderValue * 19.9f);
        SpeedManager::get()->setSpeed(speed);
        updateSpeedDisplay(speed);
    }
    
    void onReset(CCObject*) {
        SpeedManager::get()->setSpeed(1.0f);
        m_speedSlider->setValue((1.0f - 0.1f) / 19.9f);
        updateSpeedDisplay(1.0f);
    }
    
    void onClose(CCObject*) {
        this->removeFromParentAndCleanup(true);
    }
    
    void keyBackClicked() override {
        onClose(nullptr);
    }
    
public:
    static SpeedSettingsLayer* create() {
        auto ret = new SpeedSettingsLayer();
        if (ret && ret->init(400.f, 280.f)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(PlayerObject) {
    void update(float dt) {
        PlayerObject::update(dt);
        if (PlayLayer::get()) {
            SpeedManager::get()->applySpeed(this);
        }
    }
};

class $modify(PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
        SpeedManager::get()->createDisplay(this);
        return true;
    }
    
    void onQuit() {
        SpeedManager::get()->removeDisplay();
        PlayLayer::onQuit();
    }
};

class $modify(PauseLayer) {
    bool init(bool isPause) {
        if (!PauseLayer::init(isPause)) return false;
        auto speedBtn = CCMenuItemSpriteExtra::create(
            CCSprite::createWithSpriteFrameName("GJ_speedBtn_001.png"),
            this,
            menu_selector(PauseLayer_mod::onSpeedSettings)
        );
        speedBtn->setScale(0.8f);
        
        if (auto menu = this->getChildByID("right-button-menu")) {
            menu->addChild(speedBtn);
            menu->updateLayout();
        }
        return true;
    }
    
    void onSpeedSettings(CCObject*) {
        auto settings = SpeedSettingsLayer::create();
        settings->setZOrder(999);
        CCDirector::sharedDirector()->getRunningScene()->addChild(settings);
    }
};

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        SpeedManager::get()->loadSettings();
        
        auto speedBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Speed"),
            this,
            menu_selector(MenuLayer_mod::onSpeedSettings)
        );
        
        if (auto rightMenu = this->getChildByID("right-side-menu")) {
            rightMenu->addChild(speedBtn);
            rightMenu->updateLayout();
        }
        return true;
    }
    
    void onSpeedSettings(CCObject*) {
        auto settings = SpeedSettingsLayer::create();
        settings->setZOrder(999);
        CCDirector::sharedDirector()->getRunningScene()->addChild(settings);
    }
};

$on_mod(Loaded) {
    log::info("⚡ Custom Speed Portal Mod loaded!");
    auto mod = Mod::get();
    mod->addSetting<Setting>("enabled", true, "Enabled");
    mod->addSetting<Setting>("custom-speed", 1.0, "Speed Multiplier", 0.1, 20.0, 0.1);
    SpeedManager::get()->loadSettings();
}
