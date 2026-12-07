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

#ifndef _FGE_GRAPHIC_C_RENDERDUMMY_HPP_INCLUDED
#define _FGE_GRAPHIC_C_RENDERDUMMY_HPP_INCLUDED

#include "FastEngine/fge_extern.hpp"
#include "FastEngine/graphic/C_renderTarget.hpp"

namespace fge
{

namespace vulkan
{

class Context;

} // namespace vulkan

class FGE_API RenderDummy : public fge::RenderTarget
{
public:
    explicit RenderDummy(fge::vulkan::Context const& context);
    ~RenderDummy() override;

    void destroy() final;

    [[nodiscard]] uint32_t prepareNextFrame(VkCommandBufferInheritanceInfo const* inheritanceInfo,
                                            uint64_t timeout_ns) override;
    void beginRenderPass(uint32_t imageIndex) override;
    void endRenderPass() override;
    void display(uint32_t imageIndex) override;

    [[nodiscard]] Vector2u getSize() const override;

    [[nodiscard]] VkExtent2D getExtent2D() const override;
    [[nodiscard]] fge::vulkan::CommandBuffer& getCommandBuffer() const override;
    [[nodiscard]] VkRenderPass getRenderPass() const override;

private:
    void init();

    mutable fge::vulkan::CommandBuffer g_commandBuffer;
};

} // namespace fge


#endif // _FGE_GRAPHIC_C_RENDERDUMMY_HPP_INCLUDED
