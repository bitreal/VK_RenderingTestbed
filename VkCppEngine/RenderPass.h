#pragma once

#include "DescriptorSetLayoutBuilder.h"

#include <vulkan/vulkan.h>

#include <vector>


class VkGeneralResources;
class VkHelper;


class RenderPass
{

public:

    RenderPass(VkGeneralResources* vkGeneralResources, VkHelper* vkHelper) 
        : m_vkGeneralResources{ vkGeneralResources }, 
        m_vkHelper{ vkHelper }
    {

    }

    VkRenderPass m_renderPass;
    
    virtual void createRenderPass();
    virtual void createFrameBuffer();

    void destroyRenderPass();
    virtual void destroyFrameBuffer();

    virtual void beginPass(VkCommandBuffer commandBuffer, int imageIdx, VkClearColorValue backgroundColor) = 0;
    void endPass(VkCommandBuffer commandBuffer);

protected:

    VkGeneralResources* m_vkGeneralResources;
    VkHelper* m_vkHelper;

    std::vector<VkFramebuffer> m_swapchainFramebuffers;

    VkFormat m_depthFormat;
    VkImage m_depthImage;
    VkDeviceMemory m_depthImageMemory;
    VkImageView m_depthImageView;

};


class ForwardRenderPass : public RenderPass 
{

public:

    ForwardRenderPass(VkGeneralResources* vkGeneralResources, VkHelper* vkHelper) 
        : RenderPass(vkGeneralResources, vkHelper)
    {
    }

    void createRenderPass() override;
    void createFrameBuffer() override;

    void destroyFrameBuffer() override;

    void beginPass(VkCommandBuffer commandBuffer, int imageIdx, VkClearColorValue backgroundColor) override;
};


class DeferredRenderPass : public RenderPass 
{

public:

    struct FrameResources 
    {
        VkDescriptorSet attachmentsDescriptorSet;
    };

    DescriptorSetLayoutBuilder m_frameBufferAttachments_descriptorSetLayout;

    std::vector<FrameResources> m_framesResources;

    DeferredRenderPass(VkGeneralResources* vkGeneralResources, VkHelper* vkHelper, int maxFramesInFlight)
        : RenderPass(vkGeneralResources, vkHelper)
    {
        m_framesResources.resize(maxFramesInFlight);
    }

    void createRenderPass() override;
    void createFrameBuffer() override;
    void createDescriptorSetLayout();
    void createDescriptorSets(VkDescriptorPool descriptorPool);

    void destroyFrameBuffer() override;
    void destroyDescriptorSetLayout();

    void beginPass(VkCommandBuffer commandBuffer, int imageIdx, VkClearColorValue backgroundColor) override;
    void nextSubPass(VkCommandBuffer commandBuffer);

private:

    VkFormat m_albedoFormat;
    VkImage m_albedoImage;
    VkDeviceMemory m_albedoImageMemory;
    VkImageView m_albedoImageView;

    VkFormat m_normalFormat;
    VkImage m_normalImage;
    VkDeviceMemory m_normalImageMemory;
    VkImageView m_normalImageView;

};

