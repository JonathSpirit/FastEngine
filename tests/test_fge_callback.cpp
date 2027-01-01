/*
 * Copyright 2024 Guillaume Guillet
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

#include "doctest/doctest.h"
#include "FastEngine/C_callback.hpp"
#include "FastEngine/C_property.hpp"
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

TEST_CASE("testing empty callback")
{
    fge::CallbackHandler<> onEvent;

    SUBCASE("adding lambda callback")
    {
        unsigned int number = 0;
        auto func = [&](){
            ++number;
        };

        onEvent.addLambda(func);
        onEvent.call();

        REQUIRE(number == 1);
        onEvent.call();
        REQUIRE(number == 2);

        SUBCASE("removing lambda callback using ptr")
        {
            onEvent.delPtr(&func); //this should not work cause CallbackLambda internally create a new copy of the passed lambda
            onEvent.call();
            REQUIRE(number == 3);
        }

        SUBCASE("removing lambda callback using default subscriber")
        {
            onEvent.delSub(nullptr);
            onEvent.call();
            REQUIRE(number == 2);
        }

        SUBCASE("adding same lambda with a subscriber and removing")
        {
            fge::Subscriber subscriber;
            onEvent.addLambda(func, &subscriber);
            onEvent.call();
            REQUIRE(number == 4);
            onEvent.delSub(&subscriber);
            onEvent.call();
            REQUIRE(number == 5);
            onEvent.clear();
            onEvent.call();
            REQUIRE(number == 5);
        }
    }
}

void func(int* a, int b)
{
    *a += b;
}

TEST_CASE("testing callback with arguments")
{
    fge::CallbackHandler<int*, int> onEvent;

    SUBCASE("adding function callback")
    {
        int number = 0;
        onEvent.addFunctor(func);
        onEvent.call(&number, 1);

        REQUIRE(number == 1);
        onEvent.call(&number, 2);
        REQUIRE(number == 3);

        SUBCASE("removing function callback using ptr")
        {
            onEvent.delPtr(reinterpret_cast<void*>(&func));
            onEvent.call(&number, 20);
            REQUIRE(number == 3);
        }

        SUBCASE("removing function callback using default subscriber")
        {
            onEvent.delSub(nullptr);
            onEvent.call(&number, 1);
            REQUIRE(number == 3);
        }

        SUBCASE("adding same function with a subscriber and removing")
        {
            fge::Subscriber subscriber;
            onEvent.addFunctor(func, &subscriber);
            onEvent.call(&number, 10);
            REQUIRE(number == 23);
            onEvent.delSub(&subscriber);
            onEvent.call(&number, -3);
            REQUIRE(number == 20);
            onEvent.clear();
            onEvent.call(&number, 1000);
            REQUIRE(number == 20);
        }
    }
}

TEST_CASE("testing callback suppression")
{
    fge::CallbackHandler<> onEvent;

    unsigned int number = 0;
    auto funcCount = [&](){
        ++number;
    };
    auto funcCountLess = [&](){
        --number;
    };
    auto funcDestroy = [&](){
        onEvent.delSub(nullptr);
    };

    SUBCASE("suppressing callbacks after")
    {
        fge::Subscriber subscriber;
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCountLess, &subscriber);
        onEvent.addLambda(funcDestroy, &subscriber);

        onEvent.call();
        REQUIRE(number == 2);

        number = 0;

        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, &subscriber);

        onEvent.call();
        REQUIRE(number == 3);
    }

    SUBCASE("suppressing callbacks before")
    {
        fge::Subscriber subscriber;
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCountLess, &subscriber);
        onEvent.addLambda(funcDestroy, &subscriber);

        onEvent.call();
        REQUIRE(number == 2);

        number = 1;
        onEvent.call(); //All callbacks without subscriber should be marked as deleted
        REQUIRE(number == 0);

        number = 5;

        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);

        onEvent.call();
        REQUIRE(number == 8);
    }

    SUBCASE("suppressing itself")
    {
        fge::Subscriber subscriber;
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCount, &subscriber);
        onEvent.addLambda(funcCountLess, &subscriber);
        onEvent.addLambda(funcDestroy, nullptr);

        onEvent.call();
        REQUIRE(number == 2);

        number = 0;

        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, nullptr);
        onEvent.addLambda(funcCount, &subscriber);

        onEvent.call();
        REQUIRE(number == 6);
    }
}

TEST_CASE("testing adding callbacks in a call")
{
    fge::CallbackHandler<> onEvent;

    unsigned int number = 0;
    auto funcCount = [&](){
        ++number;
    };
    auto funcCountLess = [&](){
        --number;
    };
    auto funcAdd = [&](){
        onEvent.addLambda(funcCountLess);
        onEvent.addLambda(funcCountLess);
    };

    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcAdd);
    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcCount);
    onEvent.addLambda(funcAdd);

    onEvent.call();
    REQUIRE(number == 2);
}

namespace
{

enum class TestStates
{
    STATE_A,
    STATE_B,
    STATE_C
};

class TestObjectBase
{
public:
    virtual ~TestObjectBase() = default;

    void baseIncrement() { ++this->_count; }
    [[nodiscard]] int baseGetCount() const { return this->_count; }
    void baseAdd(int value) { this->_count += value; }
    virtual void virtualIncrement() { ++this->_count; }

    int _count{0};
};

class TestObject : public TestObjectBase
{
public:
    void increment() { ++this->_count; }
    int incrementAndGet() { return ++this->_count; }
    void add(int value) { this->_count += value; }
    int addAndGet(int value) { return this->_count += value; }
    [[nodiscard]] TestStates getState() const { return TestStates::STATE_C; }
    [[nodiscard]] std::string getName() const { return "test"; }
    fge::Property getProperty() { return fge::Property{42}; }
    void virtualIncrement() override { this->_count += 10; }
};

class TestSubscriberObject : public fge::Subscriber
{
public:
    explicit TestSubscriberObject(int& count) :
            _count(&count)
    {}

    void increment() { ++*this->_count; }

    int* _count;
    int _detachCount{0};

protected:
    void onDetach([[maybe_unused]] fge::BaseSubscription* subscription) override { ++this->_detachCount; }
};

int multiply(int a, int b)
{
    return a * b;
}

int g_functorCount = 0;
void incrementFunctorCount()
{
    ++g_functorCount;
}

} // namespace

TEST_CASE("testing callee objects")
{
    SUBCASE("CallbackFunctor")
    {
        fge::CallbackFunctor<int, int, int> functor(&multiply);

        REQUIRE(functor.call(3, 4) == 12);
        REQUIRE(functor.check(reinterpret_cast<void*>(&multiply)));
        REQUIRE_FALSE(functor.check(nullptr));
    }

    SUBCASE("CallbackLambda with arguments")
    {
        int const offset = 5;
        auto lambda = [offset](int a, int b) { return a + b + offset; };
        fge::CallbackLambda<int, int, int> callback(lambda);

        REQUIRE(callback.call(1, 2) == 8);
        REQUIRE_FALSE(callback.check(&lambda)); //Always false
        REQUIRE_FALSE(callback.check(nullptr));
    }

    SUBCASE("CallbackLambda ignoring arguments")
    {
        fge::CallbackLambda<int, int, int> callback([]() { return 7; });
        REQUIRE(callback.call(1, 2) == 7);
    }

    SUBCASE("CallbackLambda must release the captured data")
    {
        auto data = std::make_shared<int>(0);
        {
            fge::CallbackLambda<void> callback([data]() { ++*data; });
            REQUIRE(data.use_count() == 2);
            callback.call();
            REQUIRE(*data == 1);
        }
        REQUIRE(data.use_count() == 1);
    }

    SUBCASE("CallbackObjectFunctor")
    {
        TestObject object;
        TestObject otherObject;
        fge::CallbackObjectFunctor<int, TestObject, int> functor(&TestObject::addAndGet, &object);

        REQUIRE(functor.call(3) == 3);
        REQUIRE(functor.call(4) == 7);
        REQUIRE(object._count == 7);
        REQUIRE(otherObject._count == 0);
        REQUIRE(functor.check(&object));
        REQUIRE_FALSE(functor.check(&otherObject));
    }
}

TEST_CASE("testing static helpers")
{
    SUBCASE("unique pointer")
    {
        using Helpers = fge::CallbackStaticHelpers<int, fge::CalleeUniquePtr<int, int>, int>;
        TestObject object;

        auto functor = Helpers::newFunctor([](int value) { return value * 2; });
        auto lambda = Helpers::newLambda([&object](int value) { return object._count + value; });
        auto objectFunctor = Helpers::newObjectFunctor(&TestObject::addAndGet, &object);

        REQUIRE(functor->call(4) == 8);
        REQUIRE(objectFunctor->call(3) == 3);
        REQUIRE(lambda->call(1) == 4);
    }

    SUBCASE("shared pointer")
    {
        using Helpers = fge::CallbackStaticHelpers<int, fge::CalleeSharedPtr<int, int>, int>;

        auto lambda = Helpers::newLambda([](int value) { return value + 1; });
        auto const copy = lambda;

        REQUIRE(lambda.use_count() == 2);
        REQUIRE(copy->call(1) == 2);
    }
}

TEST_CASE("testing CallbackLambda from an object method")
{
    //Same kind of signature as the command handler
    using Helpers = fge::CallbackStaticHelpers<fge::Property,
                                               fge::CalleeUniquePtr<fge::Property, int, fge::Property const&>,
                                               int,
                                               fge::Property const&>;
    fge::Property const arg{1};
    TestObject object;

    SUBCASE("return value converted to TReturn")
    {
        auto state = Helpers::newLambda(&TestObject::getState, &object);
        REQUIRE(state->call(0, arg).get<TestStates>() == TestStates::STATE_C);

        auto name = Helpers::newLambda(&TestObject::getName, &object);
        REQUIRE(name->call(0, arg).get<std::string>() == "test");

        auto count = Helpers::newLambda(&TestObject::incrementAndGet, &object);
        REQUIRE(count->call(0, arg).get<int>() == 1);
        REQUIRE(count->call(0, arg).get<int>() == 2);
        REQUIRE(object._count == 2);
    }

    SUBCASE("return value of the same type")
    {
        auto callback = Helpers::newLambda(&TestObject::getProperty, &object);
        REQUIRE(callback->call(0, arg).get<int>() == 42);
    }

    SUBCASE("method returning void")
    {
        auto callback = Helpers::newLambda(&TestObject::increment, &object);
        REQUIRE(callback->call(0, arg).isType(fge::Property::Types::PTYPE_NULL));
        REQUIRE(object._count == 1);
    }

    SUBCASE("method from a base class")
    {
        auto increment = Helpers::newLambda(&TestObjectBase::baseIncrement, &object);
        increment->call(0, arg);
        REQUIRE(object._count == 1);

        //The type of &TestObject::baseGetCount is a pointer to a member of TestObjectBase
        auto getCount = Helpers::newLambda(&TestObject::baseGetCount, &object);
        REQUIRE(getCount->call(0, arg).get<int>() == 1);

        auto virtualIncrement = Helpers::newLambda(&TestObjectBase::virtualIncrement, &object);
        virtualIncrement->call(0, arg);
        REQUIRE(object._count == 11);
    }

    SUBCASE("const object")
    {
        TestObject const& constObject = object;
        auto callback = Helpers::newLambda(&TestObject::getState, &constObject);
        REQUIRE(callback->call(0, arg).get<TestStates>() == TestStates::STATE_C);
    }

    SUBCASE("TReturn is void")
    {
        fge::CallbackHandler<int> onEvent;
        using VoidHelpers = fge::CallbackHandler<int>::StaticHelpers;

        onEvent.add(VoidHelpers::newLambda(&TestObject::increment, &object));
        onEvent.add(VoidHelpers::newLambda(&TestObject::incrementAndGet, &object)); //Returned value is discarded
        onEvent.add(VoidHelpers::newLambda(&TestObject::getState, &object));
        onEvent.call(100);
        REQUIRE(object._count == 2);
    }
}

TEST_CASE("testing object functor callback")
{
    fge::CallbackHandler<int> onEvent;
    TestObject object;
    TestObject otherObject;

    onEvent.addObjectFunctor(&TestObject::add, &object);
    onEvent.addObjectFunctor(&TestObject::add, &otherObject);

    onEvent.call(2);
    REQUIRE(object._count == 2);
    REQUIRE(otherObject._count == 2);

    SUBCASE("removing using the object pointer")
    {
        onEvent.delPtr(&object);
        onEvent.call(3);
        REQUIRE(object._count == 2);
        REQUIRE(otherObject._count == 5);
    }

    SUBCASE("removing every callback of the same object")
    {
        onEvent.addObjectFunctor(&TestObject::add, &object);
        onEvent.call(1);
        REQUIRE(object._count == 4);
        onEvent.delPtr(&object);
        onEvent.call(1);
        REQUIRE(object._count == 4);
        REQUIRE(otherObject._count == 4);
    }

    SUBCASE("method from a base class")
    {
        onEvent.clear();
        onEvent.addObjectFunctor(&TestObjectBase::baseAdd, &object);
        onEvent.call(5);
        REQUIRE(object._count == 7);
        REQUIRE(otherObject._count == 2);
    }
}

TEST_CASE("testing removing a callback with its pointer")
{
    fge::CallbackHandler<> onEvent;
    int first = 0;
    int second = 0;
    int third = 0;

    auto* firstCallback = onEvent.addLambda([&]() { ++first; });
    auto* secondCallback = onEvent.addLambda([&]() { ++second; });
    onEvent.addLambda([&]() { ++third; });

    SUBCASE("only the wanted callback is removed")
    {
        onEvent.del(secondCallback);
        onEvent.call();
        REQUIRE(first == 1);
        REQUIRE(second == 0);
        REQUIRE(third == 1);

        onEvent.del(firstCallback);
        onEvent.call();
        REQUIRE(first == 1);
        REQUIRE(second == 0);
        REQUIRE(third == 2);
    }

    SUBCASE("unknown callback")
    {
        fge::CallbackLambda<void> unknown([]() {});
        onEvent.del(&unknown);
        onEvent.del(nullptr);
        onEvent.call();
        REQUIRE(first == 1);
        REQUIRE(second == 1);
        REQUIRE(third == 1);
    }

    SUBCASE("removing itself and another one in a call")
    {
        int count = 0;
        fge::CallbackBase<void>* callback = nullptr;
        callback = onEvent.addLambda([&]() {
            ++count;
            onEvent.del(firstCallback);
            onEvent.del(callback);
        });

        onEvent.call();
        onEvent.call();
        REQUIRE(count == 1);
        REQUIRE(first == 1);
        REQUIRE(second == 2);
        REQUIRE(third == 2);
    }

    SUBCASE("the subscriber is detached with its last callback")
    {
        int count = 0;
        TestSubscriberObject object(count);
        auto* a = onEvent.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);
        auto* b = onEvent.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);

        onEvent.del(a);
        REQUIRE(object._detachCount == 0);
        onEvent.call();
        REQUIRE(count == 1);

        onEvent.del(b);
        REQUIRE(object._detachCount == 1);
        onEvent.call();
        REQUIRE(count == 1);
    }
}

TEST_CASE("testing subscriber lifetime")
{
    int count = 0;

    SUBCASE("subscriber destroyed before the handler")
    {
        fge::CallbackHandler<> onEvent;
        {
            TestSubscriberObject object(count);
            onEvent.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);
            onEvent.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);
            onEvent.call();
            REQUIRE(count == 2);
        }
        onEvent.call();
        REQUIRE(count == 2);
    }

    SUBCASE("handler destroyed before the subscriber")
    {
        TestSubscriberObject object(count);
        {
            fge::CallbackHandler<> onEvent;
            onEvent.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);
            onEvent.call();
        }
        REQUIRE(count == 1);
        REQUIRE(object._detachCount == 1);
    }

    SUBCASE("subscriber destroyed in a call")
    {
        fge::CallbackHandler<> onEvent;
        auto object = std::make_unique<TestSubscriberObject>(count);

        onEvent.addLambda([&]() { object.reset(); });
        onEvent.addObjectFunctor(&TestSubscriberObject::increment, object.get(), object.get());
        onEvent.call();
        REQUIRE(count == 0);
    }

    SUBCASE("one subscriber with multiple handlers")
    {
        fge::CallbackHandler<> onEventA;
        fge::CallbackHandler<> onEventB;
        TestSubscriberObject object(count);
        onEventA.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);
        onEventB.addObjectFunctor(&TestSubscriberObject::increment, &object, &object);

        onEventA.delSub(&object);
        onEventA.call();
        REQUIRE(count == 0);
        onEventB.call();
        REQUIRE(count == 1);

        object.detachAll();
        onEventB.call();
        REQUIRE(count == 1);
    }
}

TEST_CASE("testing callback handler copy")
{
    fge::CallbackHandler<> onEvent;
    int count = 0;
    onEvent.addLambda([&]() { ++count; });

    //Callbacks are not copied
    fge::CallbackHandler<> copy(onEvent);
    copy.call();
    REQUIRE(count == 0);

    //Callbacks are not replaced
    int copyCount = 0;
    copy.addLambda([&]() { ++copyCount; });
    copy = onEvent;
    copy.call();
    REQUIRE(count == 0);
    REQUIRE(copyCount == 1);

    onEvent.call();
    REQUIRE(count == 1);
}

TEST_CASE("testing callback order")
{
    fge::CallbackHandler<> onEvent;
    std::vector<int> order;

    onEvent.addLambda([&]() { order.push_back(1); });
    onEvent.addLambda([&]() { order.push_back(2); });
    onEvent.addLambda([&]() { order.push_back(3); });
    onEvent.call();
    REQUIRE(order == std::vector<int>{1, 2, 3});
}

TEST_CASE("testing callback with a reference argument")
{
    fge::CallbackHandler<int&> onEvent;
    onEvent.addLambda([](int& value) { value += 1; });
    onEvent.addLambda([](int& value) { value *= 10; });

    int value = 1;
    onEvent.call(value);
    REQUIRE(value == 20);
}

TEST_CASE("testing clear in a call")
{
    fge::CallbackHandler<> onEvent;
    int count = 0;

    onEvent.addLambda([&]() { ++count; });
    onEvent.addLambda([&]() { onEvent.clear(); });
    onEvent.addLambda([&]() { ++count; });

    onEvent.call();
    REQUIRE(count == 1);
    onEvent.call();
    REQUIRE(count == 1);
}

TEST_CASE("testing callback hook")
{
    fge::CallbackHandler<int*, int> onEvent;
    fge::CallbackHandler<int*, int> onHooked;
    onHooked.addFunctor(func);

    int number = 0;

    SUBCASE("calls are propagated in one direction")
    {
        int directCount = 0;
        onEvent.addLambda([&]() { ++directCount; });
        onEvent.hook(onHooked);

        onEvent.call(&number, 3);
        REQUIRE(number == 3);
        REQUIRE(directCount == 1);

        onHooked.call(&number, 2);
        REQUIRE(number == 5);
        REQUIRE(directCount == 1);
    }

    SUBCASE("callbacks added after the hook are called")
    {
        onEvent.hook(onHooked);
        onHooked.addFunctor(func);
        onEvent.call(&number, 3);
        REQUIRE(number == 6);
    }

    SUBCASE("chained hooks")
    {
        fge::CallbackHandler<int*, int> onFirst;
        onFirst.hook(onEvent);
        onEvent.hook(onHooked);
        onFirst.call(&number, 4);
        REQUIRE(number == 4);
    }

    SUBCASE("hooking itself does nothing")
    {
        onHooked.hook(onHooked);
        onHooked.call(&number, 1);
        REQUIRE(number == 1);
    }

    SUBCASE("removing a hook with its subscriber")
    {
        {
            fge::Subscriber subscriber;
            onEvent.hook(onHooked, &subscriber);
            onEvent.call(&number, 1);
            REQUIRE(number == 1);
        }
        onEvent.call(&number, 1);
        REQUIRE(number == 1);
    }
}

TEST_CASE("testing unique callback handler")
{
    fge::UniqueCallbackHandler<> onEvent;
    int count = 0;
    auto funcCount = [&]() { ++count; };

    SUBCASE("calling without callback")
    {
        onEvent.call();
        REQUIRE(count == 0);
    }

    SUBCASE("setting a callback replaces the last one")
    {
        int otherCount = 0;
        onEvent.setLambda(funcCount);
        onEvent.call();
        onEvent.call();
        REQUIRE(count == 2);

        onEvent.setLambda([&]() { ++otherCount; });
        onEvent.call();
        REQUIRE(count == 2);
        REQUIRE(otherCount == 1);
    }

    SUBCASE("clear")
    {
        onEvent.setLambda(funcCount);
        onEvent.clear();
        onEvent.call();
        REQUIRE(count == 0);
    }

    SUBCASE("functor")
    {
        g_functorCount = 0;
        onEvent.setFunctor(&incrementFunctorCount);
        onEvent.call();
        REQUIRE(g_functorCount == 1);
        onEvent.delPtr(reinterpret_cast<void*>(&incrementFunctorCount));
        onEvent.call();
        REQUIRE(g_functorCount == 1);
    }

    SUBCASE("object functor")
    {
        TestObject object;
        TestObject otherObject;
        onEvent.setObjectFunctor(&TestObject::increment, &object);
        onEvent.delPtr(&otherObject);
        onEvent.call();
        REQUIRE(object._count == 1);
        onEvent.delPtr(&object);
        onEvent.call();
        REQUIRE(object._count == 1);
    }

    SUBCASE("removing with the callback pointer")
    {
        auto* callback = onEvent.setLambda(funcCount);

        fge::CallbackLambda<void> unknown([]() {});
        onEvent.del(&unknown);
        onEvent.call();
        REQUIRE(count == 1);

        onEvent.del(callback);
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("removing with the subscriber")
    {
        TestSubscriberObject object(count);
        fge::Subscriber otherSubscriber;
        onEvent.setObjectFunctor(&TestSubscriberObject::increment, &object, &object);

        onEvent.delSub(&otherSubscriber);
        onEvent.delSub(nullptr);
        onEvent.call();
        REQUIRE(count == 1);

        onEvent.delSub(&object);
        REQUIRE(object._detachCount == 1);
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("subscriber destroyed before the handler")
    {
        {
            fge::Subscriber subscriber;
            onEvent.setLambda(funcCount, &subscriber);
            onEvent.call();
            REQUIRE(count == 1);
        }
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("replacing the subscriber")
    {
        fge::Subscriber subscriber;
        {
            TestSubscriberObject oldSubscriber(count);
            onEvent.setLambda(funcCount, &oldSubscriber);
            onEvent.setLambda(funcCount, &subscriber);
            REQUIRE(oldSubscriber._detachCount == 1);
        }
        //The destruction of the old subscriber must not remove the new callback
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("replacing the callback in a call")
    {
        onEvent.setLambda([&]() {
            count += 10;
            onEvent.setLambda(funcCount);
        });
        onEvent.call();
        REQUIRE(count == 10);
        onEvent.call();
        REQUIRE(count == 11);
    }

    SUBCASE("clear in a call")
    {
        onEvent.setLambda([&]() {
            ++count;
            onEvent.clear();
        });
        onEvent.call();
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("removing with the subscriber in a call")
    {
        fge::Subscriber subscriber;
        onEvent.setLambda([&]() {
            ++count;
            onEvent.delSub(&subscriber);
        }, &subscriber);
        onEvent.call();
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("callback with arguments")
    {
        fge::UniqueCallbackHandler<int*, int> onEventArgs;
        int number = 0;
        onEventArgs.setFunctor(func);
        onEventArgs.call(&number, 3);
        onEventArgs.call(&number, 4);
        REQUIRE(number == 7);
    }
}

TEST_CASE("testing callback with an argument passed by value")
{
    fge::CallbackHandler<std::string> onEvent;
    std::string const text = "every callback must receive this text";
    std::vector<std::string> results;

    onEvent.addLambda([&](std::string value) { results.push_back(std::move(value)); });
    onEvent.addLambda([&](std::string value) { results.push_back(std::move(value)); });
    onEvent.addLambda([&](std::string const& value) { results.push_back(value); });

    onEvent.call(text);
    REQUIRE(results == std::vector<std::string>{text, text, text});
}

TEST_CASE("testing recursive call")
{
    fge::CallbackHandler<> onEvent;

    SUBCASE("a callback must not be destroyed while it is running")
    {
        auto token = std::make_shared<int>(0);
        std::weak_ptr<int> const weakToken = token;
        bool aliveAfterCall = false;
        int otherCount = 0;

        fge::CallbackBase<void>* callback = nullptr;
        callback = onEvent.addLambda([&, token]() {
            //Copy what we need on the stack, as the captures are destroyed with the callback
            auto const& localWeakToken = weakToken;
            auto& localAliveAfterCall = aliveAfterCall;

            onEvent.del(callback);
            onEvent.call();
            localAliveAfterCall = !localWeakToken.expired();
        });
        onEvent.addLambda([&]() { ++otherCount; });
        token.reset();

        onEvent.call();
        REQUIRE(aliveAfterCall);
        REQUIRE(otherCount == 2); //One from the recursive call, one from the first call

        //The removed callback is released by the next call
        onEvent.call();
        REQUIRE(otherCount == 3);
        REQUIRE(weakToken.expired());
    }

    SUBCASE("a running callback must not be replaced by a new one")
    {
        auto token = std::make_shared<int>(0);
        std::weak_ptr<int> const weakToken = token;
        bool aliveAfterCall = false;
        int addedCount = 0;

        fge::CallbackBase<void>* callback = nullptr;
        callback = onEvent.addLambda([&, token]() {
            auto const& localWeakToken = weakToken;
            auto& localAliveAfterCall = aliveAfterCall;

            onEvent.del(callback);
            onEvent.call();
            localAliveAfterCall = !localWeakToken.expired();
        });
        //Only called by the recursive call, at this moment the first callback is removed but still running
        fge::CallbackBase<void>* adder = nullptr;
        adder = onEvent.addLambda([&]() {
            onEvent.del(adder);
            onEvent.addLambda([&]() { ++addedCount; });
        });
        token.reset();

        onEvent.call();
        REQUIRE(aliveAfterCall);
        REQUIRE(addedCount > 0);
    }

    SUBCASE("every callback is called by each call")
    {
        int depth = 0;
        int first = 0;
        int last = 0;
        onEvent.addLambda([&]() { ++first; });
        onEvent.addLambda([&]() {
            if (depth < 2)
            {
                ++depth;
                onEvent.call();
            }
        });
        onEvent.addLambda([&]() { ++last; });

        onEvent.call();
        REQUIRE(first == 3);
        REQUIRE(last == 3);
    }
}

TEST_CASE("testing unique callback handler clear with a subscriber")
{
    fge::UniqueCallbackHandler<> onEvent;
    int count = 0;
    TestSubscriberObject oldSubscriber(count);

    onEvent.setObjectFunctor(&TestSubscriberObject::increment, &oldSubscriber, &oldSubscriber);
    onEvent.clear();
    CHECK(oldSubscriber._detachCount == 1);

    {
        fge::Subscriber newSubscriber;
        onEvent.setLambda([&]() { ++count; }, &newSubscriber);
        onEvent.call();
        REQUIRE(count == 1);
    }

    //The new subscriber is destroyed, the callback must be removed
    onEvent.call();
    REQUIRE(count == 1);
}

TEST_CASE("testing unique callback handler removing itself in a call")
{
    fge::UniqueCallbackHandler<> onEvent;
    int count = 0;

    SUBCASE("with the callback pointer")
    {
        fge::CallbackBase<void>* callback = nullptr;
        callback = onEvent.setLambda([&]() {
            ++count;
            onEvent.del(callback);
        });
        onEvent.call();
        onEvent.call();
        REQUIRE(count == 1);
    }

    SUBCASE("with an unknown callback pointer")
    {
        onEvent.setLambda([&]() {
            ++count;
            onEvent.del(nullptr);
        });
        onEvent.call();
        onEvent.call();
        REQUIRE(count == 2);
    }

    SUBCASE("a callback replaced in a call is kept after a recursive call")
    {
        int newCount = 0;
        onEvent.setLambda([&]() {
            ++count;
            onEvent.setLambda([&]() { ++newCount; });
            onEvent.call();
        });
        onEvent.call();
        REQUIRE(count == 1);
        REQUIRE(newCount == 1);

        onEvent.call();
        REQUIRE(count == 1);
        REQUIRE(newCount == 2);
    }

    SUBCASE("the callback is kept after an exception")
    {
        onEvent.setLambda([&]() {
            ++count;
            throw std::runtime_error("test");
        });
        REQUIRE_THROWS_AS(onEvent.call(), std::runtime_error);
        REQUIRE_THROWS_AS(onEvent.call(), std::runtime_error);
        REQUIRE(count == 2);
    }
}

TEST_CASE("testing unique callback handler delPtr")
{
    fge::UniqueCallbackHandler<> onEvent;

    SUBCASE("without callback")
    {
        int dummy = 0;
        onEvent.delPtr(&dummy);
        onEvent.delPtr(nullptr);
        onEvent.call();
    }

    SUBCASE("removing itself in a call")
    {
        struct SelfRemovingObject
        {
            void run()
            {
                ++this->_count;
                this->_handler->delPtr(this);
            }
            fge::UniqueCallbackHandler<>* _handler;
            int _count{0};
        };

        SelfRemovingObject object{&onEvent};
        onEvent.setObjectFunctor(&SelfRemovingObject::run, &object);
        onEvent.call();
        onEvent.call();
        REQUIRE(object._count == 1);
    }
}
