#include "HitboxNode.hpp"
#include "HitboxColours.hpp"
#include "ShowHitboxes.hpp"
#include "../Noclip/Hooks.hpp"
#include "../HitboxUtils.hpp"
#include "../Noclip/Noclip.hpp"

using namespace geode::prelude;

bool HitboxNode::init()
{
    if (!qolmod::BaseDrawNode::init())
        return false;    

    setBlendFunc(ccBlendFunc({ GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA }));

    if (!HitboxTrailNoLimit::get()->getRealEnabled())
        trailStates.reserve(HitboxTrailMaxPositions::get()->getStringInt());

    return true;
}

HitboxColourType HitboxNode::getObjectColour(GameObject* obj)
{
    if (objTypeMatchesAny(obj, { GameObjectType::Hazard, GameObjectType::AnimatedHazard }))
        return HitboxColourType::Hazard;

    if (objTypeMatchesAny(obj, { GameObjectType::Breakable }) || obj->m_isPassable)
        return HitboxColourType::Passable;

    if (objTypeMatchesAny(obj, { GameObjectType::Solid, GameObjectType::Slope }))
        return HitboxColourType::Solid;

    if (objTypeMatchesAny(obj, { GameObjectType::UserCoin, GameObjectType::Collectible, GameObjectType::SecretCoin }))
        return HitboxColourType::Interactable;

    if (objTypeMatchesAny(obj, {
            GameObjectType::InverseGravityPortal,
            GameObjectType::NormalGravityPortal,
            GameObjectType::ShipPortal,
            GameObjectType::CubePortal,
            GameObjectType::YellowJumpPad,
            GameObjectType::PinkJumpPad,
            GameObjectType::GravityPad,
            GameObjectType::YellowJumpRing,
            GameObjectType::PinkJumpRing,
            GameObjectType::GravityRing,
            GameObjectType::InverseMirrorPortal,
            GameObjectType::NormalMirrorPortal,
            GameObjectType::BallPortal,
            GameObjectType::RegularSizePortal,
            GameObjectType::MiniSizePortal,
            GameObjectType::UfoPortal,
            GameObjectType::DualPortal,
            GameObjectType::SoloPortal,
            GameObjectType::WavePortal,
            GameObjectType::RobotPortal,
            GameObjectType::TeleportPortal,
            GameObjectType::GreenRing,
            GameObjectType::DropRing,
            GameObjectType::SpiderPortal,
            GameObjectType::RedJumpPad,
            GameObjectType::RedJumpRing,
            GameObjectType::CustomRing,
            GameObjectType::DashRing,
            GameObjectType::GravityDashRing,
            GameObjectType::SwingPortal,
            GameObjectType::GravityTogglePortal,
            GameObjectType::SpiderOrb,
            GameObjectType::SpiderPad,
            GameObjectType::TeleportOrb,
            GameObjectType::Modifier, // speed portal
        }))
        return HitboxColourType::Interactable;

    return HitboxColourType::Unk;
}

bool HitboxNode::objTypeMatchesAny(GameObject* obj, std::vector<GameObjectType> types)
{
    return std::find(types.begin(), types.end(), obj->m_objectType) != types.end();
}

cocos2d::ccColor3B HitboxNode::colourForType(HitboxColourType colour)
{
    switch (colour)
    {
        case HitboxColourType::Hazard:
            return HitboxHazard::get()->getColour();

        case HitboxColourType::Solid:
            return HitboxSolid::get()->getColour();

        case HitboxColourType::Passable:
            return HitboxPassable::get()->getColour();

        case HitboxColourType::Interactable:
            return HitboxInteractable::get()->getColour();

        case HitboxColourType::PlayerReg:
            return HitboxPlayer::get()->getColour();

        case HitboxColourType::PlayerRot:
            return HitboxPlayerRot::get()->getColour();

        default:
            return ccWHITE;
    }
}

bool HitboxNode::shouldObjectDraw(GameObject* obj)
{
    static bool bismuthInstalled = []{
        return Loader::get()->getLoadedMod("iliashdz.bismuth");
    }();

    if (obj->m_isDecoration || obj->m_isDecoration2)
        return false;

    if (objTypeMatchesAny(obj, { GameObjectType::EnterEffectObject }))
        return false;

    if (!bismuthInstalled && obj->m_unk3ee)
        return false;

    if (getObjectColour(obj) == HitboxColourType::Unk)
        return false;

    if (onlyObject && obj != onlyObject)
        return false;

    if (!m_noclipDeathObjects.empty() && Noclip::get()->getRealEnabled() && ShowHitboxesOnDeathNoclip::get()->getRealEnabled())
    {
        for (auto& obj2 : m_noclipDeathObjects)
        {
            if (obj2 == obj)
                return true;
        }
    }

    return m_enableForAll;
}

bool HitboxNode::shouldFillHitboxes()
{
    return HitboxFill::get()->getRealEnabled();
}

float HitboxNode::getHitboxThickness()
{
    return 0.35f * (HitboxThickOutline::get()->getRealEnabled() ? 2 : 1);
}

cocos2d::CCRect HitboxNode::getObjectRect(GameObject* obj)
{
    if (obj->m_isObjectRectDirty)
    {
        auto save1 = obj->m_isObjectRectDirty;
        auto save2 = obj->m_boxOffsetCalculated;

        auto rec = obj->getObjectRect();

        obj->m_isObjectRectDirty = save1;
        obj->m_boxOffsetCalculated = save2;
        return rec;
    }
    else
    {
        return obj->m_objectRect;
    }
}

void HitboxNode::drawObjectHitbox(GameObject* obj)
{
    auto col = colourForType(getObjectColour(obj));
    auto col2 = ccc4f(col.r / 255.0f, col.g / 255.0f, col.b / 255.0f, 1);

    float v = shouldFillHitboxes() ? HitboxFillOpacity::get()->getValue() : 0;

    if (obj->m_objectRadius != 0)
    {
        drawCircle(ccp(obj->m_positionX, obj->m_positionY), obj->m_objectRadius * std::max<float>(obj->m_scaleX, obj->m_scaleY), ccc4f(0, 0, 0, 0), getHitboxThickness(), col2, 69);
        return;
    }

    auto r = getObjectRect(obj);

    if (obj->m_objectType == GameObjectType::Slope)
    {
        CCPoint vertices[] = {
            ccp(r.getMaxX(), r.getMinY()), // br
            ccp(r.getMinX(), r.getMaxY()), // tl
            ccp(r.getMinX(), r.getMinY()), // bl
        };

        CCPoint hypotenuse[] = { // i wish i was high on potenuse
            vertices[0],
            vertices[1],
            vertices[2],
        };

        switch (obj->m_slopeDirection)
        {
            case 0:
            case 7:
                vertices[1] = ccp(r.getMaxX(), r.getMaxY());
                hypotenuse[0] = vertices[1];
                hypotenuse[1] = vertices[2];
                hypotenuse[2] = vertices[0];
                break;

            case 3:
            case 6:
                vertices[0] = ccp(r.getMaxX(), r.getMaxY());
                hypotenuse[0] = vertices[2];
                hypotenuse[1] = vertices[0];
                hypotenuse[2] = vertices[1];
                break;

            case 1:
            case 5:
                vertices[2] = ccp(r.getMinX(), r.getMaxY());
                vertices[1] = ccp(r.getMaxX(), r.getMaxY());
                vertices[0] = ccp(r.getMaxX(), r.getMinY());
                hypotenuse[0] = vertices[0];
                hypotenuse[1] = vertices[2];
                hypotenuse[2] = vertices[1];
                break;
        }

        drawPolygon(vertices, 3, ccc4f(col2.r, col2.g, col2.b, v), getHitboxThickness(), col2, BorderAlignment::Inside);

        if (obj->m_slopeIsHazard)
        {
            drawLine(hypotenuse[0], hypotenuse[1], ccc4FFromccc3B(colourForType(HitboxColourType::Hazard)), getHitboxThickness(), hypotenuse[2]);
        }
        return;
    }

    CCPoint vertices[] = {
        ccp(r.getMinX(), r.getMinY()),
        ccp(r.getMaxX(), r.getMinY()),
        ccp(r.getMaxX(), r.getMaxY()),
        ccp(r.getMinX(), r.getMaxY()),
    };

    if (obj->m_orientedBox)
    {
        vertices[0] = obj->m_orientedBox->m_corners[0];
        vertices[1] = obj->m_orientedBox->m_corners[1];
        vertices[2] = obj->m_orientedBox->m_corners[2];
        vertices[3] = obj->m_orientedBox->m_corners[3];
    }

    drawPolygon(vertices, 4, ccc4f(col2.r, col2.g, col2.b, v), getHitboxThickness(), col2, BorderAlignment::Inside);
}

bool HitboxNode::shouldRenderState(PlayerHitboxState* state)
{
    if (auto gjbgl = GJBaseGameLayer::get())
    {
        if (auto editor = typeinfo_cast<LevelEditorLayer*>(gjbgl))
        {
            if (editor->m_playbackMode != PlaybackMode::Playing)
                return true;
        }

        auto size = CCDirector::get()->getWinSize() / gjbgl->m_gameState.m_cameraZoom;
        size.height = std::max<float>(size.width, size.height);
        size.width = size.height;

        float outer = size.width * 0.4f; 

        if (state->rectReg.getMinX() > gjbgl->m_gameState.m_cameraPosition.x + size.width + outer)
            return false;

        if (state->rectReg.getMaxX() < gjbgl->m_gameState.m_cameraPosition.x - outer)
            return false;

        if (state->rectReg.getMinY() > gjbgl->m_gameState.m_cameraPosition.y + size.height + outer)
            return false;

        if (state->rectReg.getMaxY() < gjbgl->m_gameState.m_cameraPosition.y - outer)
            return false;
    }

    return true;
}

void HitboxNode::drawPlayerTrails()
{
    if (!shouldDrawTrail())
        return;

    auto reg = ccc4FFromccc3B(colourForType(HitboxColourType::PlayerReg));
    auto mini = ccc4FFromccc3B(colourForType(HitboxColourType::Solid));
    auto max = HitboxTrailMaxPositions::get()->getStringInt();
    auto size = trailStates.size();

    float v = shouldFillHitboxes() ? HitboxFillOpacity::get()->getValue() : 0;
    v *= HitboxTrailOpacity::get()->getValue();

    float decrement = (1.0f / (float)max) * 0.75f;

    if (HitboxTrailNoLimit::get()->getRealEnabled())
    {
        decrement = (1.0f / (float)std::max<int>(max, 480)) * 0.75f;
    }

    disableCull();

    int i = 0;
    for (auto& state : trailStates)
    {
        if (!shouldRenderState(&state))
        {
            i++;
            continue;
        }

        CCPoint vertices[] = {
            ccp(state.rectReg.getMinX(), state.rectReg.getMinY()),
            ccp(state.rectReg.getMaxX(), state.rectReg.getMinY()),
            ccp(state.rectReg.getMaxX(), state.rectReg.getMaxY()),
            ccp(state.rectReg.getMinX(), state.rectReg.getMaxY())
        };

        ccColor4F col = reg;

        if (HitboxTrailDoClickColours::get()->getRealEnabled())
        {
            switch (state.clickState)
            {
                case 1:
                    col = ccc4FFromccc3B(HitboxTrailStartClickCol::get()->getColour());
                    break;

                case 2:
                    col = ccc4FFromccc3B(HitboxTrailEndClickCol::get()->getColour());
                    break;

                case 3:
                    if (HitboxTrailHoldClickColours::get()->getRealEnabled())
                        col = ccc4FFromccc3B(HitboxTrailMidClickCol::get()->getColour());
                    break;

                default:
                    break;
            }
        }

        col.a = HitboxTrailOpacity::get()->getValue();

        if (HitboxTrailDarkenByAge::get()->getRealEnabled())
        {
            float v = (float)(size - i) * decrement;

            col.r = std::clamp<float>(col.r - v, 0, 1);
            col.g = std::clamp<float>(col.g - v, 0, 1);
            col.b = std::clamp<float>(col.b - v, 0, 1);
        }

        drawPolygon(vertices, 4, ccc4f(col.r, col.g, col.b, v), getHitboxThickness(), col, BorderAlignment::Inside);
        i++;

        if (true)
            enableCull(state.rectReg, true);
    }

    disableCull();
    
    i = 0;
    for (auto& state : trailStates)
    {
        if (!shouldRenderState(&state))
        {
            i++;
            continue;
        }

        CCPoint vertices[] = {
            ccp(state.rectBlue.getMinX(), state.rectBlue.getMinY()),
            ccp(state.rectBlue.getMaxX(), state.rectBlue.getMinY()),
            ccp(state.rectBlue.getMaxX(), state.rectBlue.getMaxY()),
            ccp(state.rectBlue.getMinX(), state.rectBlue.getMaxY())
        };

        ccColor4F col = mini;

        if (HitboxTrailDarkenByAge::get()->getRealEnabled())
        {
            float v = (float)(size - i) * decrement;

            col.r = std::clamp<float>(col.r - v, 0, 1);
            col.g = std::clamp<float>(col.g - v, 0, 1);
            col.b = std::clamp<float>(col.b - v, 0, 1);
        }

        col.a = HitboxTrailOpacity::get()->getValue();

        drawPolygon(vertices, 4, ccc4f(col.r, col.g, col.b, v), getHitboxThickness(), col, BorderAlignment::Inside);
        i++;

        if (true)
            enableCull(state.rectBlue, true);
    }

    disableCull();
}

void HitboxNode::drawPlayerHitbox(PlayerObject* plr)
{
    auto reg = ccc4FFromccc3B(colourForType(HitboxColourType::PlayerReg));
    auto rot = ccc4FFromccc3B(colourForType(HitboxColourType::PlayerRot));
    auto mini = ccc4FFromccc3B(colourForType(HitboxColourType::Solid));

    float v = shouldFillHitboxes() ? HitboxFillOpacity::get()->getValue() : 0;

    CCPoint vertices[4];

    if (auto ob = plr->m_orientedBox)
    {
        vertices[0] = ob->m_corners[0];
        vertices[1] = ob->m_corners[1];
        vertices[2] = ob->m_corners[2];
        vertices[3] = ob->m_corners[3];

        drawPolygon(vertices, 4, ccc4f(rot.r, rot.g, rot.b, v), getHitboxThickness(), rot, BorderAlignment::Inside);
    }

    auto rectReg = plr->getObjectRect(plr->m_vehicleSize, plr->m_vehicleSize);
    vertices[0] = ccp(rectReg.getMinX(), rectReg.getMinY());
    vertices[1] = ccp(rectReg.getMaxX(), rectReg.getMinY());
    vertices[2] = ccp(rectReg.getMaxX(), rectReg.getMaxY());
    vertices[3] = ccp(rectReg.getMinX(), rectReg.getMaxY());

    drawPolygon(vertices, 4, ccc4f(reg.r, reg.g, reg.b, v), getHitboxThickness(), reg, BorderAlignment::Inside);

    auto rect = plr->getObjectRect(0.3f, 0.3f);
    vertices[0] = ccp(rect.getMinX(), rect.getMinY());
    vertices[1] = ccp(rect.getMaxX(), rect.getMinY());
    vertices[2] = ccp(rect.getMaxX(), rect.getMaxY());
    vertices[3] = ccp(rect.getMinX(), rect.getMaxY());

    drawPolygon(vertices, 4, ccc4f(mini.r, mini.g, mini.b, v), getHitboxThickness(), mini, BorderAlignment::Inside);

    if (HitboxPlayerCircle::get()->getRealEnabled())
    {
        drawCircle(ccp(rectReg.getMidX(), rectReg.getMidY()), rectReg.size.width / 2 - getHitboxThickness(), ccc4f(reg.r, reg.g, reg.b, v), getHitboxThickness(), reg, 0);
    }
}

void HitboxNode::storePlayerTrail(PlayerObject* plr)
{
    char clickState = 0;
    bool jump = plr->m_holdingButtons[(int)PlayerButton::Jump];

    if (jump)
        clickState = 3;

    if (playerClicks.contains(plr))
    {
        if (playerClicks[plr] != jump)
        {
            if (jump)
                clickState = 1;
            else
                clickState = 2;
        }
    }
    
    playerClicks[plr] = jump;

    trailStates.push_back({ plr->getObjectRect(plr->m_vehicleSize, plr->m_vehicleSize), plr->getObjectRect(0.3f, 0.3f), clickState });
    
    if (!HitboxTrailNoLimit::get()->getRealEnabled())
    {
        if (trailStates.size() > HitboxTrailMaxPositions::get()->getStringInt())
            trailStates.erase(trailStates.begin());
            // trailStates.pop_front();
    }
}

void HitboxNode::resetTrails()
{
    trailStates.clear();
}

void HitboxNode::updateNode()
{
    this->clear();

    if (auto gjbgl = GJBaseGameLayer::get())
    {
        bool draw = m_enableForAll;

        forEachObject(gjbgl, [&](GameObject* obj)
        {
            if (shouldObjectDraw(obj))
            {
                drawObjectHitbox(obj);
                draw = true;
            }
        });

        if (draw)
        {
            drawPlayerTrails();
            drawPlayerHitbox(gjbgl->m_player1);

            if (gjbgl->m_player2 && gjbgl->m_player2->isRunning())
                drawPlayerHitbox(gjbgl->m_player2);
        }
    }

    m_noclipDeathObjects.clear();
}

void HitboxNode::forEachObject(GJBaseGameLayer* game, const std::function<void(GameObject*)>& callback)
{
    if (!callback || !game)
        return;

    int count = game->m_sections.empty() ? -1 : game->m_sections.size();
    for (int i = game->m_leftSectionIndex; i <= game->m_rightSectionIndex && i < count; ++i)
    {
        auto leftSection = game->m_sections[i];
        if (!leftSection) continue;

        auto leftSectionSize = leftSection->size();
        for (int j = game->m_bottomSectionIndex; j <= game->m_topSectionIndex && j < leftSectionSize; ++j)\
        {
            auto section = leftSection->at(j);
            if (!section) continue;

            auto sectionSize = game->m_sectionSizes[i]->at(j);
            for (int k = 0; k < sectionSize; ++k)
            {
                auto obj = section->at(k);
                if (!obj) continue;

                if (obj == game->m_player1CollisionBlock)
                    continue;

                if (obj == game->m_player2CollisionBlock)
                    continue;

                if (obj == game->m_anticheatSpike)
                    continue;

                callback(obj);
            }
        }
    }
}

void HitboxNode::drawLine(cocos2d::CCPoint point1, cocos2d::CCPoint point2, cocos2d::ccColor4F colour, float thickness, cocos2d::CCPoint towards)
{
    // this is good enough for now, i dont care that it doesnt align properly

    drawSegment(point1, point2, thickness, colour);
}

void HitboxNode::setOnlyObject(GameObject* go)
{
    this->onlyObject = go;
}

void HitboxNode::addNoclipObject(GameObject* go)
{
    if (go)
        m_noclipDeathObjects.push_back(go);
}

bool HitboxNode::drawCircle(cocos2d::CCPoint const& center, float radius, cocos2d::_ccColor4F const& fillColor, float borderWidth, cocos2d::_ccColor4F const& borderColor, unsigned int segments)
{
    segments = 120;

    return CCDrawNode::drawCircle(center, radius, fillColor, borderWidth, borderColor, segments);
}

bool HitboxNode::isPointOnScreen(cocos2d::CCPoint point)
{
    if (auto gjbgl = GJBaseGameLayer::get())
    {
        if (auto editor = typeinfo_cast<LevelEditorLayer*>(gjbgl))
        {
            if (editor->m_playbackMode != PlaybackMode::Playing)
                return true;
        }

        auto size = CCDirector::get()->getWinSize() / gjbgl->m_gameState.m_cameraZoom;
        size.height = std::max<float>(size.width, size.height);
        size.width = size.height;

        float outer = size.width * 0.4f; 

        if (point.x > gjbgl->m_gameState.m_cameraPosition.x + size.width + outer)
            return false;

        if (point.x < gjbgl->m_gameState.m_cameraPosition.x - outer)
            return false;

        if (point.y > gjbgl->m_gameState.m_cameraPosition.y + size.height + outer)
            return false;

        if (point.y < gjbgl->m_gameState.m_cameraPosition.y - outer)
            return false;
    }

    return true;
}

void HitboxNode::redraw()
{
    auto gjbgl = GJBaseGameLayer::get();
    auto dd = gjbgl->m_isDebugDrawEnabled;
    gjbgl->m_debugDrawNode->setVisible(gjbgl->m_isEditor);

    m_enableForAll = HitboxUtils::shouldHitboxesBeVisible() || (ShowHitboxesOnDeath::get()->getRealEnabled() ? gjbgl->m_player1->m_isDead : false) || ShowHitboxes::get()->getRealEnabled();

    if (ShowHitboxesOnDeathDeathObjOnly::get()->getRealEnabled() && (gjbgl->m_player1->m_isDead || (gjbgl->m_player2 && gjbgl->m_player2->m_isDead)))
    {
        if (ShowHitboxes::get()->getRealEnabled() || (gjbgl->m_isDebugDrawEnabled && gjbgl->m_isPracticeMode))
            setOnlyObject(nullptr);
        else
            setOnlyObject(base_cast<NoclipBaseGameLayer*>(gjbgl)->getDeathObject());
    }
    else
        setOnlyObject(nullptr);

    updateNode();
}

void HitboxNode::onTickEnd()
{
    if (HitboxTrail::get()->getRealEnabled() && (isVisible() ? true : ShowHitboxesOnDeathTrail::get()->getRealEnabled()))
    {
        auto gjbgl = GJBaseGameLayer::get();

        if (!gjbgl->m_levelEndAnimationStarted)
        {
            if (!gjbgl->m_player1->m_isDead)
                storePlayerTrail(gjbgl->m_player1);

            if (gjbgl->m_player2 && gjbgl->m_player2->isRunning())
            {
                if (!gjbgl->m_player2->m_isDead)
                    storePlayerTrail(gjbgl->m_player2);
            }
        }
    }
}

bool HitboxNode::shouldDrawTrail()
{
    return HitboxTrail::get()->getRealEnabled();
}