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

#ifndef _FGE_C_CALLBACKHANDLER_HPP_INCLUDED
#define _FGE_C_CALLBACKHANDLER_HPP_INCLUDED

#include "FastEngine/C_subscription.hpp"
#include <memory>
#include <mutex>
#include <vector>

namespace fge
{

/**
 * \class CallbackBase
 * \ingroup callback
 * \brief Base class for callbacks
 *
 * \tparam Types The list of arguments types passed to the callback
 */
template<class TReturn, class... Types>
class CallbackBase
{
public:
    virtual ~CallbackBase() = default;

    virtual TReturn call(Types... args) = 0;
    virtual bool check(void* ptr) = 0;
};

/**
 * \class CallbackFunctor
 * \ingroup callback
 * \brief Callback functor
 *
 * \tparam Types The list of arguments types passed to the functor
 */
template<class TReturn, class... Types>
class CallbackFunctor : public fge::CallbackBase<TReturn, Types...>
{
public:
    using CallbackFunction = TReturn (*)(Types... args);

    /**
     * \brief Constructor
     *
     * \param func The callback function
     */
    explicit CallbackFunctor(CallbackFunction func);
    ~CallbackFunctor() override = default;

    /**
     * \brief Call the callback function with the given arguments
     *
     * \param args The list of arguments
     */
    TReturn call(Types... args) override;
    /**
     * \brief Check if the given pointer is the same as the one used to construct the functor
     *
     * \param ptr The pointer to check
     * \return \b True if the given pointer is the same as the one used to construct the functor
     */
    inline bool check(void* ptr) override;

protected:
    CallbackFunction g_function;
};

/**
 * \class CallbackLambda
 * \ingroup callback
 * \brief Callback lambda (with/without capture)
 *
 * \tparam Types The list of arguments types passed to the lambda
 */
template<class TReturn, class... Types>
class CallbackLambda : public fge::CallbackBase<TReturn, Types...>
{
public:
    /**
     * \brief Constructor
     *
     * \tparam TLambda The lambda type
     * \param lambda The callback lambda
     */
    template<typename TLambda>
    explicit CallbackLambda(TLambda const& lambda);

    /**
     * \brief Constructor from an object functor without arguments
     *
     * The functor is wrapped in a lambda, the arguments passed to the callback are ignored.
     * The return type of the method can be different from TReturn :
     * - if TReturn is void, the returned value is discarded.
     * - if the method returns void, a default constructed TReturn is returned.
     * - otherwise, the returned value is used to construct a TReturn.
     *
     * \tparam TMethodObject The class that declares the method (TObject or one of its base classes)
     * \tparam TObjectReturn The return type of the method
     * \tparam TObject The object type
     * \param func The method of the object
     * \param object The object pointer
     */
    template<class TMethodObject, class TObjectReturn, class TObject>
    CallbackLambda(TObjectReturn (TMethodObject::*func)(), TObject* object);
    template<class TMethodObject, class TObjectReturn, class TObject>
    CallbackLambda(TObjectReturn (TMethodObject::*func)() const, TObject* object);

    ~CallbackLambda() override;

    /**
     * \brief Call the callback function with the given arguments
     *
     * \param args The list of arguments
     */
    TReturn call(Types... args) override;
    /**
     * \brief Always return false
     *
     * \param ptr The pointer to check (unused)
     * \return \b False
     */
    inline bool check(void* ptr) override;

protected:
    void* g_lambda;
    TReturn (*g_executeLambda)(void*, Types...);
    void (*g_deleteLambda)(void*);
};

/**
 * \class CallbackObjectFunctor
 * \ingroup callback
 * \brief Callback functor of a method with an object
 *
 * \tparam Types The list of arguments types passed to the functor
 * \tparam TObject The object type
 */
template<class TReturn, class TObject, class... Types>
class CallbackObjectFunctor : public fge::CallbackBase<TReturn, Types...>
{
public:
    using CallbackFunctionObject = TReturn (TObject::*)(Types... args);

    /**
     * \brief Constructor
     *
     * \param func The callback method of the object
     * \param object The object pointer
     */
    CallbackObjectFunctor(CallbackFunctionObject func, TObject* object);
    ~CallbackObjectFunctor() override = default;

    /**
     * \brief Call the callback method with the given arguments
     *
     * \param args The list of arguments
     */
    TReturn call(Types... args) override;
    /**
     * \brief Check if the given object pointer is the same as the one used to construct the functor
     *
     * \param ptr The object pointer to check
     * \return \b True if the given object pointer is the same as the one used to construct the functor
     */
    inline bool check(void* ptr) override;

protected:
    CallbackFunctionObject g_functionObj;
    TObject* g_object;
};

template<class TReturn, class... Types>
using CalleeUniquePtr = std::unique_ptr<fge::CallbackBase<TReturn, Types...>>;
template<class TReturn, class... Types>
using CalleeSharedPtr = std::shared_ptr<fge::CallbackBase<TReturn, Types...>>;

/**
 * \struct CallbackStaticHelpers
 * \ingroup callback
 * \brief This struct helper is used to create callbacks
 *
 * \tparam TCalleePtr The callback pointer type, can be CalleeUniquePtr or CalleeSharedPtr
 * \tparam Types The list of arguments types passed to the functor
 */
template<class TReturn, class TCalleePtr, class... Types>
struct CallbackStaticHelpers
{
    using CalleePtr = TCalleePtr;

    /**
     * \brief Helper function to create a new callback functor
     *
     * \param func The callback function
     * \return The callback pointer
     */
    [[nodiscard]] inline static CalleePtr
    newFunctor(typename fge::CallbackFunctor<TReturn, Types...>::CallbackFunction func)
    {
        return CalleePtr{new fge::CallbackFunctor<TReturn, Types...>(func)};
    }

    /**
     * \brief Helper function to create a new callback lambda
     *
     * \tparam TLambda The lambda type
     * \param lambda The callback lambda
     * \return The callback pointer
     */
    template<typename TLambda>
    [[nodiscard]] inline static CalleePtr newLambda(TLambda const& lambda)
    {
        return CalleePtr{new fge::CallbackLambda<TReturn, Types...>(lambda)};
    }
    /**
     * \brief Helper function to create a new callback lambda from an object functor without arguments
     *
     * \see CallbackLambda
     *
     * \tparam TMethodObject The class that declares the method (TObject or one of its base classes)
     * \tparam TObjectReturn The return type of the method
     * \tparam TObject The object type
     * \param func The method of the object
     * \param object The object pointer
     * \return The callback pointer
     */
    template<class TMethodObject, class TObjectReturn, class TObject>
    [[nodiscard]] inline static CalleePtr newLambda(TObjectReturn (TMethodObject::*func)(), TObject* object)
    {
        return CalleePtr{new fge::CallbackLambda<TReturn, Types...>(func, object)};
    }
    template<class TMethodObject, class TObjectReturn, class TObject>
    [[nodiscard]] inline static CalleePtr newLambda(TObjectReturn (TMethodObject::*func)() const, TObject* object)
    {
        return CalleePtr{new fge::CallbackLambda<TReturn, Types...>(func, object)};
    }

    /**
     * \brief Helper function to create a new callback object functor
     *
     * \tparam TObject The object type
     * \param func The callback method of the object
     * \param object The object pointer
     * \return The callback pointer
     */
    template<class TObject>
    [[nodiscard]] inline static CalleePtr
    newObjectFunctor(typename fge::CallbackObjectFunctor<TReturn, TObject, Types...>::CallbackFunctionObject func,
                     TObject* object)
    {
        return CalleePtr{new fge::CallbackObjectFunctor<TReturn, TObject, Types...>(func, object)};
    }
};

/**
 * \class CallbackHandler
 * \ingroup callback
 * \brief This class is used to handle callbacks in a safe way
 *
 * Every callback muse use the same template parameters Types than a handler.
 * This class is thread-safe.
 *
 * This class inherits from Subscription to be able to subscribe to it. When a subscriber is
 * added to a handler and is destroyed, all the callbacks related to this subscriber are automatically removed.
 *
 * \see Subscription
 *
 * \tparam Types The list of arguments types passed to the callbacks
 */
template<class... Types>
class CallbackHandler : public fge::Subscription
{
public:
    using CalleePtr = CalleeUniquePtr<void, Types...>;
    using StaticHelpers = CallbackStaticHelpers<void, CalleePtr, Types...>;

    CallbackHandler() = default;
    ~CallbackHandler() override = default;

    /**
     * \brief Copy constructor that does nothing
     */
    CallbackHandler([[maybe_unused]] fge::CallbackHandler<Types...> const& n) :
            fge::Subscription() {};
    /**
     * \brief Move constructor prohibited
     */
    CallbackHandler(fge::CallbackHandler<Types...>&& n) = delete;

    /**
     * \brief Copy operator that does nothing
     */
    fge::CallbackHandler<Types...>& operator=([[maybe_unused]] fge::CallbackHandler<Types...> const& n)
    {
        return *this;
    };
    /**
     * \brief Move operator prohibited
     */
    fge::CallbackHandler<Types...>& operator=(fge::CallbackHandler<Types...>&& n) = delete;

    /**
     * \brief Clear the list of callbacks
     */
    inline void clear();

    /**
     * \brief Add a new callback to the list
     *
     * A subscriber can be passed to this function to "categorize" the callback. The
     * subscriber will be used to remove the group of callbacks related to him later.
     *
     * You can pass a nullptr to the subscriber parameter if you don't want to use it, if so
     * the callback will be added to the default group.
     *
     * To facilitate your code, you can use the helper methods addFunctor(), addLambda() and addObjectFunctor().
     *
     * \param callback The new callback to add
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    inline fge::CallbackBase<void, Types...>* add(CalleePtr&& callback, fge::Subscriber* subscriber = nullptr);

    /**
     * \brief Helper method to add a callback functor
     *
     * \see add()
     *
     * \param func The callback function
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    inline fge::CallbackFunctor<void, Types...>*
    addFunctor(typename fge::CallbackFunctor<void, Types...>::CallbackFunction func,
               fge::Subscriber* subscriber = nullptr);
    /**
     * \brief Helper method to add a callback lambda
     *
     * \see add()
     *
     * \tparam TLambda The lambda type
     * \param lambda The callback lambda
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    template<typename TLambda>
    inline fge::CallbackLambda<void, Types...>* addLambda(TLambda const& lambda, fge::Subscriber* subscriber = nullptr);
    /**
     * \brief Helper method to add a callback object functor
     *
     * \see add()
     *
     * \tparam TObject The object type
     * \param func The callback method of the object
     * \param object The object pointer
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    template<class TObject>
    inline fge::CallbackObjectFunctor<void, TObject, Types...>*
    addObjectFunctor(typename fge::CallbackObjectFunctor<void, TObject, Types...>::CallbackFunctionObject func,
                     TObject* object,
                     Subscriber* subscriber = nullptr);

    /**
     * \brief Remove a callback from the list
     *
     * You can remove a callback with the specified function/object pointer.
     *
     * \param ptr The function/object pointer to remove
     */
    void delPtr(void* ptr);
    /**
     * \brief Remove a callback from the list
     *
     * Remove a group of callbacks with the specified subscriber or nullptr for the default group.
     *
     * \param subscriber The subscriber associated to the group of callbacks
     */
    void delSub(fge::Subscriber* subscriber);
    /**
     * \brief Remove a callback from the list
     *
     * Remove a callback with the specified pointer.
     *
     * \param callback The callback to remove
     */
    void del(fge::CallbackBase<void, Types...>* callback);

    /**
     * \brief Call all the callbacks with the given arguments
     *
     * \param args The list of arguments
     */
    void call(Types... args);

    /**
     * \brief Hook a callback handler to this handler
     *
     * This will propagate the calls from this handler to the given handler of the same type.
     *
     * \warning The other handler must remain valid during the lifetime of this handler as it is not
     * cleared automatically.
     *
     * \param handler Another handler of the same type
     * \param subscriber The subscriber associated with this handler
     */
    void hook(fge::CallbackHandler<Types...>& handler, fge::Subscriber* subscriber = nullptr);

protected:
    /**
     * \brief This method is called when a subscriber is destroyed (destructor called)
     *
     * This avoid calling the callbacks when the subscriber is destroyed.
     *
     * \param subscriber The subscriber that is destroyed (or going to be destroyed)
     */
    void onDetach(fge::Subscriber* subscriber) override;

private:
    struct CalleeData
    {
        inline CalleeData(CalleePtr&& f, fge::Subscriber* subscriber) :
                _f(std::move(f)),
                _subscriber(subscriber)
        {}

        CalleePtr _f;
        fge::Subscriber* _subscriber = nullptr;
        bool _markedForDeletion = false;
        unsigned int _runningCount = 0; ///< Number of calls currently running this callee (can be recursive)
    };
    using CalleeList = std::vector<CalleeData>;

    struct ScopedCounter
    {
        explicit ScopedCounter(unsigned int& counter) :
                _counter(counter)
        {
            ++this->_counter;
        }
        ~ScopedCounter() { --this->_counter; }

        unsigned int& _counter;
    };
    struct ScopedRunningCallee
    {
        ScopedRunningCallee(CalleeList& callees, std::size_t index) :
                _callees(callees),
                _index(index)
        {
            ++this->_callees[this->_index]._runningCount;
        }
        ~ScopedRunningCallee() { --this->_callees[this->_index]._runningCount; }

        //Keep the index and not a reference, as the list can be reallocated during the call
        CalleeList& _callees;
        std::size_t _index;
    };

    CalleeList g_callees;
    unsigned int g_callDepth{0}; ///< Number of call() currently running (can be recursive)

    mutable std::recursive_mutex g_mutex;
};

/**
 * \class UniqueCallbackHandler
 * \ingroup callback
 * \brief This class is used for cases where only one callback is needed
 *
 * \see CallbackHandler
 *
 * \tparam Types The list of arguments types passed to the callbacks
 */
template<class... Types>
class UniqueCallbackHandler : public fge::UniqueSubscription
{
public:
    using CalleePtr = CalleeUniquePtr<void, Types...>;
    using StaticHelpers = CallbackStaticHelpers<void, CalleePtr, Types...>;

    UniqueCallbackHandler() = default;
    ~UniqueCallbackHandler() override = default;

    /**
     * \brief Copy constructor that does nothing
     */
    UniqueCallbackHandler([[maybe_unused]] fge::UniqueCallbackHandler<Types...> const& n) :
            fge::UniqueSubscription()
    {}
    /**
     * \brief Move constructor prohibited
     */
    UniqueCallbackHandler(fge::CallbackHandler<Types...>&& n) = delete;

    /**
     * \brief Copy operator that does nothing
     */
    fge::CallbackHandler<Types...>& operator=([[maybe_unused]] fge::CallbackHandler<Types...> const& n)
    {
        return *this;
    };
    /**
     * \brief Move operator prohibited
     */
    fge::CallbackHandler<Types...>& operator=(fge::CallbackHandler<Types...>&& n) = delete;

    inline void clear();

    /**
     * \brief Set a new callback to the handler, replacing the previous one if it exists
     *
     * \see fge::CallbackHandler::add()
     *
     * \param callback The new callback to set
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    inline fge::CallbackBase<void, Types...>* set(CalleePtr&& callback, fge::Subscriber* subscriber = nullptr);

    /**
     * \brief Helper method to set a callback functor
     *
     * \see fge::CallbackHandler::add()
     *
     * \param func The callback function
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    inline fge::CallbackFunctor<void, Types...>*
    setFunctor(typename fge::CallbackFunctor<void, Types...>::CallbackFunction func,
               fge::Subscriber* subscriber = nullptr);
    /**
     * \brief Helper method to set a callback lambda
     *
     * \see fge::CallbackHandler::add()
     *
     * \tparam TLambda The lambda type
     * \param lambda The callback lambda
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    template<typename TLambda>
    inline fge::CallbackLambda<void, Types...>* setLambda(TLambda const& lambda, fge::Subscriber* subscriber = nullptr);
    /**
     * \brief Helper method to set a callback object functor
     *
     * \see fge::CallbackHandler::add()
     *
     * \tparam TObject The object type
     * \param func The callback method of the object
     * \param object The object pointer
     * \param subscriber The subscriber to use to categorize the callback
     * \return The callback pointer
     */
    template<class TObject>
    inline fge::CallbackObjectFunctor<void, TObject, Types...>*
    setObjectFunctor(typename fge::CallbackObjectFunctor<void, TObject, Types...>::CallbackFunctionObject func,
                     TObject* object,
                     Subscriber* subscriber = nullptr);

    /**
     * \brief Remove the callback if the function/object pointer is the same as the one used to construct the callback
     *
     * \param ptr The function/object pointer to remove
     */
    void delPtr(void* ptr);
    /**
     * \brief Remove the callback if the subscriber is the same as the one used to construct the callback
     *
     * \param subscriber The potential subscriber associated to the callback to remove
     */
    void delSub(fge::Subscriber* subscriber);
    /**
     * \brief Remove the callback if the callback pointer is the same as the one used to construct the callback
     *
     * \param callback The callback to remove
     */
    void del(fge::CallbackBase<void, Types...>* callback);

    /**
     * \brief Call the callback with the given arguments
     *
     * \param args The list of arguments
     */
    void call(Types... args);

protected:
    /**
     * \brief This method is called when a subscriber is destroyed (destructor called)
     *
     * This avoids calling the callbacks when the subscriber is destroyed.
     *
     * \param subscriber The subscriber that is destroyed (or going to be destroyed)
     */
    void onDetach(fge::Subscriber* subscriber) override;

private:
    struct CalleeData
    {
        inline CalleeData(CalleePtr&& f, fge::Subscriber* subscriber) :
                _f(std::move(f)),
                _subscriber(subscriber)
        {}

        CalleePtr _f;
        fge::Subscriber* _subscriber = nullptr;
    };

    struct ScopedCallee
    {
        explicit ScopedCallee(UniqueCallbackHandler& handler) :
                _handler(handler),
                _callee(std::move(handler.g_callee._f))
        {
            this->_handler.g_runningCallee = this->_callee.get();
        }
        ~ScopedCallee()
        {
            if (this->_handler.g_runningCallee == this->_callee.get())
            {
                this->_handler.g_callee._f = std::move(this->_callee);
                this->_handler.g_runningCallee = nullptr;
            }
        }

        UniqueCallbackHandler& _handler;
        CalleePtr _callee;
    };

    CalleeData g_callee{nullptr, nullptr};
    ///The callee that is currently running, or nullptr if there is none or if it was removed/replaced during the call
    fge::CallbackBase<void, Types...>* g_runningCallee{nullptr};

    mutable std::recursive_mutex g_mutex;
};

} // namespace fge

#include "FastEngine/C_callback.inl"

#endif // _FGE_C_CALLBACKHANDLER_HPP_INCLUDED
