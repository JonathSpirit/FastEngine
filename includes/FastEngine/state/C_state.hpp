#ifndef _FGE_C_STATE_HPP_INCLUDED
#define _FGE_C_STATE_HPP_INCLUDED

#include "FastEngine/C_callback.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string_view>

namespace fge
{

template<std::size_t N>
struct CompTimeStr
{
    char data[N]{};

    consteval CompTimeStr(char const (&str)[N]) { std::copy_n(str, N, data); }

    [[nodiscard]] consteval bool operator==(CompTimeStr<N> const str) const
    {
        return std::equal(str.data, str.data + N, data);
    }

    template<std::size_t N2>
    [[nodiscard]] consteval bool operator==([[maybe_unused]] CompTimeStr<N2> const s) const
    {
        return false;
    }

    template<std::size_t N2>
    [[nodiscard]] consteval CompTimeStr<N + N2 - 1> operator+(CompTimeStr<N2> const str) const
    {
        char newChar[N + N2 - 1]{};
        std::copy_n(data, N - 1, newChar);
        std::copy_n(str.data, N2, newChar + N - 1);
        return newChar;
    }

    [[nodiscard]] consteval char operator[](std::size_t n) const { return data[n]; }

    [[nodiscard]] consteval std::size_t size() const { return N - 1; }
};

template<std::size_t s1, std::size_t s2>
[[nodiscard]] consteval auto operator+(CompTimeStr<s1> fs, char const (&str)[s2])
{
    return fs + CompTimeStr<s2>(str);
}

template<std::size_t s1, std::size_t s2>
[[nodiscard]] consteval auto operator+(char const (&str)[s2], CompTimeStr<s1> fs)
{
    return CompTimeStr<s2>(str) + fs;
}

template<std::size_t s1, std::size_t s2>
[[nodiscard]] consteval auto operator==(CompTimeStr<s1> fs, char const (&str)[s2])
{
    return fs == CompTimeStr<s2>(str);
}

template<std::size_t s1, std::size_t s2>
[[nodiscard]] consteval auto operator==(char const (&str)[s2], CompTimeStr<s1> fs)
{
    return CompTimeStr<s2>(str) == fs;
}

class Stateful;

class BaseStateMachine
{
protected:
    constexpr BaseStateMachine() = default;
    virtual ~BaseStateMachine() = default;

public:
    [[nodiscard]] virtual constexpr std::size_t getState() const = 0;
    [[nodiscard]] constexpr std::optional<char const*> getStateString() const
    {
        return this->getString(this->getState());
    }

    [[nodiscard]] virtual constexpr std::optional<std::size_t> getIndex(std::string_view str) const = 0;
    [[nodiscard]] virtual constexpr std::optional<char const*> getString(std::size_t index) const = 0;

protected:
    virtual constexpr bool setIndex(std::size_t index) = 0;
    virtual constexpr bool setString(std::string_view str) = 0;

    friend class Stateful;
};

/**
 * \brief Interface of a state machine that can be freely modified
 */
class BaseMutableStateMachine : public BaseStateMachine
{
protected:
    constexpr BaseMutableStateMachine() = default;

public:
    using BaseStateMachine::setIndex;
    using BaseStateMachine::setString;
};

/**
 * \brief Common implementation of StateMachine and MainStateMachine
 *
 * \tparam TBase BaseMutableStateMachine (setters are public) or BaseStateMachine (setters are protected)
 */
template<class TBase, CompTimeStr... TArgs>
class BasicStateMachine : public TBase
{
public:
    class State
    {
    public:
        consteval State(std::size_t index) :
                g_index(index)
        {
            if (index >= sizeof...(TArgs))
            {
                throw std::out_of_range("StateMachine: state index out of range");
            }
        }
        template<std::size_t N>
        consteval State(char const (&str)[N]) :
                g_index(asIndex(str))
        {}

        [[nodiscard]] constexpr std::size_t getIndex() const { return this->g_index; }

    private:
        std::size_t g_index;
    };

    static_assert(sizeof...(TArgs) > 0, "StateMachine: at least one state is required");
    static_assert(sizeof...(TArgs) <= std::numeric_limits<uint16_t>::max(),
                  "StateMachine: too many states (index is sent as uint16_t)");

    explicit constexpr BasicStateMachine(State state) :
            g_index(state.getIndex())
    {}

    [[nodiscard]] constexpr std::size_t getState() const final { return this->g_index; }

    [[nodiscard]] constexpr operator std::size_t() const { return this->g_index; }

    [[nodiscard]] constexpr std::optional<std::size_t> getIndex(std::string_view str) const final
    {
        std::size_t index = 0;
        if (((std::string_view{TArgs.data} == str || (++index, false)) || ...))
        {
            return index;
        }
        return std::nullopt;
    }
    [[nodiscard]] constexpr std::optional<char const*> getString(std::size_t index) const final
    {
        auto const result = asString(index);
        if (result == nullptr)
        {
            return std::nullopt;
        }
        return result;
    }

protected:
    constexpr bool setIndex(std::size_t index) final
    {
        if (index >= sizeof...(TArgs))
        {
            return false;
        }
        this->g_index = index;
        return true;
    }
    constexpr bool setString(std::string_view str) final
    {
        std::size_t index = 0;
        if (((std::string_view{TArgs.data} == str || (++index, false)) || ...))
        {
            this->g_index = index;
            return true;
        }
        return false;
    }

public:
    template<std::size_t N>
    [[nodiscard]] static consteval std::size_t asIndex(CompTimeStr<N> str)
    {
        std::size_t index = 0;
        if (!((TArgs == str || (++index, false)) || ...))
        {
            throw std::invalid_argument("StateMachine: unknown state name");
        }
        return index;
    }
    template<std::size_t N>
    [[nodiscard]] static consteval std::size_t asIndex(char const (&str)[N])
    {
        return asIndex(CompTimeStr<N>{str});
    }

    template<std::size_t Index>
    [[nodiscard]] static consteval char const* asString()
    {
        if constexpr (Index < sizeof...(TArgs))
        {
            return stringAt<Index, TArgs...>();
        }
        else
        {
            static_assert(Index < sizeof...(TArgs), "index out of range");
            return nullptr;
        }
    }
    [[nodiscard]] static constexpr char const* asString(std::size_t index)
    {
        if (index < sizeof...(TArgs))
        {
            return stringAtRun<TArgs...>(index);
        }
        return nullptr;
    }

private:
    std::size_t g_index;

    template<std::size_t Index, CompTimeStr First, CompTimeStr... Rest>
    static consteval char const* stringAt()
    {
        if constexpr (Index == 0)
        {
            return First.data;
        }
        else
        {
            return stringAt<Index - 1, Rest...>();
        }
    }
    template<CompTimeStr First, CompTimeStr... Rest>
    static constexpr char const* stringAtRun(std::size_t index)
    {
        if (index == 0)
        {
            return First.data;
        }

        if constexpr (sizeof...(Rest) > 0)
        {
            return stringAtRun<Rest...>(index - 1);
        }
        else
        {
            return nullptr;
        }
    }
};

/**
 * \brief A StateMachine whose state can only be changed through a Stateful
 *
 * Use it as the main state machine of a Stateful object, setIndex()/setString() are not accessible
 * so every state change goes through Stateful::switchTo() and its callbacks.
 */
template<CompTimeStr... TArgs>
class StateMachine : public BasicStateMachine<BaseMutableStateMachine, TArgs...>
{
public:
    using BasicStateMachine<BaseMutableStateMachine, TArgs...>::BasicStateMachine;
    using BasicStateMachine<BaseMutableStateMachine, TArgs...>::setIndex;
    using BasicStateMachine<BaseMutableStateMachine, TArgs...>::setString;
};

template<CompTimeStr... TArgs>
class MainStateMachine final : public BasicStateMachine<BaseStateMachine, TArgs...>
{
public:
    using BasicStateMachine<BaseStateMachine, TArgs...>::BasicStateMachine;
};

namespace net
{
class NetworkTypeStateful;
} // namespace net

class Stateful
{
public:
    Stateful() = default;
    Stateful([[maybe_unused]] Stateful const& r) noexcept {}
    Stateful([[maybe_unused]] Stateful&& r) noexcept {}
    virtual ~Stateful() = default;

    Stateful& operator=([[maybe_unused]] Stateful const& r) noexcept { return *this; }
    Stateful& operator=([[maybe_unused]] Stateful&& r) noexcept { return *this; }

    [[nodiscard]] virtual BaseStateMachine& getStateMachine() = 0;
    [[nodiscard]] virtual BaseStateMachine const& getStateMachine() const = 0;

    inline bool switchTo(std::size_t newState, bool force = false)
    {
        auto const oldState = this->getStateMachine().getState();
        if (newState == oldState)
        {
            return true;
        }

        if (!this->onStateTransition(oldState, newState) && !force)
        {
            return false;
        }

        if (!this->getStateMachine().setIndex(newState))
        {
            return false;
        }

        this->_onStateChange.call(*this, oldState, newState);
        return true;
    }

    [[nodiscard]] inline std::size_t getCurrentState() const { return this->getStateMachine().getState(); }

    fge::CallbackHandler<Stateful const&, std::size_t, std::size_t> _onStateChange;
    fge::CallbackHandler<Stateful const&, std::size_t, std::size_t> _onNetworkStateChange;

protected:
    virtual bool onStateTransition([[maybe_unused]] std::size_t oldState, [[maybe_unused]] std::size_t newState)
    {
        return true;
    }
    /**
     * \brief Called before applying a state received from the network
     *
     * \warning Refusing the state will desynchronize this object until the next state change
     */
    virtual bool onNetworkStateTransition([[maybe_unused]] std::size_t oldState, [[maybe_unused]] std::size_t newState)
    {
        return true;
    }

private:
    //Only called by fge::net::NetworkTypeStateful
    bool networkSwitchTo(std::size_t newState)
    {
        auto const oldState = this->getStateMachine().getState();
        if (newState == oldState)
        {
            return true;
        }

        if (!this->onNetworkStateTransition(oldState, newState))
        {
            return false;
        }

        if (!this->getStateMachine().setIndex(newState))
        {
            return false;
        }

        this->_onNetworkStateChange.call(*this, oldState, newState);
        return true;
    }

    friend class fge::net::NetworkTypeStateful;
};

} // namespace fge

#endif // _FGE_C_STATE_HPP_INCLUDED
