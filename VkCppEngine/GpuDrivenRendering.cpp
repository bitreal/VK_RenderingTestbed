#include "GpuDrivenRendering.h"

#include "Engine.h"
#include "VkGeneralResources.h"
#include "VkHelper.h"
#include "HelperFunctions.h"

#include <stdexcept>
#include <array>
#include <algorithm>

void GpuDrivenRendering::init() {
    createDescriptorSetLayouts();
    createComputePipelines();
    createBuffers();
    createDescriptorSets();
}

VkDescriptorBufferInfo GpuDrivenRendering::getInstanceIndexPointer(int frameIdx)
{
    VkDescriptorBufferInfo instanceIndexPointer;
    instanceIndexPointer.buffer = m_framesResources[frameIdx].instanceIndexBuffer;
    instanceIndexPointer.offset = 0;
    instanceIndexPointer.range = sizeof(uint32_t) * MAX_OBJECTS;
    return instanceIndexPointer;
}

void GpuDrivenRendering::registerMesh(Mesh mesh, int meshes) {
    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), m_meshDataBufferMemory, sizeof(MeshData) * (meshes - 1), sizeof(MeshData), 0, &data);
    MeshData meshData;
    meshData.firstIndex = mesh.firstIndex;
    meshData.indexes = mesh.indices;
    meshData.maxSizeLS = mesh.maxSizeLS;
    memcpy(data, &meshData, sizeof(MeshData));
    vkUnmapMemory(m_vkGeneralResources->getDevice(), m_meshDataBufferMemory);
}

void GpuDrivenRendering::registeDrawCall(DrawCall drawCall, int drawCalls) {
    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), m_drawCallDataBufferMemory, sizeof(DrawCallData) * (drawCalls - 1), sizeof(DrawCallData), 0, &data);
    DrawCallData drawCallData;
    drawCallData.meshIdx = drawCall.mesh->meshIdx;
    drawCallData.firstInstance = drawCall.firstInstance;
    drawCallData.maxInstances = drawCall.maxInstances;
    memcpy(data, &drawCallData, sizeof(DrawCallData));
    vkUnmapMemory(m_vkGeneralResources->getDevice(), m_drawCallDataBufferMemory);
}

void GpuDrivenRendering::updateGlobalData(int frameIdx, ConfigData configData)
{
    FrameResources& frameResources = m_framesResources[frameIdx];

    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), frameResources.configBufferMemory, 0, sizeof(ConfigData), 0, &data);
    memcpy(data, &configData, sizeof(ConfigData));
    vkUnmapMemory(m_vkGeneralResources->getDevice(), frameResources.configBufferMemory);
}

void GpuDrivenRendering::updateObjectData(int frameIdx, RenderObject* m_renderObjects, int objects)
{
    // TODO: I should send to the GPU only changes (no need to send all objects every frame)

    FrameResources& frameResources = m_framesResources[frameIdx];

    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), frameResources.objectDataBufferMemory, 0, sizeof(ObjectData) * objects, 0, &data);
    ObjectData* objectData = (ObjectData*)data;
    for (int i = 0; i < objects; i++) {
        const RenderObject& renderObject = m_renderObjects[i];
        glm::vec3 pos = renderObject.position;
        glm::vec3 scale = renderObject.scale;
        float maxScale = std::max({ scale.x, scale.y, scale.z });
        objectData[i].positionAndMaxScale = glm::vec4(pos.x, pos.y, pos.z, maxScale);
        objectData[i].drawCallIdx = renderObject.drawCall->drawCallIdx;
    }
    vkUnmapMemory(m_vkGeneralResources->getDevice(), frameResources.objectDataBufferMemory);
}

void GpuDrivenRendering::dispatch(int frameIdx, VkCommandBuffer commandBuffer, int drawCalls, int objects, bool copyDrawArgs)
{
    FrameResources& frameResources = m_framesResources[frameIdx];

    // DISPATCH clear draw args

    {
        vkCmdBindPipeline(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_clearDrawArgs_computePipeline);
        vkCmdBindDescriptorSets(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_clearDrawArgs_pipelineLayout,
            0, 1, &frameResources.clearArgsDescriptorSet, 0, nullptr);
        uint32_t groupCountX = static_cast<uint32_t>(std::ceil(drawCalls / 64.0f));
        vkCmdDispatch(commandBuffer, groupCountX, 1, 1);

        VkBufferMemoryBarrier bufferMemoryBarrier{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr };
        bufferMemoryBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        bufferMemoryBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        bufferMemoryBarrier.srcQueueFamilyIndex = bufferMemoryBarrier.dstQueueFamilyIndex = m_vkGeneralResources->getQueueFamilyIndices().graphicsFamily.value();
        bufferMemoryBarrier.buffer = frameResources.drawArgsBuffer;
        bufferMemoryBarrier.offset = 0;
        bufferMemoryBarrier.size = sizeof(VkDrawIndexedIndirectCommand) * drawCalls;

        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr,
            1, &bufferMemoryBarrier, 0, nullptr);
    }

    // DISPATCH cull shader

    {
        vkCmdBindPipeline(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_cull_computePipeline);
        vkCmdBindDescriptorSets(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_cull_pipelineLayout,
            0, 1, &frameResources.cullDescriptorSet, 0, nullptr);
        uint32_t groupCountX = static_cast<uint32_t>(std::ceil(objects / 64.0f));
        vkCmdDispatch(commandBuffer, groupCountX, 1, 1);
    }

    // copy draw args

    if (copyDrawArgs)
    {
        VkBufferMemoryBarrier bufferMemoryBarrier{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr };
        bufferMemoryBarrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        bufferMemoryBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        bufferMemoryBarrier.srcQueueFamilyIndex = bufferMemoryBarrier.dstQueueFamilyIndex = m_vkGeneralResources->getQueueFamilyIndices().graphicsFamily.value();
        bufferMemoryBarrier.buffer = frameResources.drawArgsBuffer;
        bufferMemoryBarrier.offset = 0;
        bufferMemoryBarrier.size = sizeof(VkDrawIndexedIndirectCommand) * drawCalls;

        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr,
            1, &bufferMemoryBarrier, 0, nullptr);

        vkCmdBindPipeline(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_copyDrawArgs_computePipeline);
        vkCmdBindDescriptorSets(commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_COMPUTE, m_copyDrawArgs_pipelineLayout,
            0, 1, &frameResources.copyArgsDescriptorSet, 0, nullptr);
        uint32_t groupCountX = static_cast<uint32_t>(std::ceil(drawCalls / 64.0f));
        vkCmdDispatch(commandBuffer, groupCountX, 1, 1);
    }
}

void GpuDrivenRendering::setBarriers(int frameIdx, VkCommandBuffer commandBuffer, int drawCalls, int objects, bool copyDrawArgs)
{
    FrameResources& frameResources = m_framesResources[frameIdx];

    {
        VkBufferMemoryBarrier barrier1{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr };
        barrier1.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        barrier1.dstAccessMask = VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
        barrier1.srcQueueFamilyIndex = barrier1.dstQueueFamilyIndex = m_vkGeneralResources->getQueueFamilyIndices().graphicsFamily.value();
        barrier1.buffer = frameResources.drawArgsBuffer;
        barrier1.offset = 0;
        barrier1.size = sizeof(VkDrawIndexedIndirectCommand) * drawCalls;

        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT, 0, 0, nullptr,
            1, &barrier1, 0, nullptr);
    }

    {
        VkBufferMemoryBarrier barrier2{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr };
        barrier2.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier2.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        barrier2.srcQueueFamilyIndex = barrier2.dstQueueFamilyIndex = m_vkGeneralResources->getQueueFamilyIndices().graphicsFamily.value();
        barrier2.buffer = frameResources.instanceIndexBuffer;
        barrier2.offset = 0;
        barrier2.size = sizeof(uint32_t) * objects;

        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT, 0, 0, nullptr,
            1, &barrier2, 0, nullptr);
    }

    if (copyDrawArgs) 
    {
        VkBufferMemoryBarrier barrier3{ VkStructureType::VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER, nullptr };
        barrier3.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier3.dstAccessMask = VK_ACCESS_INDIRECT_COMMAND_READ_BIT;
        barrier3.srcQueueFamilyIndex = barrier3.dstQueueFamilyIndex = m_vkGeneralResources->getQueueFamilyIndices().graphicsFamily.value();
        barrier3.buffer = frameResources.drawArgsBuffer2;
        barrier3.offset = 0;
        barrier3.size = sizeof(VkDrawIndexedIndirectCommand) * drawCalls;

        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_DRAW_INDIRECT_BIT, 0, 0, nullptr,
            1, &barrier3, 0, nullptr);
    }
}

void GpuDrivenRendering::release() {

    m_clearDrawArgs_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
    vkDestroyPipeline(m_vkGeneralResources->getDevice(), m_clearDrawArgs_computePipeline, nullptr);
    vkDestroyPipelineLayout(m_vkGeneralResources->getDevice(), m_clearDrawArgs_pipelineLayout, nullptr);

    m_cull_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
    vkDestroyPipeline(m_vkGeneralResources->getDevice(), m_cull_computePipeline, nullptr);
    vkDestroyPipelineLayout(m_vkGeneralResources->getDevice(), m_cull_pipelineLayout, nullptr);

    m_copyDrawArgs_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
    vkDestroyPipeline(m_vkGeneralResources->getDevice(), m_copyDrawArgs_computePipeline, nullptr);
    vkDestroyPipelineLayout(m_vkGeneralResources->getDevice(), m_copyDrawArgs_pipelineLayout, nullptr);

    vkFreeMemory(m_vkGeneralResources->getDevice(), m_meshDataBufferMemory, nullptr);
    vkDestroyBuffer(m_vkGeneralResources->getDevice(), m_meshDataBuffer, nullptr);

    vkFreeMemory(m_vkGeneralResources->getDevice(), m_drawCallDataBufferMemory, nullptr);
    vkDestroyBuffer(m_vkGeneralResources->getDevice(), m_drawCallDataBuffer, nullptr);

    for (const auto& frameResources : m_framesResources) {

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.drawArgsBuffer, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.drawArgsBufferMemory, nullptr);

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.drawArgsBuffer2, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.drawArgsBufferMemory2, nullptr);

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.instanceIndexBuffer, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.instanceIndexBufferMemory, nullptr);

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.configBuffer, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.configBufferMemory, nullptr);

        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.objectDataBufferMemory, nullptr);
        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.objectDataBuffer, nullptr);
    }
}

void GpuDrivenRendering::createDescriptorSetLayouts() {

    // clear args

    m_clearDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_clearDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_clearDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_clearDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_clearDrawArgs_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());

    // cull

    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_cull_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());

    // copy args

    m_copyDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_copyDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_copyDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_copyDrawArgs_descriptorSetLayout.addBiding(VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_COMPUTE_BIT);
    m_copyDrawArgs_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());
}

void GpuDrivenRendering::createComputePipelines() {
    createComputePipeline("Data/Shaders/clear_draw_args_comp.spv", m_clearDrawArgs_descriptorSetLayout.getLayoutPtr(), 1,
        &m_clearDrawArgs_pipelineLayout, &m_clearDrawArgs_computePipeline);

    createComputePipeline("Data/Shaders/cull_comp.spv", m_cull_descriptorSetLayout.getLayoutPtr(), 1,
        &m_cull_pipelineLayout, &m_cull_computePipeline);

    createComputePipeline("Data/Shaders/copy_draw_args_comp.spv", m_copyDrawArgs_descriptorSetLayout.getLayoutPtr(), 1,
        &m_copyDrawArgs_pipelineLayout, &m_copyDrawArgs_computePipeline);
}

void GpuDrivenRendering::createComputePipeline(std::string shaderFilePath, const VkDescriptorSetLayout* pSetLayouts, uint32_t setLayoutCount,
    VkPipelineLayout* pPipelineLayout, VkPipeline* pPipeline) {
    auto shaderCode = readFile(shaderFilePath);

    VkShaderModule shaderModule = m_vkHelper->createShaderModule(shaderCode);

    VkPipelineShaderStageCreateInfo shaderStage{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr };
    shaderStage.stage = VkShaderStageFlagBits::VK_SHADER_STAGE_COMPUTE_BIT;
    shaderStage.pName = "main";
    shaderStage.module = shaderModule;

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr };
    pipelineLayoutCreateInfo.setLayoutCount = setLayoutCount;
    pipelineLayoutCreateInfo.pSetLayouts = pSetLayouts;
    pipelineLayoutCreateInfo.pushConstantRangeCount = 0;

    if (vkCreatePipelineLayout(m_vkGeneralResources->getDevice(), &pipelineLayoutCreateInfo, nullptr, pPipelineLayout) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to create pipeline layout!");
    }

    VkComputePipelineCreateInfo createInfo{ VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, nullptr };
    createInfo.layout = *pPipelineLayout;
    createInfo.stage = shaderStage;

    if (vkCreateComputePipelines(m_vkGeneralResources->getDevice(), nullptr, 1, &createInfo, nullptr, pPipeline) != VkResult::VK_SUCCESS) {
        throw std::runtime_error("failed to create compute pipeline!");
    }

    vkDestroyShaderModule(m_vkGeneralResources->getDevice(), shaderModule, nullptr);
}

void GpuDrivenRendering::createBuffers()
{
    // mesh data
    // TODO: use device local mem
    m_vkHelper->createBuffer(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(MeshData) * MAX_MESHES, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
        m_meshDataBuffer, m_meshDataBufferMemory);

    // drawcall data
    // TODO: use device local mem
    m_vkHelper->createBuffer(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(DrawCallData) * MAX_DRAWCALLS, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
        m_drawCallDataBuffer, m_drawCallDataBufferMemory);

    for (auto& frameResources : m_framesResources)
    {
        // instance indices
        m_vkHelper->createBuffer(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(uint32_t) * MAX_OBJECTS, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            frameResources.instanceIndexBuffer, frameResources.instanceIndexBufferMemory);

        // config (globals)
        m_vkHelper->createBuffer(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, sizeof(ConfigData), VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            frameResources.configBuffer, frameResources.configBufferMemory);

        // draw args
        m_vkHelper->createBuffer(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            frameResources.drawArgsBuffer, frameResources.drawArgsBufferMemory);

        // draw args
        m_vkHelper->createBuffer(VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            frameResources.drawArgsBuffer2, frameResources.drawArgsBufferMemory2);

        // object data
        // TODO: use device local mem
        m_vkHelper->createBuffer(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(ObjectData) * MAX_OBJECTS, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            frameResources.objectDataBuffer, frameResources.objectDataBufferMemory);
    }
}

void GpuDrivenRendering::createDescriptorSets()
{
    for (auto & frameResources : m_framesResources)
    {
        // clear
        {
            DescriptorSetBuilder setBuilder(&m_clearDrawArgs_descriptorSetLayout);
            setBuilder.setBuffer(0, VkDescriptorBufferInfo{ frameResources.configBuffer, 0, sizeof(ConfigData) });
            setBuilder.setBuffer(1, VkDescriptorBufferInfo{ m_meshDataBuffer, 0, sizeof(MeshData) * MAX_MESHES });
            setBuilder.setBuffer(2, VkDescriptorBufferInfo{ m_drawCallDataBuffer, 0, sizeof(DrawCallData) * MAX_DRAWCALLS });
            setBuilder.setBuffer(3, VkDescriptorBufferInfo{ frameResources.drawArgsBuffer, 0, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS });
            frameResources.clearArgsDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), m_descriptorPool);
        }

        // cull
        {
            DescriptorSetBuilder setBuilder(&m_cull_descriptorSetLayout);
            setBuilder.setBuffer(0, VkDescriptorBufferInfo{ frameResources.configBuffer, 0, sizeof(ConfigData) });
            setBuilder.setBuffer(1, VkDescriptorBufferInfo{ m_meshDataBuffer, 0, sizeof(MeshData) * MAX_MESHES });
            setBuilder.setBuffer(2, VkDescriptorBufferInfo{ m_drawCallDataBuffer, 0, sizeof(DrawCallData) * MAX_DRAWCALLS });
            setBuilder.setBuffer(3, VkDescriptorBufferInfo{ frameResources.objectDataBuffer, 0, sizeof(ObjectData) * MAX_OBJECTS });
            setBuilder.setBuffer(4, VkDescriptorBufferInfo{ frameResources.drawArgsBuffer, 0, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS });
            setBuilder.setBuffer(5, VkDescriptorBufferInfo{ frameResources.instanceIndexBuffer, 0, sizeof(uint32_t) * MAX_OBJECTS });
            frameResources.cullDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), m_descriptorPool);
        }

        // copy
        {
            DescriptorSetBuilder setBuilder(&m_copyDrawArgs_descriptorSetLayout);
            setBuilder.setBuffer(0, VkDescriptorBufferInfo{ frameResources.configBuffer, 0, sizeof(ConfigData) });
            setBuilder.setBuffer(1, VkDescriptorBufferInfo{ m_meshDataBuffer, 0, sizeof(MeshData) * MAX_MESHES });
            setBuilder.setBuffer(2, VkDescriptorBufferInfo{ frameResources.drawArgsBuffer, 0, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS });
            setBuilder.setBuffer(3, VkDescriptorBufferInfo{ frameResources.drawArgsBuffer2, 0, sizeof(VkDrawIndexedIndirectCommand) * MAX_DRAWCALLS });
            frameResources.copyArgsDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), m_descriptorPool);
        }
    }
}