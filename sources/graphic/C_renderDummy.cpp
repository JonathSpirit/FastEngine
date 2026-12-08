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

#include "FastEngine/graphic/C_renderDummy.hpp"
#include "FastEngine/vulkan/C_context.hpp"

namespace fge
{

RenderDummy::RenderDummy(fge::vulkan::Context const& context) :
        RenderTarget(context)
{
    this->init();
    this->initialize();
}

RenderDummy::~RenderDummy()
{
    this->destroy();
}

void RenderDummy::destroy() {}

uint32_t RenderDummy::prepareNextFrame([[maybe_unused]] VkCommandBufferInheritanceInfo const* inheritanceInfo,
                                       [[maybe_unused]] uint64_t timeout_ns)
{
    this->getContext().startMainRenderTarget(*this);
    return 0; //always return 0 instead of FGE_RENDER_BAD_IMAGE_INDEX
}
void RenderDummy::beginRenderPass([[maybe_unused]] uint32_t imageIndex) {}
void RenderDummy::endRenderPass() {}
void RenderDummy::display([[maybe_unused]] uint32_t imageIndex)
{
    this->getContext().clearGraphicsCommandBuffers();
    this->getContext().endMainRenderTarget(*this);
}

[[nodiscard]] Vector2u RenderDummy::getSize() const
{
    return {0, 0};
}

VkExtent2D RenderDummy::getExtent2D() const
{
    return {0, 0};
}
fge::vulkan::CommandBuffer* RenderDummy::getCommandBuffer() const
{
    return nullptr;
}
fge::vulkan::GraphicPipeline::RenderPassData RenderDummy::getRenderPass() const
{
    return {VK_NULL_HANDLE, 0};
}

void RenderDummy::init()
{
    this->destroy();
}

} // namespace fge
