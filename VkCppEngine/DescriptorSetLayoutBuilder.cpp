#include "DescriptorSetLayoutBuilder.h"

#include <stdexcept>

// === DescriptorSetLayoutBuilder ===

void DescriptorSetLayoutBuilder::addBiding(VkDescriptorType descriptorType, VkShaderStageFlags stageFlags)
{
    VkDescriptorSetLayoutBinding binding;
    binding.binding = static_cast<uint32_t>(m_bindings.size());
    binding.descriptorCount = 1;
    binding.descriptorType = descriptorType;
    binding.stageFlags = stageFlags;
    m_bindings.push_back(binding);
}

void DescriptorSetLayoutBuilder::createLayout(VkDevice device)
{
    VkDescriptorSetLayoutCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, nullptr };
    createInfo.flags = 0;
    createInfo.bindingCount = static_cast<uint32_t>(m_bindings.size());
    createInfo.pBindings = m_bindings.data();
    if (vkCreateDescriptorSetLayout(device, &createInfo, nullptr, &m_layout) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to create DescriptorSetLayout");
    }
}

// === DescriptorSetBuilder ===

DescriptorSetBuilder::DescriptorSetBuilder(const DescriptorSetLayoutBuilder* m_layoutBuilder)
{
    this->m_layoutBuilder = m_layoutBuilder;
    auto descriptors = m_layoutBuilder->m_bindings.size();
    m_bufferInfos.resize(descriptors);
    m_imageInfos.resize(descriptors);
    m_writers.resize(descriptors);
}

void DescriptorSetBuilder::setBuffer(int bindingIdx, VkDescriptorBufferInfo bufferInfo)
{
    m_bufferInfos[bindingIdx] = bufferInfo;
    m_writers[bindingIdx].pBufferInfo = &m_bufferInfos[bindingIdx];
}

void DescriptorSetBuilder::setImage(int bindingIdx, VkDescriptorImageInfo imageInfo)
{
    m_imageInfos[bindingIdx] = imageInfo;
    m_writers[bindingIdx].pImageInfo = &m_imageInfos[bindingIdx];
}

VkDescriptorSet DescriptorSetBuilder::createSet(VkDevice device, VkDescriptorPool descriptorPool)
{
    VkDescriptorSetAllocateInfo allocateInfo{ VkStructureType::VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, nullptr };
    allocateInfo.descriptorPool = descriptorPool;
    allocateInfo.descriptorSetCount = 1;
    allocateInfo.pSetLayouts = &m_layoutBuilder->m_layout;

    if (vkAllocateDescriptorSets(device, &allocateInfo, &m_set) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to allocate DescriptorSet");
    }

    for (int i = 0; i < m_writers.size(); i++)
    {
        auto& writer = m_writers[i];
        writer.sType = VkStructureType::VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writer.pNext = nullptr;
        writer.dstSet = m_set;
        writer.dstBinding = i;
        const auto& binding = m_layoutBuilder->m_bindings[i];
        writer.descriptorType = binding.descriptorType;
        writer.descriptorCount = binding.descriptorCount;
    }

    vkUpdateDescriptorSets(device, static_cast<uint32_t>(m_writers.size()), m_writers.data(), 0, nullptr);

    return m_set;
}