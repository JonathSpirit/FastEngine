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

#include "FastEngine/graphic/C_surface.hpp"
#include "SDL3_image/SDL_image.h"
#include "glm/ext/scalar_constants.hpp"
#include <cmath>

namespace fge
{

Surface::Surface() :
        g_surface(nullptr)
{}

Surface::Surface(int width, int height, fge::Color const& color) :
        g_surface(nullptr)
{
    this->create(width, height, color);
}

Surface::Surface(Surface const& r) :
        g_surface(nullptr)
{
    if (r.g_surface != nullptr)
    {
        this->g_surface = SDL_DuplicateSurface(r.g_surface);
    }
}

Surface::Surface(Surface&& r) noexcept :
        g_surface(r.g_surface)
{
    r.g_surface = nullptr;
}

Surface::Surface(SDL_Surface* newSurface) :
        g_surface(newSurface)
{}

Surface::~Surface()
{
    this->clear();
}

Surface& Surface::operator=(Surface const& r)
{
    this->clear();
    if (r.g_surface != nullptr)
    {
        this->g_surface = SDL_DuplicateSurface(r.g_surface);
    }
    return *this;
}

Surface& Surface::operator=(Surface&& r) noexcept
{
    this->clear();
    this->g_surface = r.g_surface;
    r.g_surface = nullptr;
    return *this;
}

void Surface::clear()
{
    if (this->g_surface != nullptr)
    {
        SDL_DestroySurface(this->g_surface);
        this->g_surface = nullptr;
    }
}

bool Surface::create(int width, int height, fge::Color const& color)
{
    this->clear();
    this->g_surface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    this->fillRect(std::nullopt, color);
    return this->g_surface != nullptr;
}

bool Surface::loadFromFile(std::filesystem::path const& filePath)
{
    this->clear();
    SDL_Surface* surface = IMG_Load(filePath.string().c_str());

    if (surface != nullptr)
    {
        this->g_surface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        return this->g_surface != nullptr;
    }
    return false;
}
bool Surface::loadFromMemory(void const* data, std::size_t size)
{
    this->clear();
    SDL_IOStream* IOStream = SDL_IOFromConstMem(data, static_cast<int>(size));
    SDL_Surface* surface = IMG_Load_IO(IOStream, true);

    if (surface != nullptr)
    {
        this->g_surface = SDL_ConvertSurface(surface, SDL_PIXELFORMAT_RGBA32);
        SDL_DestroySurface(surface);
        return this->g_surface != nullptr;
    }
    return false;
}

bool Surface::saveToFile(std::filesystem::path const& filePath) const
{
    return IMG_SavePNG(this->g_surface, filePath.string().c_str());
}

fge::Vector2i Surface::getSize() const
{
    if (this->g_surface == nullptr)
    {
        return {0, 0};
    }
    return {this->g_surface->w, this->g_surface->h};
}

void Surface::createMaskFromColor(fge::Color const& color, uint8_t alpha)
{
    if (this->g_surface == nullptr)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            auto pixel = this->getPixel(w, h).value();
            if (pixel == color)
            {
                pixel._a = alpha;
                this->setPixel(w, h, pixel);
            }
        }
    }
}

bool Surface::setPixel(int x, int y, fge::Color const& color)
{
    if (this->g_surface == nullptr)
    {
        return false;
    }
    if (x < 0 || y < 0 || x >= this->g_surface->w || y >= this->g_surface->h)
    {
        return false;
    }

    auto const* const pixelFormatDetails = SDL_GetPixelFormatDetails(this->g_surface->format);
    auto* const targetPixel = reinterpret_cast<uint32_t*>(
            static_cast<uint8_t*>(this->g_surface->pixels) + static_cast<std::ptrdiff_t>(y * this->g_surface->pitch) +
            static_cast<std::ptrdiff_t>(x * pixelFormatDetails->bytes_per_pixel));

    *targetPixel = SDL_MapRGBA(pixelFormatDetails, SDL_GetSurfacePalette(this->g_surface), color._r, color._g, color._b,
                               color._a);

    return true;
}

std::optional<fge::Color> Surface::getPixel(int x, int y) const
{
    if (this->g_surface == nullptr)
    {
        return std::nullopt;
    }
    if (x < 0 || y < 0 || x >= this->g_surface->w || y >= this->g_surface->h)
    {
        return std::nullopt;
    }

    auto const* const pixelFormatDetails = SDL_GetPixelFormatDetails(this->g_surface->format);
    auto* const targetPixel = reinterpret_cast<uint32_t*>(
            static_cast<uint8_t*>(this->g_surface->pixels) + static_cast<std::ptrdiff_t>(y * this->g_surface->pitch) +
            static_cast<std::ptrdiff_t>(x * pixelFormatDetails->bytes_per_pixel));

    SDL_Color result;
    SDL_GetRGBA(*targetPixel, pixelFormatDetails, SDL_GetSurfacePalette(this->g_surface), &result.r, &result.g,
                &result.b, &result.a);

    return fge::Color{result};
}

void Surface::setCircle(int x, int y, unsigned int radius, fge::Color const& color)
{
    if (this->g_surface == nullptr || radius == 0)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            if (std::sqrt((w - x) * (w - x) + (h - y) * (h - y)) <= radius)
            {
                this->setPixel(w, h, color);
            }
        }
    }
}

void Surface::flipHorizontally()
{
    if (this->g_surface == nullptr)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w / 2; ++w)
        {
            auto pixelLeft = this->getPixel(w, h).value();
            auto pixelRight = this->getPixel(this->g_surface->w - w - 1, h).value();

            this->setPixel(w, h, pixelRight);
            this->setPixel(this->g_surface->w - w - 1, h, pixelLeft);
        }
    }
}

void Surface::flipVertically()
{
    if (this->g_surface == nullptr)
    {
        return;
    }

    for (int w = 0; w < this->g_surface->w; ++w)
    {
        for (int h = 0; h < this->g_surface->h / 2; ++h)
        {
            auto pixelTop = this->getPixel(w, h).value();
            auto pixelBottom = this->getPixel(w, this->g_surface->h - h - 1).value();

            this->setPixel(w, h, pixelBottom);
            this->setPixel(w, this->g_surface->h - h - 1, pixelTop);
        }
    }
}

void Surface::stretch(int width, int height, SDL_ScaleMode scaleMode)
{
    if (this->g_surface == nullptr || width <= 0 || height <= 0)
    {
        return;
    }

    SDL_Surface* stretchedSurface = SDL_CreateSurface(width, height, SDL_PIXELFORMAT_RGBA32);
    if (stretchedSurface == nullptr)
    {
        return;
    }

    SDL_Rect const srcRect{0, 0, this->g_surface->w, this->g_surface->h};
    SDL_Rect const dstRect{0, 0, width, height};

    SDL_BlitSurfaceScaled(this->g_surface, &srcRect, stretchedSurface, &dstRect, scaleMode);

    SDL_DestroySurface(this->g_surface);
    this->g_surface = stretchedSurface;
}
void Surface::shear(float angle, ShearBaseSides side)
{
    if (this->g_surface == nullptr)
    {
        return;
    }

    angle = glm::radians(angle);

    //Compute the new width after shear
    int const deltaWidth = static_cast<int>(std::tan(std::abs(angle)) * static_cast<float>(this->g_surface->h));

    Surface shearedSurface(deltaWidth + this->g_surface->w, this->g_surface->h, Color::Transparent);
    if (shearedSurface.get() == nullptr)
    {
        return;
    }

    // Apply shear transformation
    for (int h = 0; h < this->g_surface->h; ++h)
    {
        int offset{};
        if (side == ShearBaseSides::Top)
        {
            offset = static_cast<int>(static_cast<float>(h) * std::tan(angle));
        }
        else
        {
            offset = static_cast<int>(static_cast<float>(this->g_surface->h - h) * std::tan(angle));
        }
        if (angle < 0.0f)
        {
            offset += deltaWidth;
        }

        for (int w = 0; w < this->g_surface->w; ++w)
        {
            auto pixel = this->getPixel(w, h).value();
            shearedSurface.setPixel(w + offset, h, pixel);
        }
    }

    *this = std::move(shearedSurface);
}

bool Surface::blitSurface(Surface const& src,
                          std::optional<SDL_Rect> const& srcRect,
                          std::optional<SDL_Rect> const& dstRect)
{
    if (this->g_surface == nullptr)
    {
        return false;
    }

    return SDL_BlitSurface(src.get(), srcRect.has_value() ? &srcRect.value() : nullptr, this->g_surface,
                           dstRect.has_value() ? &dstRect.value() : nullptr);
}

bool Surface::fillRect(std::optional<SDL_Rect> const& rect, fge::Color const& color)
{
    if (this->g_surface == nullptr)
    {
        return false;
    }
    return SDL_FillSurfaceRect(this->g_surface, rect.has_value() ? &rect.value() : nullptr,
                               SDL_MapRGBA(SDL_GetPixelFormatDetails(this->g_surface->format),
                                           SDL_GetSurfacePalette(this->g_surface), color._r, color._g, color._b,
                                           color._a));
}

bool Surface::addBorder(int borderSize, fge::Color const& color)
{
    if (this->g_surface == nullptr)
    {
        return false;
    }
    SDL_Surface* transparentBorderSurface = SDL_CreateSurface(
            this->g_surface->w + borderSize * 2, this->g_surface->h + borderSize * 2, this->g_surface->format);
    if (transparentBorderSurface == nullptr)
    {
        return false;
    }

    SDL_FillSurfaceRect(transparentBorderSurface, nullptr,
                        SDL_MapRGBA(SDL_GetPixelFormatDetails(transparentBorderSurface->format),
                                    SDL_GetSurfacePalette(transparentBorderSurface), color._r, color._g, color._b,
                                    color._a));

    SDL_Rect dstrect{borderSize, borderSize, this->g_surface->w, this->g_surface->h};
    SDL_BlitSurface(this->g_surface, nullptr, transparentBorderSurface, &dstrect);

    SDL_DestroySurface(this->g_surface);
    this->g_surface = transparentBorderSurface;
    return true;
}

void Surface::addCircle(int x, int y, unsigned int radius, fge::Color const& color)
{
    if (this->g_surface == nullptr || radius == 0)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            if (std::sqrt(static_cast<float>((w - x) * (w - x)) + static_cast<float>((h - y) * (h - y))) <=
                static_cast<float>(radius))
            {
                this->setPixel(w, h, color);
            }
        }
    }
}

void Surface::addUnfilledCircle(int x,
                                int y,
                                float startAngle,
                                float endAngle,
                                unsigned int radius,
                                AngleDirections direction,
                                fge::Color const& color)
{
    if (this->g_surface == nullptr || radius == 0)
    {
        return;
    }

    // Normalize angles
    startAngle = startAngle > 360.0f ? std::fmod(startAngle, 360.0f) : startAngle;
    endAngle = endAngle > 360.0f ? std::fmod(endAngle, 360.0f) : endAngle;
    if (startAngle < 0.0f)
    {
        startAngle += 360.0f;
    }
    if (endAngle < 0.0f)
    {
        endAngle += 360.0f;
    }
    if (endAngle < startAngle)
    {
        endAngle += 360.0f;
    }
    if (startAngle == endAngle)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            float angle = std::atan2(static_cast<float>(h - y), static_cast<float>(w - x)) * 180.0f / glm::pi<float>();
            if (angle < 0.0f)
            {
                angle += 360.0f;
            }
            if (direction == AngleDirections::CounterClockwise)
            {
                angle = 360.0f - angle;
            }

            if (std::sqrt(static_cast<float>((w - x) * (w - x)) + static_cast<float>((h - y) * (h - y))) <=
                        static_cast<float>(radius) &&
                angle >= startAngle && angle <= endAngle)
            {
                this->setPixel(w, h, color);
            }
        }
    }
}

void Surface::addHollowCircle(int x, int y, unsigned int startRadius, unsigned int endRadius, fge::Color const& color)
{
    if (this->g_surface == nullptr || startRadius == 0 || endRadius == 0 || endRadius <= startRadius)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            auto const distance =
                    std::sqrt(static_cast<float>((w - x) * (w - x)) + static_cast<float>((h - y) * (h - y)));
            if (distance >= static_cast<float>(startRadius) && distance <= static_cast<float>(endRadius))
            {
                this->setPixel(w, h, color);
            }
        }
    }
}

void Surface::addUnfilledHollowCircle(int x,
                                      int y,
                                      float startAngle,
                                      float endAngle,
                                      unsigned int startRadius,
                                      unsigned int endRadius,
                                      AngleDirections direction,
                                      fge::Color const& color)
{
    if (this->g_surface == nullptr || startRadius == 0 || endRadius == 0 || endRadius <= startRadius)
    {
        return;
    }

    // Normalize angles
    startAngle = startAngle > 360.0f ? std::fmod(startAngle, 360.0f) : startAngle;
    endAngle = endAngle > 360.0f ? std::fmod(endAngle, 360.0f) : endAngle;
    if (startAngle < 0.0f)
    {
        startAngle += 360.0f;
    }
    if (endAngle < 0.0f)
    {
        endAngle += 360.0f;
    }
    if (endAngle < startAngle)
    {
        endAngle += 360.0f;
    }
    if (startAngle == endAngle)
    {
        return;
    }

    for (int h = 0; h < this->g_surface->h; ++h)
    {
        for (int w = 0; w < this->g_surface->w; ++w)
        {
            float angle = std::atan2(static_cast<float>(h - y), static_cast<float>(w - x)) * 180.0f / glm::pi<float>();
            if (angle < 0.0f)
            {
                angle += 360.0f;
            }
            if (direction == AngleDirections::CounterClockwise)
            {
                angle = 360.0f - angle;
            }

            auto const distance =
                    std::sqrt(static_cast<float>((w - x) * (w - x)) + static_cast<float>((h - y) * (h - y)));
            if (distance >= static_cast<float>(startRadius) && distance <= static_cast<float>(endRadius) &&
                angle >= startAngle && angle <= endAngle)
            {
                this->setPixel(w, h, color);
            }
        }
    }
}

void Surface::set(SDL_Surface* surface)
{
    this->clear();
    this->g_surface = surface;
}

SDL_Surface* Surface::get() const
{
    return this->g_surface;
}

fge::Vector2f Surface::normalizeTextureCoords(fge::Vector2i const& coords) const
{
    if (this->g_surface == nullptr)
    {
        return {0.0f, 0.0f};
    }
    return {static_cast<float>(coords.x) / static_cast<float>(this->g_surface->w),
            static_cast<float>(coords.y) / static_cast<float>(this->g_surface->h)};
}
fge::RectFloat Surface::normalizeTextureRect(fge::RectInt const& rect) const
{
    if (this->g_surface == nullptr)
    {
        return {{0.0f, 0.0f}, {0.0f, 0.0f}};
    }

    return {{static_cast<float>(rect._x) / static_cast<float>(this->g_surface->w),
             static_cast<float>(rect._y) / static_cast<float>(this->g_surface->h)},
            {static_cast<float>(rect._width) / static_cast<float>(this->g_surface->w),
             static_cast<float>(rect._height) / static_cast<float>(this->g_surface->h)}};
}

} // namespace fge
