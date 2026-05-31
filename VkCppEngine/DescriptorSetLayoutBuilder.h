#pragma once

#include <vulkan/vulkan.h>

#include <vector>

class DescriptorSetLayoutBuilder
{
public:
    void addBiding(VkDescriptorType descriptorType, VkShaderStageFlags stageFlags);

    void createLayout(VkDevice device);

    void destroyLayout(VkDevice device)
    {
        vkDestroyDescriptorSetLayout(device, m_layout, nullptr);
    }

    VkDescriptorSetLayout getLayout() const { return m_layout; }
    const VkDescriptorSetLayout* getLayoutPtr() const { return &m_layout; }

private:
    std::vector<VkDescriptorSetLayoutBinding> m_bindings;
    VkDescriptorSetLayout m_layout;

    friend class DescriptorSetBuilder;
};

class DescriptorSetBuilder 
{
public:

    DescriptorSetBuilder(const DescriptorSetLayoutBuilder* m_layoutBuilder);

    void setBuffer(int bindingIdx, VkDescriptorBufferInfo bufferInfo);

    void setImage(int bindingIdx, VkDescriptorImageInfo imageInfo);

    VkDescriptorSet createSet(VkDevice device, VkDescriptorPool descriptorPool);

private:
    const DescriptorSetLayoutBuilder* m_layoutBuilder;
    std::vector<VkDescriptorBufferInfo> m_bufferInfos;
    std::vector<VkDescriptorImageInfo> m_imageInfos;
    std::vector<VkWriteDescriptorSet> m_writers;
    VkDescriptorSet m_set;
};

