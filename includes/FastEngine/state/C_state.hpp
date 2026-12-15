#ifndef _FGE_C_STATE_HPP_INCLUDED
#define _FGE_C_STATE_HPP_INCLUDED

#include <algorithm>
#include <cstddef>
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

class BaseStateMachine
{
protected:
    constexpr BaseStateMachine(std::size_t index) :
            _g_state(index)
    {}
    virtual ~BaseStateMachine() = default;

public:
    [[nodiscard]] constexpr std::size_t getState() const { return this->_g_state; }
    [[nodiscard]] constexpr std::optional<char const*> getStateString() const
    {
        return this->getString(this->_g_state);
    }

    [[nodiscard]] virtual constexpr std::optional<std::size_t> getIndex(char const* str) const = 0;
    [[nodiscard]] virtual constexpr std::optional<char const*> getString(std::size_t index) const = 0;

protected:
    std::size_t _g_state;
};

template<CompTimeStr... TArgs>
class StateMachine : public BaseStateMachine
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
        {
            if (this->g_index >= sizeof...(TArgs))
            {
                throw std::invalid_argument("StateMachine: unknown state name");
            }
        }

        [[nodiscard]] constexpr std::size_t getIndex() const { return this->g_index; }

    private:
        std::size_t g_index;
    };

    constexpr StateMachine(State state) :
            BaseStateMachine(state.getIndex())
    {}

    [[nodiscard]] constexpr std::optional<std::size_t> getIndex(char const* str) const final
    {
        std::string_view const strView{str};
        std::size_t index = 0;
        if (((std::string_view{TArgs.data} == strView || (++index, false)) || ...))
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

    template<std::size_t N>
    [[nodiscard]] static consteval std::size_t asIndex(CompTimeStr<N> str)
    {
        std::size_t index = 0;
        (void) (((TArgs == str) || (++index, false)) || ...);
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

} // namespace fge

#endif // _FGE_C_STATE_HPP_INCLUDED
