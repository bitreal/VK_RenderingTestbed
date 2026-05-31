#pragma once

#include "DescriptorSetLayoutBuilder.h"

#include <vulkan/vulkan.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <vector>
#include <string>


struct Mesh;
struct DrawCall;
struct RenderObject;
class VkGeneralResources;
class VkHelper;


class GpuDrivenRendering
{
public:

    struct ConfigData 
    {

        // gpu shared

        glm::vec4 cameraPlanes[6];
        uint32_t drawCalls;
        uint32_t objects;
        uint32_t replaceWithMeshIdx;
        uint32_t a;
    };

    GpuDrivenRendering(VkGeneralResources* vkGeneralResources, VkDescriptorPool descriptorPool, int maxObjects, 
        int maxMeshes, int maxDrawCalls, int maxFramesInFlight, VkHelper* vkHelper)
        : MAX_OBJECTS{ maxObjects }, 
        MAX_MESHES{ maxMeshes }, 
        MAX_DRAWCALLS{ maxDrawCalls },
        MAX_FRAMES_IN_FLIGHT{ maxFramesInFlight },
        m_framesResources{ maxFramesInFlight },
        m_vkGeneralResources{ vkGeneralResources },
        m_descriptorPool{ descriptorPool },
        m_vkHelper{ vkHelper }
    {
    }

    void init();

    VkDescriptorBufferInfo getInstanceIndexPointer(int frameIdx);

    void registerMesh(Mesh mesh, int meshes);
    void registeDrawCall(DrawCall drawCall, int drawCalls);

    void updateGlobalData(int frameIdx, ConfigData configData);
    void updateObjectData(int frameIdx, RenderObject* m_renderObjects, int objects);
    void dispatch(int frameIdx, VkCommandBuffer commandBuffer, int drawCalls, int objects, bool copyDrawArgs);
    void setBarriers(int frameIdx, VkCommandBuffer commandBuffer, int drawCalls, int objects, bool copyDrawArgs);

    VkBuffer getDrawArgsBuffer(int frameIdx) { return m_framesResources[frameIdx].drawArgsBuffer; };
    VkBuffer getDrawArgsBufferCopy(int frameIdx) { return m_framesResources[frameIdx].drawArgsBuffer2; }

    void release();

private:

    struct MeshData
    {

        // gpu shared

        uint32_t firstIndex;
        uint32_t indexes;
        float maxSizeLS;
        uint32_t a;
    };

    struct DrawCallData
    {

        // gpu shared

        uint32_t meshIdx;
        uint32_t firstInstance;
        uint32_t maxInstances;
        uint32_t a;
    };

    struct ObjectData
    {

        // gpu shared

        glm::vec4 positionAndMaxScale;
        uint32_t drawCallIdx;
        uint32_t a, b, c;
    };

    struct FrameResources
    {
        VkBuffer drawArgsBuffer;
        VkDeviceMemory drawArgsBufferMemory;

        VkBuffer drawArgsBuffer2;
        VkDeviceMemory drawArgsBufferMemory2;

        VkBuffer instanceIndexBuffer;
        VkDeviceMemory instanceIndexBufferMemory;

        VkBuffer configBuffer;
        VkDeviceMemory configBufferMemory;

        VkBuffer objectDataBuffer;
        VkDeviceMemory objectDataBufferMemory;

        VkDescriptorSet clearArgsDescriptorSet;
        VkDescriptorSet cullDescriptorSet;
        VkDescriptorSet copyArgsDescriptorSet;
    };

    const int MAX_OBJECTS;
    const int MAX_MESHES;
    const int MAX_DRAWCALLS;
    const int MAX_FRAMES_IN_FLIGHT;

    VkPipeline m_clearDrawArgs_computePipeline;
    VkPipelineLayout m_clearDrawArgs_pipelineLayout;
    DescriptorSetLayoutBuilder m_clearDrawArgs_descriptorSetLayout;

    VkPipeline m_cull_computePipeline;
    VkPipelineLayout m_cull_pipelineLayout;
    DescriptorSetLayoutBuilder m_cull_descriptorSetLayout;

    VkPipeline m_copyDrawArgs_computePipeline;
    VkPipelineLayout m_copyDrawArgs_pipelineLayout;
    DescriptorSetLayoutBuilder m_copyDrawArgs_descriptorSetLayout;

    VkBuffer m_meshDataBuffer;
    VkDeviceMemory m_meshDataBufferMemory;

    VkBuffer m_drawCallDataBuffer;
    VkDeviceMemory m_drawCallDataBufferMemory;

    std::vector<FrameResources> m_framesResources;

    VkGeneralResources* m_vkGeneralResources;
    VkHelper* m_vkHelper;
    VkDescriptorPool m_descriptorPool;

    void createDescriptorSetLayouts();
    void createComputePipelines();
    void createComputePipeline(std::string shaderFilePath, const VkDescriptorSetLayout* pSetLayouts, uint32_t setLayoutCount,
        VkPipelineLayout* pPipelineLayout, VkPipeline* pPipeline);
    void createBuffers();
    void createDescriptorSets();
};

