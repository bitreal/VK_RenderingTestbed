#include "RenderPass.h"

#include "VkGeneralResources.h"
#include "VkHelper.h"

#include <stdexcept>
#include <array>

// === RenderPass ===

void RenderPass::createRenderPass() {
    m_depthFormat = VkFormat::VK_FORMAT_D32_SFLOAT_S8_UINT;
}

void RenderPass::createFrameBuffer() {

    // resources

    m_vkHelper->createImage(m_vkGeneralResources->getSwapchainExtent().width, m_vkGeneralResources->getSwapchainExtent().height,
        m_depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, m_depthImage, m_depthImageMemory);
    m_depthImageView = createImageView(m_vkGeneralResources->getDevice(), m_depthImage, m_depthFormat,
        VK_IMAGE_ASPECT_DEPTH_BIT);
}

void RenderPass::destroyRenderPass()
{
    vkDestroyRenderPass(m_vkGeneralResources->getDevice(), m_renderPass, nullptr);
}

void RenderPass::destroyFrameBuffer()
{
    for (const VkFramebuffer& framebuffer : m_swapchainFramebuffers) {
        vkDestroyFramebuffer(m_vkGeneralResources->getDevice(), framebuffer, nullptr);
    }

    vkDestroyImageView(m_vkGeneralResources->getDevice(), m_depthImageView, nullptr);
    vkDestroyImage(m_vkGeneralResources->getDevice(), m_depthImage, nullptr);
    vkFreeMemory(m_vkGeneralResources->getDevice(), m_depthImageMemory, nullptr);
}

void RenderPass::endPass(VkCommandBuffer commandBuffer)
{
    vkCmdEndRenderPass(commandBuffer);
}

// === ForwardRenderPass ===

void ForwardRenderPass::createRenderPass() {
    RenderPass::createRenderPass();

    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = m_vkGeneralResources->getSwapchainImageFormat();
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VkImageLayout::VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = m_depthFormat;
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED;
    depthAttachment.finalLayout = VkImageLayout::VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VkImageLayout::VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkAttachmentReference depthAttachmentRef{};
    depthAttachmentRef.attachment = 1;
    depthAttachmentRef.layout = VkImageLayout::VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;
    subpass.pDepthStencilAttachment = &depthAttachmentRef;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, nullptr };
    std::array<VkAttachmentDescription, 2> attachments{ colorAttachment, depthAttachment };
    createInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    createInfo.pAttachments = attachments.data();
    createInfo.subpassCount = 1;
    createInfo.pSubpasses = &subpass;
    createInfo.dependencyCount = 1;
    createInfo.pDependencies = &dependency;

    if (vkCreateRenderPass(m_vkGeneralResources->getDevice(), &createInfo, nullptr, &m_renderPass) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to create render pass!");
    }
}

void ForwardRenderPass::createFrameBuffer() {

    RenderPass::createFrameBuffer();

    // fb

    m_swapchainFramebuffers.resize(m_vkGeneralResources->getSwapchainImages().size());

    for (size_t i = 0; i < m_vkGeneralResources->getSwapchainImages().size(); i++) {
        //
        std::array<VkImageView, 2> attachments{
            m_vkGeneralResources->getSwapchainImageViews()[i],
            m_depthImageView,
        };

        VkFramebufferCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr };
        createInfo.renderPass = m_renderPass;
        createInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        createInfo.pAttachments = attachments.data();
        createInfo.width = m_vkGeneralResources->getSwapchainExtent().width;
        createInfo.height = m_vkGeneralResources->getSwapchainExtent().height;
        createInfo.layers = 1;

        if (vkCreateFramebuffer(m_vkGeneralResources->getDevice(), &createInfo, nullptr, &m_swapchainFramebuffers[i]) != VkResult::VK_SUCCESS) {
            throw std::runtime_error("failed to create framebuffer!");
        }
    }
}

void ForwardRenderPass::destroyFrameBuffer()
{
    RenderPass::destroyFrameBuffer();
}

void ForwardRenderPass::beginPass(VkCommandBuffer commandBuffer, int imageIdx, VkClearColorValue backgroundColor)
{
    VkRenderPassBeginInfo renderPassBeginInfo{ VkStructureType::VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, nullptr };
    renderPassBeginInfo.renderPass = m_renderPass;
    renderPassBeginInfo.framebuffer = m_swapchainFramebuffers[imageIdx];
    renderPassBeginInfo.renderArea.offset = { 0, 0 };
    renderPassBeginInfo.renderArea.extent = m_vkGeneralResources->getSwapchainExtent();
    std::array<VkClearValue, 2> clearColors{};
    clearColors[0].color = backgroundColor;
    clearColors[1].depthStencil = { 1.0f, 0 };
    renderPassBeginInfo.clearValueCount = static_cast<uint32_t>(clearColors.size());
    renderPassBeginInfo.pClearValues = clearColors.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VkSubpassContents::VK_SUBPASS_CONTENTS_INLINE);
}

// === DeferredRenderPass ===

/// <summary>
/// attachment idx (in the renderpass and the framebuffer)
/// </summary>
enum class Attachment
{
    Albedo,
    Normal,
    Depth,
    Color,
};

/// <summary>
/// attachment idx (in a shader that writes into attachmetns) (the 'location' from GLSL)
/// </summary>
enum class AttachmentShaderWrite
{
    Albedo,
    Normal,
};

/// <summary>
/// attachment idx (in a shader that reads from attachmetns) (the 'input_attachment_index' from GLSL (but seems that it dones't matter wat is in the 'input_attachment_index'))
/// </summary>
enum class AttachmentShaderRead
{
    Albedo,
    Normal,
    Depth,
};

static constexpr std::array<VkFormat, 4> ALBEDO_ATTACHMENT_FORMAT_CANDIDATES = {
    VkFormat::VK_FORMAT_R8G8B8_UNORM,
    VkFormat::VK_FORMAT_B8G8R8_UNORM,
    // fb
    VkFormat::VK_FORMAT_R8G8B8A8_UNORM,
    VkFormat::VK_FORMAT_B8G8R8A8_UNORM,
};

static constexpr std::array<VkFormat, 4> NORMAL_ATTACHMENT_FORMAT_CANDIDATES = {
    VkFormat::VK_FORMAT_A2R10G10B10_SNORM_PACK32,
    VkFormat::VK_FORMAT_A2B10G10R10_SNORM_PACK32,
    // fb
    VkFormat::VK_FORMAT_R16G16B16_SNORM,
    // fb2
    VkFormat::VK_FORMAT_R16G16B16A16_SNORM,
};

static constexpr std::array<VkImageLayout, 3> ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS = {
    VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED,                   // before pass
    VkImageLayout::VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,    // subpass 1
    VkImageLayout::VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,    // subpass 2 (and after pass)
};

static constexpr std::array<VkImageLayout, 3> NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS = {
    VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED,
    VkImageLayout::VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
    VkImageLayout::VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
};

static constexpr std::array<VkImageLayout, 3> DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS = {
    VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED,
    VkImageLayout::VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
    VkImageLayout::VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
};

template<typename T>
VkFormat findSupportedFormat(const T& candidates, VkImageTiling tiling, VkFormatFeatureFlags features,
    VkPhysicalDevice physicalDevice) {
    for (VkFormat format : candidates) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(physicalDevice, format, &props);

        if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features) == features) {
            return format;
        }
        else if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features) == features) {
            return format;
        }
    }

    throw std::runtime_error("failed to find supported format!");
}

void DeferredRenderPass::createRenderPass() {

    RenderPass::createRenderPass();

    //

    std::vector<VkSubpassDescription> subpasses;
    std::vector<VkSubpassDependency> dependencies;

    // g buffer pass

    m_albedoFormat = findSupportedFormat(ALBEDO_ATTACHMENT_FORMAT_CANDIDATES,
        VkImageTiling::VK_IMAGE_TILING_OPTIMAL, VkFormatFeatureFlagBits::VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT,
        m_vkGeneralResources->getPhyscialDevice());

    m_normalFormat = findSupportedFormat(NORMAL_ATTACHMENT_FORMAT_CANDIDATES,
        VkImageTiling::VK_IMAGE_TILING_OPTIMAL, VkFormatFeatureFlagBits::VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BIT,
        m_vkGeneralResources->getPhyscialDevice());

    // attachments

    VkAttachmentDescription albedoAttachment{};
    albedoAttachment.format = m_albedoFormat;
    albedoAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    albedoAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    albedoAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    albedoAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    albedoAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    albedoAttachment.initialLayout = ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS[0];
    albedoAttachment.finalLayout = ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS[2];

    VkAttachmentDescription noramlAttachment{};
    noramlAttachment.format = m_normalFormat;
    noramlAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    noramlAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    noramlAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    noramlAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    noramlAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    noramlAttachment.initialLayout = NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS[0];
    noramlAttachment.finalLayout = NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS[2];

    VkAttachmentDescription depthAttachment{};
    depthAttachment.format = m_depthFormat;
    depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    depthAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    depthAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    depthAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    depthAttachment.initialLayout = DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS[0];
    depthAttachment.finalLayout = DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS[2];

    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = m_vkGeneralResources->getSwapchainImageFormat();
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VkAttachmentLoadOp::VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VkAttachmentStoreOp::VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VkImageLayout::VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    std::array<VkAttachmentDescription, 4> attachments;
    attachments[static_cast<int>(Attachment::Albedo)] = albedoAttachment;
    attachments[static_cast<int>(Attachment::Normal)] = noramlAttachment;
    attachments[static_cast<int>(Attachment::Depth)] = depthAttachment;
    attachments[static_cast<int>(Attachment::Color)] = colorAttachment;

    // g buffer sub pass

    std::array<VkAttachmentReference, 2> colorAttachmentsRef;
    colorAttachmentsRef[static_cast<int>(AttachmentShaderWrite::Albedo)] = VkAttachmentReference{ static_cast<int>(Attachment::Albedo), ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS[1] };
    colorAttachmentsRef[static_cast<int>(AttachmentShaderWrite::Normal)] = VkAttachmentReference{ static_cast<int>(Attachment::Normal), NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS[1] };

    VkAttachmentReference g_depthAttachmentRef{ static_cast<int>(Attachment::Depth), DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS[1] };

    VkSubpassDescription g_subpass{};
    g_subpass.pipelineBindPoint = VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS;
    g_subpass.colorAttachmentCount = static_cast<uint32_t>(colorAttachmentsRef.size());
    g_subpass.pColorAttachments = colorAttachmentsRef.data();
    g_subpass.pDepthStencilAttachment = &g_depthAttachmentRef;
    subpasses.push_back(g_subpass);

    VkSubpassDependency g_dependency{};
    g_dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    g_dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    g_dependency.srcAccessMask = 0;
    g_dependency.dstSubpass = 0;
    g_dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    g_dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependencies.push_back(g_dependency);

    // final pass

    std::array<VkAttachmentReference, 3> inputAttachmentRefs;
    inputAttachmentRefs[static_cast<int>(AttachmentShaderRead::Albedo)] = VkAttachmentReference{ static_cast<int>(Attachment::Albedo), ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS[2] };
    inputAttachmentRefs[static_cast<int>(AttachmentShaderRead::Normal)] = VkAttachmentReference{ static_cast<int>(Attachment::Normal), NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS[2] };
    inputAttachmentRefs[static_cast<int>(AttachmentShaderRead::Depth)] = VkAttachmentReference{ static_cast<int>(Attachment::Depth), DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS[2] };

    VkAttachmentReference colorAttachmentRef{ static_cast<int>(Attachment::Color), VkImageLayout::VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

    VkAttachmentReference depthAttachmentRef{ static_cast<int>(Attachment::Depth), depthAttachment.finalLayout };

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.inputAttachmentCount = static_cast<uint32_t>(inputAttachmentRefs.size());
    subpass.pInputAttachments = inputAttachmentRefs.data();
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;
    subpass.pDepthStencilAttachment = &depthAttachmentRef;
    subpasses.push_back(subpass);

    // to read outputs (as an input)
    VkSubpassDependency dependency1{};
    dependency1.srcSubpass = 0;
    dependency1.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency1.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    dependency1.dstSubpass = 1;
    dependency1.dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    dependency1.dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
    dependency1.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
    dependencies.push_back(dependency1);

    // to read depth (as an input)
    VkSubpassDependency dependency2{};
    dependency2.srcSubpass = 0;
    dependency2.srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;   // by a table
    dependency2.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependency2.dstSubpass = 1;
    dependency2.dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    dependency2.dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
    dependency2.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
    dependencies.push_back(dependency2);

    // to use depth
    VkSubpassDependency dependency3{};
    dependency3.srcSubpass = 0;
    dependency3.srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;   // by a table
    dependency3.srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    dependency3.dstSubpass = 1;
    dependency3.dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;  // by a table
    dependency3.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    dependency3.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
    dependencies.push_back(dependency3);

    // build pass

    VkRenderPassCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, nullptr };
    createInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
    createInfo.pAttachments = attachments.data();
    createInfo.subpassCount = static_cast<uint32_t>(subpasses.size());
    createInfo.pSubpasses = subpasses.data();
    createInfo.dependencyCount = static_cast<uint32_t>(dependencies.size());
    createInfo.pDependencies = dependencies.data();

    if (vkCreateRenderPass(m_vkGeneralResources->getDevice(), &createInfo, nullptr, &m_renderPass) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to create render pass!");
    }
}

void DeferredRenderPass::createFrameBuffer() {

    RenderPass::createFrameBuffer();

    // resources

    m_vkHelper->createImage(m_vkGeneralResources->getSwapchainExtent().width, m_vkGeneralResources->getSwapchainExtent().height,
        m_albedoFormat, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, m_albedoImage, m_albedoImageMemory);
    m_albedoImageView = createImageView(m_vkGeneralResources->getDevice(), m_albedoImage, m_albedoFormat,
        VK_IMAGE_ASPECT_COLOR_BIT);

    m_vkHelper->createImage(m_vkGeneralResources->getSwapchainExtent().width, m_vkGeneralResources->getSwapchainExtent().height,
        m_normalFormat, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT, m_normalImage, m_normalImageMemory);
    m_normalImageView = createImageView(m_vkGeneralResources->getDevice(), m_normalImage, m_normalFormat,
        VK_IMAGE_ASPECT_COLOR_BIT);

    // fb

    m_swapchainFramebuffers.resize(m_vkGeneralResources->getSwapchainImages().size());

    for (size_t i = 0; i < m_vkGeneralResources->getSwapchainImages().size(); i++) {

        //
        std::array<VkImageView, 4> attachments_dr;
        attachments_dr[static_cast<int>(Attachment::Albedo)] = m_albedoImageView;
        attachments_dr[static_cast<int>(Attachment::Normal)] = m_normalImageView;
        attachments_dr[static_cast<int>(Attachment::Depth)] = m_depthImageView;
        attachments_dr[static_cast<int>(Attachment::Color)] = m_vkGeneralResources->getSwapchainImageViews()[i];

        VkFramebufferCreateInfo createInfo_dr{ VkStructureType::VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, nullptr };
        createInfo_dr.renderPass = m_renderPass;
        createInfo_dr.attachmentCount = static_cast<uint32_t>(attachments_dr.size());
        createInfo_dr.pAttachments = attachments_dr.data();
        createInfo_dr.width = m_vkGeneralResources->getSwapchainExtent().width;
        createInfo_dr.height = m_vkGeneralResources->getSwapchainExtent().height;
        createInfo_dr.layers = 1;

        if (vkCreateFramebuffer(m_vkGeneralResources->getDevice(), &createInfo_dr, nullptr, &m_swapchainFramebuffers[i]) != VkResult::VK_SUCCESS) {
            throw std::runtime_error("failed to create framebuffer!");
        }
    }
}

void DeferredRenderPass::createDescriptorSetLayout() {

    // frame buffer attachments

    m_frameBufferAttachments_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_SHADER_STAGE_FRAGMENT_BIT);
    m_frameBufferAttachments_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_SHADER_STAGE_FRAGMENT_BIT);
    m_frameBufferAttachments_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_SHADER_STAGE_FRAGMENT_BIT);
    m_frameBufferAttachments_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());
}

void DeferredRenderPass::createDescriptorSets(VkDescriptorPool descriptorPool)
{
    for (int i = 0; i < m_framesResources.size(); i++)
    {
        auto& frameResources = m_framesResources[i];

        // attachments
        {
            DescriptorSetBuilder setBuilder(&m_frameBufferAttachments_descriptorSetLayout);
            setBuilder.setImage(0, VkDescriptorImageInfo{ VK_NULL_HANDLE, m_albedoImageView, ALBEDO_ATTACHMENT_LAYOUT_TRANSITIONS[2] });
            setBuilder.setImage(1, VkDescriptorImageInfo{ VK_NULL_HANDLE, m_normalImageView, NORMAL_ATTACHMENT_LAYOUT_TRANSITIONS[2] });
            setBuilder.setImage(2, VkDescriptorImageInfo{ VK_NULL_HANDLE, m_depthImageView, DEPTH_ATTACHMENT_LAYOUT_TRANSITIONS[2] });
            frameResources.attachmentsDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), descriptorPool);
        }
    }
}

void DeferredRenderPass::destroyFrameBuffer()
{
    RenderPass::destroyFrameBuffer();

    //
    vkDestroyImageView(m_vkGeneralResources->getDevice(), m_albedoImageView, nullptr);
    vkDestroyImage(m_vkGeneralResources->getDevice(), m_albedoImage, nullptr);
    vkFreeMemory(m_vkGeneralResources->getDevice(), m_albedoImageMemory, nullptr);
    //
    vkDestroyImageView(m_vkGeneralResources->getDevice(), m_normalImageView, nullptr);
    vkDestroyImage(m_vkGeneralResources->getDevice(), m_normalImage, nullptr);
    vkFreeMemory(m_vkGeneralResources->getDevice(), m_normalImageMemory, nullptr);
}

void DeferredRenderPass::destroyDescriptorSetLayout()
{
    m_frameBufferAttachments_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
}

void DeferredRenderPass::beginPass(VkCommandBuffer commandBuffer, int imageIdx, VkClearColorValue backgroundColor)
{
    VkRenderPassBeginInfo renderPassBeginInfo{ VkStructureType::VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, nullptr };
    renderPassBeginInfo.renderPass = m_renderPass;
    renderPassBeginInfo.framebuffer = m_swapchainFramebuffers[imageIdx];
    renderPassBeginInfo.renderArea.offset = { 0, 0 };
    renderPassBeginInfo.renderArea.extent = m_vkGeneralResources->getSwapchainExtent();
    std::array<VkClearValue, 4> clearColors{};
    clearColors[static_cast<int>(Attachment::Albedo)].color = VkClearColorValue{ 0.0f, 0.0f, 0.0f, 0.0f };
    clearColors[static_cast<int>(Attachment::Normal)].color = VkClearColorValue{ 0.5f, 0.5f, 0.5f, 0.0f };
    clearColors[static_cast<int>(Attachment::Depth)].depthStencil = { 1.0f, 0 };
    clearColors[static_cast<int>(Attachment::Color)].color = backgroundColor;
    renderPassBeginInfo.clearValueCount = static_cast<uint32_t>(clearColors.size());
    renderPassBeginInfo.pClearValues = clearColors.data();

    vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VkSubpassContents::VK_SUBPASS_CONTENTS_INLINE);
}

void DeferredRenderPass::nextSubPass(VkCommandBuffer commandBuffer)
{
    vkCmdNextSubpass(commandBuffer, VkSubpassContents::VK_SUBPASS_CONTENTS_INLINE);
}
