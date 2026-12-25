#include "../../Client/LayoutModule.hpp"
#include "../../Client/FloatSliderModule.hpp"
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/UILayer.hpp>
#include "../../GUI/StartposSwitcherUI.hpp"
#include "../Utils/PlayLayer.hpp"

using namespace geode::prelude;

class StartposSwitcher : public Module
{
    public:
        MODULE_SETUP(StartposSwitcher)
        {
            setID("startpos-switcher");
            setDefaultEnabled(true);
            setCategory("Level");
            setPriority(5);
        }
};

class StartposSwitcherLayout : public LayoutModule
{
    public:
        MODULE_SETUP(StartposSwitcherLayout)
        {
            setID("startpos-switcher/layout");
            setPriority(1);
            setDefaults(Anchor::Bottom, ccp(0, 35));
            
            addOption("scale", "scale", 1.0f, 0.0f, 1.0f);
            addOption("opacity", "opacity", 0.8f, 0.0f, 1.0f);

            setPreviewNode([]{
                auto node = StartposSwitcherUI::create(nullptr, false);
                node->regularOpacity = 0.5f;
                return node;
            });
        }
};

class StartposSwitcherPercentage : public Module
{
    public:
        MODULE_SETUP(StartposSwitcherPercentage)
        {
            setID("startpos-switcher/use-percentage");
            setPriority(2);
        }
};

class StartposSwitcherShowName : public Module
{
    public:
        MODULE_SETUP(StartposSwitcherShowName)
        {
            setID("startpos-switcher/show-name");
            setDefaultEnabled(true);
            setPriority(3);
        }
};

class StartposSwitcherOpacity : public FloatSliderModule
{
    public:
        MODULE_SETUP(StartposSwitcherOpacity)
        {
            setID("startpos-switcher/opacity");
            setDefaultValue(0.2f);
            setSnapValues({ 0.2f });
            setRange(0, 1.0f);
            setPriority(4);
        }
};

class StartposSwitcherKeybinds : public ButtonModule
{
    public:
        MODULE_SETUP(StartposSwitcherKeybinds)
        {
            setID("startpos-switcher/show-keybinds");
            setPriority(6);
        }

        virtual void onClick()
        {
            auto kbl = KeybindingsLayer::create(nullptr);
            // search
            kbl->showTab(5);
            if (kbl->m_searchInput)
            {
                kbl->m_searchInput->setString("Start Pos:");
                kbl->textChanged(kbl->m_searchInput);
            }
            kbl->show();
        }
};

SUBMIT_HACK(StartposSwitcher);
SUBMIT_OPTION(StartposSwitcher, StartposSwitcherLayout);
SUBMIT_OPTION(StartposSwitcher, StartposSwitcherPercentage);
SUBMIT_OPTION(StartposSwitcher, StartposSwitcherShowName);
SUBMIT_OPTION(StartposSwitcher, StartposSwitcherOpacity);
SUBMIT_OPTION(StartposSwitcher, StartposSwitcherKeybinds);

class $modify (StartposPlayLayer, PlayLayer)
{
    struct Fields
    {
        StartposSwitcherUI* ui = nullptr;
    };

    void createObjectsFromSetupFinished()
    {
        PlayLayer::createObjectsFromSetupFinished();

        m_fields->ui = StartposSwitcherUI::create(this);
        StartposSwitcherLayout::get()->applyToNode(m_fields->ui);

        if (m_uiLayer)
            m_uiLayer->addChild(m_fields->ui);
    }

    void postUpdate(float p0)
    {
        PlayLayer::postUpdate(p0);

        if (m_fields->ui)
        {
            m_fields->ui->setVisible(StartposSwitcher::get()->getRealEnabled());
            m_fields->ui->usePercentage = StartposSwitcherPercentage::get()->getRealEnabled();
            m_fields->ui->showName = StartposSwitcherShowName::get()->getRealEnabled();
            m_fields->ui->regularOpacity = StartposSwitcherOpacity::get()->getValue();
            m_fields->ui->updateUI();
        }
    }
};

class $modify (StartposUILayer, UILayer)
{
    virtual bool handleAction(int action, bool down, double timestamp)
    {
        auto ret = UILayer::handleAction(action, down, timestamp);

        if (PlayLayer::get())
        {
            auto canRestart = [&] {
                auto playLayer = PlayLayer::get();
                return playLayer && !playLayer->m_levelEndAnimationStarted && !playLayer->m_hasCompletedLevel
                    && m_pauseBtn->isEnabled();
            };

            // condition for gd to skip its processing
            if (!down || m_editorMode || !canRestart())
            {
                auto spl = static_cast<StartposPlayLayer*>(PlayLayer::get())->m_fields->ui;

                if (canRestart() && spl->isVisible() && down)
                {                
                    switch (action)
                    {
                        case 10016/*KeybindAction::StartPosPrevious*/: {
                            spl->switchBy(-1);
                            return true;
                        }
                        case 10017/*KeybindAction::StartPosNext*/: {
                            spl->switchBy(1);
                            return true;
                        }
                        case 10018/*KeybindAction::StartPosNone*/: {
                            spl->switchBy(0);
                            return true;
                        }
                        
                        default:
                            break;
                    }
                }
            }
        }

        return ret;
    }
};