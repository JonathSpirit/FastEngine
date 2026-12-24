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

//This test use the server library, as Scene::update() doesn't need a render target

#include "FastEngine/C_event.hpp"
#include "FastEngine/C_scene.hpp"
#include "FastEngine/manager/reg_manager.hpp"
#include "FastEngine/network/C_networkType.hpp"
#include "doctest/doctest.h"
#include <limits>

using namespace std::chrono_literals;

namespace
{

constexpr auto gFrame = 10ms;
constexpr int gFramesPerPacket = 5; //50ms between two packets

template<class TNet, class T>
bool Receive(TNet& net, T const& value)
{
    fge::net::Packet pck;
    pck << value;
    return net.applyData(pck);
}
template<class TNet>
void Update(TNet& net, int frames)
{
    for (int i = 0; i < frames; ++i)
    {
        net.update(gFrame);
    }
}

class SmoothObject : public fge::Object
{
public:
    void first([[maybe_unused]] fge::Scene& scene) override { this->networkRegister(); }
    void networkRegister() override
    {
        this->_netList.clear();
        this->_net = this->_netList.push<fge::net::NetworkTypeSmoothVec2Float>(
                fge::DataAccessor<fge::Vector2f>{&this->getPosition(),
                                                 [this](fge::Vector2f const& pos) { this->setPosition(pos); }},
                64.0f);
    }
    char const* getClassName() const override { return "TEST_SMOOTH_OBJECT"; }
    char const* getReadableClassName() const override { return "test smooth object"; }

    FGE_OBJ_UPDATE_DECLARE

    fge::net::NetworkTypeSmoothVec2Float* _net{nullptr};
    float _xDuringUpdate{0.0f};
};
FGE_OBJ_UPDATE_BODY(SmoothObject)
{
    this->_xDuringUpdate = this->getPosition().x;
}

} // namespace

TEST_CASE("testing smooth float")
{
    float value = 5.0f;
    fge::net::NetworkTypeSmoothFloat net{&value, 100.0f, 1.0f};

    int applied = 0;
    net._onApplied.addLambda([&]() { ++applied; });

    SUBCASE("nothing is touched when nothing is received")
    {
        Update(net, 1000);
        REQUIRE(value == 5.0f);
        REQUIRE_FALSE(net.isMoving());
    }

    SUBCASE("the first value is directly applied")
    {
        REQUIRE(Receive(net, 50.0f));
        REQUIRE(value == 50.0f);
        REQUIRE(applied == 1);
        REQUIRE_FALSE(net.isMoving());
    }

    SUBCASE("a small error is absorbed at a constant speed")
    {
        Receive(net, 0.0f);
        Receive(net, 10.0f);
        REQUIRE(value == 0.0f);
        REQUIRE(applied == 2);
        REQUIRE(net.getTarget() == 10.0f);
        REQUIRE(net.getLastDisplacement() == 10.0f);
        REQUIRE(net.isMoving());

        //default interval is 100ms
        for (int i = 1; i <= 10; ++i)
        {
            net.update(gFrame);
            REQUIRE(value == doctest::Approx(static_cast<float>(i)));
        }
        Update(net, 100);
        REQUIRE(value == 10.0f);
        REQUIRE_FALSE(net.isMoving());
    }

    SUBCASE("a big error is directly applied")
    {
        Receive(net, 0.0f);
        Receive(net, 100.0f);
        REQUIRE(value == 100.0f);
        Update(net, 100);
        REQUIRE(value == 100.0f);
    }

    SUBCASE("a non-finite or a missing value is refused")
    {
        Receive(net, 1.0f);
        REQUIRE_FALSE(Receive(net, std::numeric_limits<float>::quiet_NaN()));
        REQUIRE_FALSE(Receive(net, std::numeric_limits<float>::infinity()));
        REQUIRE_FALSE(net.applyData(fge::net::Packet{}));
        Update(net, 100);
        REQUIRE(value == 1.0f);
        REQUIRE(applied == 1);
    }

    SUBCASE("a small error clear the waiting update flag")
    {
        Receive(net, 0.0f);
        net.waitingUpdate();
        Receive(net, 1.0f);
        REQUIRE_FALSE(net.isWaitingUpdate());
    }

    SUBCASE("a big delta time never goes past the target")
    {
        Receive(net, 0.0f);
        Receive(net, 10.0f);
        net.update(10s);
        REQUIRE(value == 10.0f);
        net.update(10s);
        REQUIRE(value == 10.0f);
    }

    SUBCASE("resync() forget the pending error")
    {
        Receive(net, 0.0f);
        Receive(net, 10.0f);
        value = 30.0f;
        net.resync();
        Update(net, 100);
        REQUIRE(value == 30.0f);
        value = 40.0f; //Locally moved, must not be pulled back
        Update(net, 100);
        REQUIRE(value == 40.0f);

        //The next value is smoothed
        Receive(net, 45.0f);
        REQUIRE(value == 40.0f);
        REQUIRE(net.getLastDisplacement() == 15.0f);
        Update(net, 100);
        REQUIRE(value == 45.0f);
    }
}

TEST_CASE("testing smooth vec2 following a moving object")
{
    fge::Vector2f value{0.0f, 0.0f};
    fge::net::NetworkTypeSmoothVec2Float net{&value, 64.0f};

    SUBCASE("without local simulation")
    {
        fge::Vector2f server{0.0f, 0.0f};
        for (int packet = 0; packet < 100; ++packet)
        {
            Receive(net, server);
            for (int i = 0; i < gFramesPerPacket; ++i)
            {
                fge::Vector2f const before = value;
                net.update(gFrame);
                if (packet > 60)
                { //60 px/s on x, never frozen
                    REQUIRE(value.x - before.x == doctest::Approx(0.6f).epsilon(0.02));
                    REQUIRE(value.y - before.y == doctest::Approx(-0.6f).epsilon(0.02));
                    REQUIRE(net.isMoving());
                }
            }
            server += fge::Vector2f{3.0f, -3.0f};
        }
        REQUIRE(net.getUpdateInterval().count() == doctest::Approx(0.05f));

        //The server stop
        fge::Vector2f const last = net.getTarget();
        Update(net, 100);
        REQUIRE(value == last);
        REQUIRE_FALSE(net.isMoving());
    }

    SUBCASE("with a local simulation")
    {
        fge::Vector2f server{0.0f, 0.0f};
        Receive(net, server);
        value.x = -20.0f; //The client is late
        for (int packet = 0; packet < 100; ++packet)
        {
            Receive(net, server);
            for (int i = 0; i < gFramesPerPacket; ++i)
            {
                net.update(gFrame);
                value.x += 0.6f;
            }
            server.x += 3.0f;
        }
        REQUIRE(value.x == doctest::Approx(server.x).epsilon(0.001));

        //The local simulation goes too far, but the server was already stopped
        value.x += 10.0f;
        Update(net, 200);
        REQUIRE(value == net.getTarget());
    }
}

TEST_CASE("testing smooth angle")
{
    float value = 0.0f;
    fge::net::NetworkTypeSmoothAngle net{&value, 90.0f, 1.0f};

    SUBCASE("shortest turn, 350 -> 10")
    {
        Receive(net, 350.0f);
        Receive(net, 10.0f);
        REQUIRE(net.getLastDisplacement() == doctest::Approx(20.0f));
        Update(net, 5);
        REQUIRE((value > 359.0f || value < 1.0f));
        Update(net, 100);
        REQUIRE(value == doctest::Approx(10.0f));
    }
    SUBCASE("shortest turn, 10 -> 350")
    {
        Receive(net, 10.0f);
        Receive(net, 350.0f);
        REQUIRE(net.getLastDisplacement() == doctest::Approx(-20.0f));
        Update(net, 8);
        REQUIRE(value == doctest::Approx(354.0f));
        Update(net, 100);
        REQUIRE(value == doctest::Approx(350.0f));
    }
    SUBCASE("too much error")
    {
        Receive(net, 0.0f);
        Receive(net, 180.0f);
        REQUIRE(value == 180.0f);
    }
}

TEST_CASE("testing the scene update")
{
    fge::reg::RegisterNewClass<SmoothObject>();

    fge::Event event;
    fge::Scene scene;
    auto objectData = scene.newObject(std::make_unique<SmoothObject>());
    auto* object = objectData->getObject<SmoothObject>();
    Receive(*object->_net, fge::Vector2f{0.0f, 0.0f});
    Receive(*object->_net, fge::Vector2f{15.0f, 0.0f}); //Absorbed in 150ms

    SUBCASE("automatic update, done before the object update")
    {
        scene.update(event, gFrame);
        REQUIRE(object->getPosition().x == doctest::Approx(1.0f));
        REQUIRE(object->_xDuringUpdate == object->getPosition().x);
    }
    SUBCASE("manual update")
    {
        object->_netControlFlags &= ~fge::Object::NET_AUTO_UPDATE;
        scene.update(event, gFrame);
        REQUIRE(object->getPosition().x == 0.0f);
        object->_netList.update(gFrame);
        REQUIRE(object->getPosition().x == doctest::Approx(1.0f));
    }
    SUBCASE("a full scene synchronization is not pulled back to the old target")
    {
        fge::Scene serverScene;
        auto serverObject =
                serverScene.newObject(std::make_unique<SmoothObject>(), FGE_SCENE_PLAN_DEFAULT, objectData->getSid());
        serverObject->getObject()->setPosition({500.0f, 0.0f});
        fge::net::Packet pck;
        serverScene.pack(pck, {});

        objectData->getContextFlags().set(fge::OBJ_CONTEXT_NETWORK);
        REQUIRE_FALSE(scene.unpack(pck, false).has_value());
        REQUIRE(objectData->getObject() == object);
        for (int i = 0; i < 200; ++i)
        {
            scene.update(event, gFrame);
        }
        REQUIRE(object->getPosition().x == 500.0f);
    }
}
