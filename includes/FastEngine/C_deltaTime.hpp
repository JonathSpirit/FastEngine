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

#ifndef _FGE_C_DELTATIME_HPP_INCLUDED
#define _FGE_C_DELTATIME_HPP_INCLUDED

#include <chrono>

namespace fge
{

/**
 * \brief Default duration type of the engine
 * \ingroup time
 *
 * Should be used to accumulate time (timers, animations, ...) as it have the same resolution
 * as the std::chrono::steady_clock on most platforms, so no time is lost between frames.
 */
using Duration = std::chrono::nanoseconds;

/**
 * \brief Convert any duration to a floating point number of seconds
 * \ingroup time
 *
 * \tparam TFloat The floating point type
 * \param duration The duration to convert
 * \return The duration in seconds
 */
template<class TFloat = float, class TRep, class TPeriod>
[[nodiscard]] constexpr TFloat ToSeconds(std::chrono::duration<TRep, TPeriod> const& duration) noexcept
{
    return std::chrono::duration<TFloat>(duration).count();
}
/**
 * \brief Convert any duration to a floating point number of milliseconds
 * \ingroup time
 *
 * \tparam TFloat The floating point type
 * \param duration The duration to convert
 * \return The duration in milliseconds
 */
template<class TFloat = float, class TRep, class TPeriod>
[[nodiscard]] constexpr TFloat ToMilliseconds(std::chrono::duration<TRep, TPeriod> const& duration) noexcept
{
    return std::chrono::duration<TFloat, std::milli>(duration).count();
}

/**
 * \class DeltaTime
 * \ingroup time
 * \brief The elapsed time between two updates
 *
 * The time is stored as an integer fge::Duration to avoid any drift when accumulated,
 * floating point conversions are computed on demand.
 *
 * This class is implicitly constructible from any std::chrono::duration
 * (the value is truncated to the resolution of fge::Duration) and implicitly convertible to fge::Duration.
 */
class DeltaTime
{
public:
    using Type = fge::Duration;

    constexpr DeltaTime() noexcept = default;
    template<class TRep, class TPeriod>
    constexpr DeltaTime(std::chrono::duration<TRep, TPeriod> const& duration) noexcept :
            g_delta(std::chrono::duration_cast<Type>(duration))
    {}

    /**
     * \brief Get the delta time
     *
     * \return The delta time as a fge::Duration
     */
    [[nodiscard]] constexpr Type get() const noexcept { return this->g_delta; }
    [[nodiscard]] constexpr operator Type() const noexcept { return this->g_delta; }

    /**
     * \brief Convert the delta time to any std::chrono::duration
     *
     * The conversion is done with std::chrono::duration_cast.
     *
     * \tparam TDuration The target std::chrono::duration type
     * \return The converted delta time
     */
    template<class TDuration>
    [[nodiscard]] constexpr TDuration to() const noexcept
    {
        return std::chrono::duration_cast<TDuration>(this->g_delta);
    }

    /**
     * \brief Get the delta time in seconds
     *
     * \return The delta time as a floating point number of seconds
     */
    [[nodiscard]] constexpr float seconds() const noexcept { return fge::ToSeconds(this->g_delta); }
    /**
     * \brief Get the delta time in milliseconds
     *
     * \return The delta time as a floating point number of milliseconds
     */
    [[nodiscard]] constexpr float milliseconds() const noexcept { return fge::ToMilliseconds(this->g_delta); }

private:
    Type g_delta{0};
};

} // namespace fge

#endif // _FGE_C_DELTATIME_HPP_INCLUDED
