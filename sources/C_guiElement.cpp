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

#include "FastEngine/C_guiElement.hpp"
#include "FastEngine/C_scene.hpp"

namespace fge
{

fge::CallbackHandler<fge::Vector2f const&> GuiElement::_onGlobalGuiScaleChange;
fge::Vector2f GuiElement::_GlobalGuiScale{1.0f, 1.0f};

GuiElementContext::GuiElementContext(fge::GuiElementHandler& handler) :
        g_handler(&handler),
        g_keepAliveObject(&handler.getKeepAliveObjects())
{}
GuiElementContext::GuiElementContext(fge::GuiElementHandler* handler, GuiElementContext const& r) :
        g_mouseGuiPosition(r.g_mouseGuiPosition),
        g_mousePosition(r.g_mousePosition),
        g_handler(handler != nullptr ? handler : r.g_handler),
        g_keepAliveObject(r.g_keepAliveObject != nullptr
                                  ? r.g_keepAliveObject
                                  : (handler != nullptr ? &handler->getKeepAliveObjects() : nullptr))
{}

bool GuiElementContext::verifyPriority(fge::GuiElement const* element) const
{
    if (element == nullptr)
    { //Should not really happen
        return false;
    }
    if (this->g_prioritizedElement == nullptr)
    {
        return true;
    }
    if (element->getPriority() > this->g_prioritizedElement->getPriority())
    {
        return true;
    }
    return false;
}

void GuiElementContext::keepAlive(fge::ObjectDataShared const& object) const
{
    if (this->g_keepAliveObject && object)
    {
        if (auto parent = object->getParent().lock())
        {
            this->g_keepAliveObject->push_back(parent);
        }
        this->g_keepAliveObject->push_back(object);
    }
}
void GuiElementContext::keepAlive(fge::ObjectDataShared&& object) const
{
    if (this->g_keepAliveObject && object)
    {
        if (auto parent = object->getParent().lock())
        {
            this->g_keepAliveObject->push_back(parent);
        }
        this->g_keepAliveObject->push_back(std::move(object));
    }
}
void GuiElementContext::clearKeptAliveObjects() const
{
    if (this->g_keepAliveObject)
    {
        this->g_keepAliveObject->clear();
    }
}

//GuiElementHandler

void GuiElementHandler::setEventCallback()
{
    this->detachAll();
    this->g_event->_onMouseWheel.addObjectFunctor(&fge::GuiElementHandler::onMouseWheelScrolled, this, this);
    this->g_event->_onMouseButtonDown.addObjectFunctor(&fge::GuiElementHandler::onMouseButtonPressed, this, this);
    this->g_event->_onMouseButtonUp.addObjectFunctor(&fge::GuiElementHandler::onMouseButtonReleased, this, this);
    this->g_event->_onMouseMotion.addObjectFunctor(&fge::GuiElementHandler::onMouseMoved, this, this);

    auto const size = this->g_target->getView().getSize();
    this->_onGuiResized.call(*this, size);
    this->_lastSize = size;
}

void GuiElementHandler::onMouseWheelScrolled(fge::Event const& evt, SDL_MouseWheelEvent const& arg)
{
    fge::GuiElementContext context{*this};
    context.setMousePosition(fge::Event::WindowCoordsToPixels(arg.windowID, {arg.mouse_x, arg.mouse_y}));
    context.setMouseGuiPosition(this->g_target->mapFramebufferCoordsToWorldSpace(context.getMousePosition(),
                                                                                 this->g_target->getDefaultView()));

    this->_onGuiVerify.call(evt, SDL_EVENT_MOUSE_WHEEL, context);

    if (context.getPrioritizedElement() != nullptr)
    {
        if (context.getPrioritizedElement()->isRecursive())
        {
            context.setRecursivity(true);
            auto* element = context.getPrioritizedElement();
            context.setPrioritizedElement(nullptr);
            element->onGuiVerify(evt, SDL_EVENT_MOUSE_WHEEL, context);
            if (context.getPrioritizedElement() == nullptr)
            {
                context.setPrioritizedElement(element);
            }
        }
        context.getPrioritizedElement()->_onGuiMouseWheelScrolled.call(evt, arg, context);
    }

    context.clearKeptAliveObjects();
}
void GuiElementHandler::onMouseButtonPressed(fge::Event const& evt, SDL_MouseButtonEvent const& arg)
{
    fge::GuiElementContext context{*this};
    context.setMousePosition(fge::Event::WindowCoordsToPixels(arg.windowID, {arg.x, arg.y}));
    context.setMouseGuiPosition(this->g_target->mapFramebufferCoordsToWorldSpace(context.getMousePosition(),
                                                                                 this->g_target->getDefaultView()));

    this->_onGuiVerify.call(evt, SDL_EVENT_MOUSE_BUTTON_DOWN, context);

    if (context.getPrioritizedElement() != nullptr)
    {
        if (context.getPrioritizedElement()->isRecursive())
        {
            context.setRecursivity(true);
            auto* element = context.getPrioritizedElement();
            context.setPrioritizedElement(nullptr);
            element->onGuiVerify(evt, SDL_EVENT_MOUSE_BUTTON_DOWN, context);
            if (context.getPrioritizedElement() == nullptr)
            {
                context.setPrioritizedElement(element);
            }
        }
        context.getPrioritizedElement()->_onGuiMouseButtonPressed.call(evt, arg, context);
    }

    context.clearKeptAliveObjects();
}
void GuiElementHandler::onMouseButtonReleased(fge::Event const& evt, SDL_MouseButtonEvent const& arg)
{
    fge::GuiElementContext context{*this};
    context.setMousePosition(fge::Event::WindowCoordsToPixels(arg.windowID, {arg.x, arg.y}));
    context.setMouseGuiPosition(this->g_target->mapFramebufferCoordsToWorldSpace(context.getMousePosition(),
                                                                                 this->g_target->getDefaultView()));

    this->_onGuiVerify.call(evt, SDL_EVENT_MOUSE_BUTTON_UP, context);

    if (context.getPrioritizedElement() != nullptr)
    {
        if (context.getPrioritizedElement()->isRecursive())
        {
            context.setRecursivity(true);
            auto* element = context.getPrioritizedElement();
            context.setPrioritizedElement(nullptr);
            element->onGuiVerify(evt, SDL_EVENT_MOUSE_BUTTON_UP, context);
            if (context.getPrioritizedElement() == nullptr)
            {
                context.setPrioritizedElement(element);
            }
        }
        context.getPrioritizedElement()->_onGuiMouseButtonReleased.call(evt, arg, context);
    }

    context.clearKeptAliveObjects();
}
void GuiElementHandler::onMouseMoved(fge::Event const& evt, SDL_MouseMotionEvent const& arg)
{
    fge::GuiElementContext context{*this};
    context.setMousePosition(fge::Event::WindowCoordsToPixels(arg.windowID, {arg.x, arg.y}));
    context.setMouseGuiPosition(this->g_target->mapFramebufferCoordsToWorldSpace(context.getMousePosition(),
                                                                                 this->g_target->getDefaultView()));

    this->_onGuiVerify.call(evt, SDL_EVENT_MOUSE_MOTION, context);

    if (context.getPrioritizedElement() != nullptr)
    {
        if (context.getPrioritizedElement()->isRecursive())
        {
            context.setRecursivity(true);
            auto* element = context.getPrioritizedElement();
            context.setPrioritizedElement(nullptr);
            element->onGuiVerify(evt, SDL_EVENT_MOUSE_MOTION, context);
            if (context.getPrioritizedElement() == nullptr)
            {
                context.setPrioritizedElement(element);
            }
        }
        context.getPrioritizedElement()->_onGuiMouseMoved.call(evt, arg, context);
    }

    context.clearKeptAliveObjects();
}

void GuiElementHandler::checkViewSize()
{
    if (this->g_target == nullptr)
    {
        return;
    }

    if (this->g_target->getView().getSize() != this->_lastSize)
    {
        auto const size = this->g_target->getView().getSize();
        this->_onGuiResized.call(*this, size);
        this->_lastSize = size;
    }
}

std::vector<fge::ObjectDataShared> const& GuiElementHandler::getKeepAliveObjects() const
{
    return this->g_keepAliveObjects;
}
std::vector<fge::ObjectDataShared>& GuiElementHandler::getKeepAliveObjects()
{
    return this->g_keepAliveObjects;
}

} // namespace fge
