/*
 * Copyright 2026 Guillaume Guillet
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "C_creature.hpp"
#include "C_drink.hpp"
#include "C_food.hpp"
#include "FastEngine/C_random.hpp"
#include "FastEngine/C_scene.hpp"
#include "FastEngine/extra/extra_function.hpp"
#ifndef FGE_DEF_SERVER
    #include "FastEngine/manager/audio_manager.hpp"
#endif //FGE_DEF_SERVER

namespace ls
{

CreatureData::CreatureData()
{
    this->_lifePoint = 100;
    this->_gender = (fge::_random.range(0, 1) == 0) ? CreatureGender::GENDER_FEMALE : CreatureGender::GENDER_MALE;
    this->_hunger = 20;
    this->_thirst = 20;
    this->_libido = 0;
    this->_libidoAdd = fge::_random.range(0, 10);
    this->_pregnant = false;
    this->_energy = 60;
    this->_height = fge::_random.range(10, 100);
    this->_muscularMass = fge::_random.range(1, 100);
    this->_bodyFat = fge::_random.range(1, 100);
    this->_sightRadius = fge::_random.range(10.0f, 60.0f);
}

void CreatureData::networkRegister(fge::net::NetworkTypeHandler& netList,
                                   Creature* creature,
                                   void (Creature::*callback)())
{
    netList.pushTrivial<uint8_t>(&this->_lifePoint)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<CreatureGender>(&this->_gender);
    netList.pushTrivial<uint8_t>(&this->_hunger)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<uint8_t>(&this->_thirst)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<uint8_t>(&this->_libido)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<uint8_t>(&this->_libidoAdd)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<bool>(&this->_pregnant)->_onApplied.addObjectFunctor(callback, creature, creature);
    netList.pushTrivial<uint8_t>(&this->_energy);
    netList.pushTrivial<uint8_t>(&this->_height);
    netList.pushTrivial<uint8_t>(&this->_muscularMass);
    netList.pushTrivial<uint8_t>(&this->_bodyFat);
    netList.pushTrivial<float>(&this->_sightRadius)->_onApplied.addObjectFunctor(callback, creature, creature);
}

fge::net::Packet& operator<<(fge::net::Packet& pck, CreatureData const& data)
{
    return pck << data._lifePoint << static_cast<std::underlying_type_t<CreatureGender>>(data._gender) << data._hunger
               << data._thirst << data._libido << data._libidoAdd << data._energy << data._height << data._muscularMass
               << data._bodyFat << data._sightRadius;
}
fge::net::Packet const& operator>>(fge::net::Packet const& pck, CreatureData& data)
{
    return pck >> data._lifePoint >> reinterpret_cast<std::underlying_type_t<CreatureGender>&>(data._gender) >>
           data._hunger >> data._thirst >> data._libido >> data._libidoAdd >> data._energy >> data._height >>
           data._muscularMass >> data._bodyFat >> data._sightRadius;
}

Creature::Creature(fge::Vector2f const& pos)
{
    this->setPosition(pos);
}

fge::ObjectDataShared Creature::findFirstWithSight(fge::Scene& scene, std::string_view className) const
{
    fge::ObjectContainer objects;
    if (scene.getAllObj_ByClass(className, objects) > 0)
    {
        for (auto& obj: objects)
        {
            float distance = fge::GetDistanceBetween(this->getPosition(), obj->getObject()->getPosition());
            if (distance <= this->g_data._sightRadius)
            {
                return obj;
            }
        }
    }
    return nullptr;
}

void Creature::first([[maybe_unused]] fge::Scene& scene)
{
#ifndef FGE_DEF_SERVER
    //creature
    auto animation = fge::Animation("creature");
    animation.setGroup("speak");
    animation.setLoop(true);
    this->g_animCreature.setAnimation(std::move(animation));
    this->g_animCreature.setTickDuration(std::chrono::milliseconds{1});
    this->g_animCreature.setOrigin({24, 19});

    this->g_speakSound = "creature1";
    this->g_speakDelay = std::chrono::milliseconds(fge::_random.range<int>(6000, 20000));
#endif // FGE_DEF_SERVER

    this->setOrigin({24, 19});
    this->networkRegister();

    //sightRadius
    this->g_circleSight.setOutlineThickness(1.0f);
    this->g_circleSight.setOutlineColor(fge::Color(120, 120, 120, 180));
    this->g_circleSight.setFillColor(fge::Color::Transparent);

    //Gender
    this->g_txtGender.setFont("default");
    this->g_txtGender.setCharacterSize(12);
    this->g_txtGender.setPosition({-20, 30});
    this->g_txtGender.setOutlineThickness(1.0f);
    this->g_txtGender.setOutlineColor(fge::Color::Black);
    this->g_txtGender.setFillColor(fge::Color::White);

    //Stat
    this->g_rectInfoBox.setSize({100, 20});
    this->g_rectInfoBox.setPosition({-20, -40});
    this->g_rectInfoBox.setOutlineThickness(1.0f);
    this->g_rectInfoBox.setOutlineColor(fge::Color::Black);
    this->g_rectInfoBox.setFillColor(fge::Color(100, 100, 100));

    this->g_rectBarLife.setPosition({-20, -40});
    this->g_rectBarLife.setFillColor(fge::Color::Red);

    this->g_rectBarHunger.setPosition({-20, -35});
    this->g_rectBarHunger.setFillColor(fge::Color(255, 154, 29));

    this->g_rectBarThirst.setPosition({-20, -30});
    this->g_rectBarThirst.setFillColor(fge::Color::Blue);

    this->g_rectBarLibido.setPosition({-20, -25});
    this->g_rectBarLibido.setFillColor(fge::Color(228, 0, 255));

    this->refreshStats();
}
bool Creature::worldTick()
{
    this->g_data._hunger = std::clamp(this->g_data._hunger + 10, 0, 100);
    if (this->g_data._hunger >= 100)
    {
        this->g_data._lifePoint = std::clamp(this->g_data._lifePoint - 5, 0, 100);
        if (this->g_data._lifePoint == 0)
        {
            return true;
        }
    }

    this->g_data._thirst = std::clamp(this->g_data._thirst + 10, 0, 100);
    if (this->g_data._thirst >= 100)
    {
        this->g_data._lifePoint = std::clamp(this->g_data._lifePoint - 5, 0, 100);
        if (this->g_data._lifePoint == 0)
        {
            return true;
        }
    }

    this->g_data._libido = std::clamp(this->g_data._libido + this->g_data._libidoAdd, 0, 100);

    if (this->g_data._pregnant)
    {
        if (this->g_timePregnant >= std::chrono::milliseconds(30000))
        {
            this->g_data._pregnant = false;
            auto* scene = this->_myObjectData.lock()->getScene();
            for (std::size_t i = 0; i < fge::_random.range<std::size_t>(1, 2); ++i)
            {
                scene->newObject(FGE_NEWOBJECT(ls::Creature, this->getPosition()), FGE_SCENE_PLAN_MIDDLE);
            }
        }
    }

    return false;
}

FGE_OBJ_UPDATE_BODY(Creature)
#ifdef FGE_DEF_SERVER
{
    bool finishMoving = this->updateMoveable(*this, deltaTime);

    if (this->g_data._pregnant)
    {
        this->g_timePregnant += deltaTime;
    }

    switch (this->g_stateMachine)
    {
    case States::asIndex("idle"):
        this->g_timeRandomMove += deltaTime;

        if (this->g_timeRandomMove >= std::chrono::milliseconds{2000})
        { //Random move
            this->g_timeRandomMove = std::chrono::milliseconds::zero();
            this->setTargetPos(ls::GetRandomPositionFromCenter(this->getPosition(), 200.0f));
            this->switchTo(States::asIndex("walking"));
            break;
        }

        if (this->g_data._hunger >= 10)
        { //Finding food
            if (auto object = this->findFirstWithSight(scene, "LS:OBJ:FOOD"))
            {
                this->g_actionQueue.push({Action::Types::ACTION_EAT, object->getSid()});
                this->setTargetPos(object->getObject()->getPosition());
                this->switchTo(States::asIndex("eating"));
                break;
            }
        }
        if (this->g_data._thirst >= 10)
        { //Finding drink
            if (auto object = this->findFirstWithSight(scene, "LS:OBJ:DRINK"))
            {
                this->g_actionQueue.push({Action::Types::ACTION_DRINK, object->getSid()});
                this->setTargetPos(object->getObject()->getPosition());
                this->switchTo(States::asIndex("drinking"));
                break;
            }
        }
        if (this->g_data._libido >= 50)
        { //Finding partner
            fge::ObjectContainer objects;
            if (scene.getAllObj_ByClass("LS:OBJ:CREATURE", objects) > 0)
            {
                for (auto& obj: objects)
                {
                    auto* creature = obj->getObject<ls::Creature>();
                    if (creature == this)
                    {
                        continue;
                    }

                    float distance = fge::GetDistanceBetween(this->getPosition(), creature->getPosition());
                    if (distance <= this->g_data._sightRadius)
                    {
                        if (creature->g_data._libido >= 50)
                        {
                            if (!this->g_data._pregnant && !creature->g_data._pregnant)
                            {
                                if (creature->g_data._gender ==
                                    ((this->g_data._gender == ls::CreatureGender::GENDER_FEMALE)
                                             ? ls::CreatureGender::GENDER_MALE
                                             : ls::CreatureGender::GENDER_FEMALE))
                                { //Opposite gender
                                    this->g_actionQueue.push({Action::Types::ACTION_MAKEBABY, obj->getSid()});
                                    this->setTargetPos(creature->getPosition());
                                    this->switchTo(States::asIndex("loving"));
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    case States::asIndex("walking"):
        if (finishMoving)
        {
            this->switchTo(States::asIndex("idle"));
        }
        break;
    case States::asIndex("eating"):
    {
        auto targetObject = scene.getObject(this->g_actionQueue.front()._target);

        if (!targetObject)
        {
            this->g_actionQueue.pop();
            this->switchTo(States::asIndex("idle"));
            break;
        }

        if (fge::GetDistanceBetween(this->_g_targetPos, targetObject->getObject()->getPosition()) >= 10.0f)
        {
            this->setTargetPos(targetObject->getObject()->getPosition());
            break;
        }

        if (!finishMoving)
        {
            break;
        }

        //Target reached
        auto nutrition = targetObject->getObject<ls::Food>()->_nutrition;
        this->g_data._hunger = std::clamp(this->g_data._hunger - nutrition, 0, 100);
        scene.delObject(targetObject->getSid());
        this->g_actionQueue.pop();
        this->switchTo(States::asIndex("idle"));
        break;
    }
    case States::asIndex("drinking"):
    {
        auto targetObject = scene.getObject(this->g_actionQueue.front()._target);

        if (!targetObject)
        {
            this->g_actionQueue.pop();
            this->switchTo(States::asIndex("idle"));
            break;
        }

        if (fge::GetDistanceBetween(this->_g_targetPos, targetObject->getObject()->getPosition()) >= 10.0f)
        {
            this->setTargetPos(targetObject->getObject()->getPosition());
            break;
        }

        if (!finishMoving)
        {
            break;
        }

        //Target reached
        auto nutrition = targetObject->getObject<ls::Drink>()->_nutrition;
        this->g_data._thirst = std::clamp(this->g_data._thirst - nutrition, 0, 100);
        scene.delObject(targetObject->getSid());
        this->g_actionQueue.pop();
        this->switchTo(States::asIndex("idle"));
        break;
    }
    case States::asIndex("loving"):
    {
        auto targetObject = scene.getObject(this->g_actionQueue.front()._target);

        if (!targetObject)
        {
            this->g_actionQueue.pop();
            this->switchTo(States::asIndex("idle"));
            break;
        }

        if (fge::GetDistanceBetween(this->_g_targetPos, targetObject->getObject()->getPosition()) >= 10.0f)
        {
            this->setTargetPos(targetObject->getObject()->getPosition());
            break;
        }

        if (!finishMoving)
        {
            break;
        }

        //Target reached
        auto* creature = targetObject->getObject<ls::Creature>();

        //Already pregnant
        if (creature->g_data._pregnant || this->g_data._pregnant)
        {
            this->g_actionQueue.pop();
            this->switchTo(States::asIndex("idle"));
            break;
        }

        this->g_data._libido = 0;
        creature->g_data._libido = 0;

        if (creature->g_data._gender == ls::CreatureGender::GENDER_FEMALE)
        {
            creature->g_data._pregnant = true;
        }

        this->g_timePregnant = std::chrono::milliseconds::zero();

        this->g_actionQueue.pop();
        this->switchTo(States::asIndex("idle"));
        break;
    }
    }
}
#else
{
    FGE_OBJ_UPDATE_CALL(this->g_animCreature);

    if (this->g_speakClock.getElapsedTime() >= this->g_speakDelay)
    {
        this->g_speakClock.restart();
        this->g_speakDelay = std::chrono::milliseconds(fge::_random.range(6000, 50000));
        this->g_speakSound = "creature" + fge::string::ToStr(fge::_random.range(1, 2));

        this->g_speakSound.playAudio();
    }

    this->updateMoveable(*this, deltaTime);
}
#endif //FGE_DEF_SERVER

#ifndef FGE_DEF_SERVER
FGE_OBJ_DRAW_BODY(Creature)
{
    auto copyStates = states.copy();
    copyStates._resTransform.set(target.requestGlobalTransform(*this, states._resTransform));

    this->g_circleSight.draw(target, copyStates);

    this->g_txtGender.draw(target, copyStates);

    this->g_rectInfoBox.draw(target, copyStates);
    this->g_rectBarLife.draw(target, copyStates);
    this->g_rectBarHunger.draw(target, copyStates);
    this->g_rectBarThirst.draw(target, copyStates);
    this->g_rectBarLibido.draw(target, copyStates);

    this->g_animCreature.draw(target, copyStates);
}
#endif

void Creature::networkRegister()
{
    this->_netList.clear();

    this->_netList.push<fge::net::NetworkTypeSmoothVec2Float>(
            fge::DataAccessor<fge::Vector2f>{&this->getPosition(),
                                             [&](fge::Vector2f const& pos) { this->setPosition(pos); }},
            100.0f);
    this->_netList.pushTrivial<fge::Vector2f>(&this->_g_targetPos)->_onApplied.addLambda([&]() {
        this->_g_finish = this->getPosition() == this->_g_targetPos;
    }, this);
    this->_netList.pushTrivial<bool>(&this->_g_finish)->_onApplied.addLambda([&]() {
        if (this->_g_finish)
        {
            this->setPosition(this->_g_targetPos);
        }
    }, this);

    this->g_data.networkRegister(this->_netList, this, &Creature::refreshStats);

    this->_netList.push<fge::net::NetworkTypeStateful>(this)->_onApplied.addLambda([&]() {
        this->g_txtGender.setString(this->g_text + " " + States::asString(this->g_stateMachine.getState()));
    });
}

void Creature::save(nlohmann::json& jsonObject)
{
    fge::Object::save(jsonObject);
}
void Creature::load(nlohmann::json& jsonObject, std::filesystem::path const& filePath)
{
    fge::Object::load(jsonObject, filePath);
}
void Creature::pack(fge::net::Packet& pck)
{
    fge::Object::pack(pck);
    pck << this->g_data;
    fge::net::NetworkTypeStateful::PackState(pck, *this);
}
void Creature::unpack(fge::net::Packet const& pck)
{
    fge::Object::unpack(pck);
    pck >> this->g_data;
    fge::net::NetworkTypeStateful::UnpackState(pck, *this);
    this->refreshStats();
}

char const* Creature::getClassName() const
{
    return "LS:OBJ:CREATURE";
}
char const* Creature::getReadableClassName() const
{
    return "creature";
}

void Creature::refreshStats()
{
    float const scale = (2.0f * static_cast<float>(this->g_data._height)) / 100.0f;
#ifndef FGE_DEF_SERVER
    this->g_animCreature.setScale(scale);
#endif

    this->g_circleSight.setRadius(this->g_data._sightRadius);
    this->g_circleSight.setOrigin({this->g_data._sightRadius, this->g_data._sightRadius});

    this->g_text = tiny_utf8::string(this->g_data._gender == ls::CreatureGender::GENDER_MALE ? "male" : "female") +
                   (this->g_data._pregnant ? " pregnant" : "");

    this->g_txtGender.setString(this->g_text + " " + States::asString(this->g_stateMachine.getState()));

    this->g_rectBarLife.setSize({this->g_data._lifePoint, 5});
    this->g_rectBarHunger.setSize({this->g_data._hunger, 5});
    this->g_rectBarThirst.setSize({this->g_data._thirst, 5});
    this->g_rectBarLibido.setSize({this->g_data._libido, 5});
}

} // namespace ls
