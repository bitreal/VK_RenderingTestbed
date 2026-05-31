#pragma once

#include <vulkan/vulkan.h>

#include <vector>


VkImageView createImageView(VkDevice device, VkImage image, VkFormat format, VkImageAspectFlags aspectMask);

VkCommandBuffer beginSingleTimeCommandsFunc(VkDevice device, VkCommandPool commandPool);

void endSingleCommandBufferFunc(VkDevice device, VkQueue queue, VkCommandPool commandPool, VkCommandBuffer singleTimeCommandBuffer);


class VkGeneralResources;


class VkHelper
{

public:

    VkHelper(VkGeneralResources* vkGeneralResources) :
        m_vkGeneralResources{ vkGeneralResources }
    {
    }

    uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties);

    void createBuffer(VkBufferUsageFlags usage, VkDeviceSize size, VkMemoryPropertyFlags memoryProperties, VkBuffer& buffer, VkDeviceMemory& bufferMemory);
    void copyBuffer(VkBuffer srcBuffer, VkDeviceSize srcOffset, VkBuffer dstBuffer, VkDeviceSize size);
    void createImage(uint32_t imageWidth, uint32_t imageHeight, VkFormat imageFormat, VkImageUsageFlags usage, VkImage& image, VkDeviceMemory& imageMemory);
    void transitionImageLayout(VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout);
    void copyBufferToImage(VkBuffer srcBuffer, VkImage dstImage, uint32_t imageWidth, uint32_t imageHeight);

    VkShaderModule createShaderModule(const std::vector<char>& code);

private:

    VkGeneralResources* m_vkGeneralResources;

    void endSingleCommandBuffer(VkCommandBuffer singleTimeCommandBuffer);
    VkCommandBuffer beginSingleTimeCommands();
};