#include "VkHelper.h"

#include "VkGeneralResources.h"

#include <iostream>
#include <string>

VkImageView createImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspectMask)
{
    VkImageViewCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, nullptr };
    createInfo.image = image;
    createInfo.viewType = VkImageViewType::VK_IMAGE_VIEW_TYPE_2D;
    createInfo.format = format;
    createInfo.components.r = VkComponentSwizzle::VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.g = VkComponentSwizzle::VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.b = VkComponentSwizzle::VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.components.a = VkComponentSwizzle::VK_COMPONENT_SWIZZLE_IDENTITY;
    createInfo.subresourceRange.aspectMask = aspectMask;
    createInfo.subresourceRange.baseMipLevel = 0;
    createInfo.subresourceRange.levelCount = 1;
    createInfo.subresourceRange.baseArrayLayer = 0;
    createInfo.subresourceRange.layerCount = 1;

    VkImageView imageView; 
    if (vkCreateImageView(device, &createInfo, nullptr, &imageView) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create image view!");
    }

    return imageView;
}

VkCommandBuffer beginSingleTimeCommandsFunc(VkDevice device, VkCommandPool commandPool)
{
    VkCommandBufferAllocateInfo allocateInfo{ VkStructureType::VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr };
    allocateInfo.commandPool = commandPool;
    allocateInfo.level = VkCommandBufferLevel::VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocateInfo.commandBufferCount = 1;

    VkCommandBuffer singleTimeCommandBuffer;
    if (vkAllocateCommandBuffers(device, &allocateInfo, &singleTimeCommandBuffer) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate command buffer!");
    }

    VkCommandBufferBeginInfo beginInfo{ VkStructureType::VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr };
    beginInfo.flags = 0;
    beginInfo.pInheritanceInfo = nullptr;

    if (vkBeginCommandBuffer(singleTimeCommandBuffer, &beginInfo) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to begin recording command buffer!");
    }

    return singleTimeCommandBuffer;
}

void endSingleCommandBufferFunc(VkDevice device, VkQueue queue, VkCommandPool commandPool, VkCommandBuffer singleTimeCommandBuffer)
{
    if (vkEndCommandBuffer(singleTimeCommandBuffer) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer!");
    }

    VkSubmitInfo submitInfo{ VkStructureType::VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr };
    submitInfo.waitSemaphoreCount = 0;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &singleTimeCommandBuffer;
    submitInfo.signalSemaphoreCount = 0;

    if (vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to submit copy command buffer!");
    }

    vkQueueWaitIdle(queue);

    vkFreeCommandBuffers(device, commandPool, 1, &singleTimeCommandBuffer);
}

// ===

void VkHelper::createBuffer(VkBufferUsageFlags usage, VkDeviceSize size, VkMemoryPropertyFlags memoryProperties,
    VkBuffer& buffer, VkDeviceMemory& bufferMemory) 
{

    VkBufferCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, nullptr };
    createInfo.size = size;
    createInfo.usage = usage;
    createInfo.sharingMode = VkSharingMode::VK_SHARING_MODE_EXCLUSIVE;

    if (vkCreateBuffer(m_vkGeneralResources->getDevice(), &createInfo, nullptr, &buffer) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create buffer!");
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(m_vkGeneralResources->getDevice(), buffer, &memRequirements);

    VkMemoryAllocateInfo allocateInfo{ VkStructureType::VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr };
    allocateInfo.allocationSize = memRequirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, memoryProperties);

    if (vkAllocateMemory(m_vkGeneralResources->getDevice(), &allocateInfo, nullptr, &bufferMemory) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to allocate buffer memory!");
    }

    vkBindBufferMemory(m_vkGeneralResources->getDevice(), buffer, bufferMemory, 0);
}

void VkHelper::copyBuffer(VkBuffer srcBuffer, VkDeviceSize dstOffset, VkBuffer dstBuffer, VkDeviceSize size) 
{
    VkCommandBuffer copyCommandBuffer = beginSingleTimeCommands();

    VkBufferCopy copyRegion{};
    copyRegion.srcOffset = 0;
    copyRegion.dstOffset = dstOffset;
    copyRegion.size = size;
    vkCmdCopyBuffer(copyCommandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

    endSingleCommandBuffer(copyCommandBuffer);
}

void VkHelper::createImage(uint32_t imageWidth, uint32_t imageHeight, VkFormat imageFormat, VkImageUsageFlags usage, VkImage& image, VkDeviceMemory& imageMemory) 
{
    VkImageCreateInfo imageCreateInfo{ VkStructureType::VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, nullptr };
    imageCreateInfo.imageType = VkImageType::VK_IMAGE_TYPE_2D;
    imageCreateInfo.format = imageFormat;
    imageCreateInfo.extent.width = imageWidth;
    imageCreateInfo.extent.height = imageHeight;
    imageCreateInfo.extent.depth = 1;
    imageCreateInfo.mipLevels = 1;
    imageCreateInfo.arrayLayers = 1;
    imageCreateInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageCreateInfo.tiling = VkImageTiling::VK_IMAGE_TILING_OPTIMAL;
    imageCreateInfo.usage = usage;
    imageCreateInfo.sharingMode = VkSharingMode::VK_SHARING_MODE_EXCLUSIVE;
    imageCreateInfo.initialLayout = VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED;

    if (vkCreateImage(m_vkGeneralResources->getDevice(), &imageCreateInfo, nullptr, &image) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create image!");
    }

    VkMemoryRequirements memRequirements;
    vkGetImageMemoryRequirements(m_vkGeneralResources->getDevice(), image, &memRequirements);

    VkMemoryAllocateInfo allocateInfo{ VkStructureType::VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, nullptr };
    allocateInfo.allocationSize = memRequirements.size;
    allocateInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

    if (vkAllocateMemory(m_vkGeneralResources->getDevice(), &allocateInfo, nullptr, &imageMemory) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to allocate texture memory!");
    }

    vkBindImageMemory(m_vkGeneralResources->getDevice(), image, imageMemory, 0);
}

void VkHelper::transitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout) 
{
    VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkImageMemoryBarrier imageMemoryBarier{ VkStructureType::VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, nullptr };
    imageMemoryBarier.oldLayout = oldLayout;
    imageMemoryBarier.newLayout = newLayout;
    imageMemoryBarier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarier.image = image;
    imageMemoryBarier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    imageMemoryBarier.subresourceRange.baseMipLevel = 0;
    imageMemoryBarier.subresourceRange.levelCount = 1;
    imageMemoryBarier.subresourceRange.baseArrayLayer = 0;
    imageMemoryBarier.subresourceRange.layerCount = 1;

    VkPipelineStageFlags srcStage;
    VkPipelineStageFlags dstStage;
    if (oldLayout == VkImageLayout::VK_IMAGE_LAYOUT_UNDEFINED && newLayout == VkImageLayout::VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) 
    {
        imageMemoryBarier.srcAccessMask = 0;
        imageMemoryBarier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
        dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    }
    else if (oldLayout == VkImageLayout::VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL && newLayout == VkImageLayout::VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) 
    {
        imageMemoryBarier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        imageMemoryBarier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    }
    else 
    {
        throw std::invalid_argument("unsupported layout transition!");
    }

    vkCmdPipelineBarrier(commandBuffer,
        srcStage, dstStage,
        0,
        0, nullptr,
        0, nullptr,
        1, &imageMemoryBarier);

    endSingleCommandBuffer(commandBuffer);
}

void VkHelper::copyBufferToImage(VkBuffer srcBuffer, VkImage dstImage, uint32_t imageWidth, uint32_t imageHeight) 
{
    VkCommandBuffer commandBuffer = beginSingleTimeCommands();

    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = { 0, 0, 0 };
    region.imageExtent = { imageWidth , imageHeight, 1 };

    vkCmdCopyBufferToImage(commandBuffer, srcBuffer, dstImage, VkImageLayout::VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

    endSingleCommandBuffer(commandBuffer);
}

uint32_t VkHelper::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties) 
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(m_vkGeneralResources->getPhyscialDevice(), &memProperties);
    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) 
    {
        if ((typeFilter & (1 << i)) && ((memProperties.memoryTypes[i].propertyFlags & properties) == properties)) 
        {
            return i;
        }
    }

    throw std::runtime_error("failed to find suitable memory type!");
}

VkCommandBuffer VkHelper::beginSingleTimeCommands() 
{
    return beginSingleTimeCommandsFunc(m_vkGeneralResources->getDevice(), m_vkGeneralResources->getCommandPool());
}

void VkHelper::endSingleCommandBuffer(VkCommandBuffer singleTimeCommandBuffer) 
{
    endSingleCommandBufferFunc(m_vkGeneralResources->getDevice(), m_vkGeneralResources->getGraphicsQueue(), m_vkGeneralResources->getCommandPool(), singleTimeCommandBuffer);
}

VkShaderModule VkHelper::createShaderModule(const std::vector<char>& code) 
{
    VkShaderModuleCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, nullptr };
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule shaderModule;
    if (vkCreateShaderModule(m_vkGeneralResources->getDevice(), &createInfo, nullptr, &shaderModule) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create shader module!");
    }
    return shaderModule;
}