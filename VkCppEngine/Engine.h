#pragma once

#include "GpuSharedStructures.h"
#include "DescriptorSetLayoutBuilder.h"

#include <imgui.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <vector>
#include <chrono>

//

struct Environment 
{
    glm::vec3 cameraPosition;
    glm::vec3 cameraRotation;

    VkClearColorValue backgroundColor;

    glm::vec4 ambientLight;
    glm::vec4 lightDir;
    glm::vec4 lightColor;
};

struct Mesh 
{
    uint32_t meshIdx;
    uint32_t indices;
    uint32_t firstIndex;
    float maxSizeLS;
};

enum class MaterialType 
{
    Forward,
    DeferredWrite,
    DeferredRead,
    DeferredLight,
    DbgLocalAxis,
};

struct Material 
{
    VkPipelineLayout pipelineLayout;
    VkPipeline graphicsPipeline;
};

struct DrawCall 
{
    Mesh* mesh;
    Material* material;
    uint32_t drawCallIdx;
    uint32_t firstInstance;
    uint32_t maxInstances;
};

struct RenderObject 
{
    DrawCall* drawCall;
    glm::vec3 position;
    glm::vec3 rotation;
    glm::vec3 scale;
};


class Window;
class VkGeneralResources;
class VkHelper;
class GpuDrivenRendering;
class RenderPass;
class ForwardRenderPass;
class DeferredRenderPass;
struct MaterialCreateInfo;


class Engine 
{

public:

    Environment environment;

    void init();
    void beginFrame();
    bool renderAndEndFrame();
    void release();

    //

    Mesh* createMesh(const char* meshFilePath);
    Mesh* createMesh(const std::vector<Vertex>& verteces, const std::vector<uint32_t>& indices);
    Material* createMaterial(const char* vertShaderFilePath, const char* fragShaderPath, MaterialType matType);
    DrawCall* createDrawCall(Mesh* mesh, Material* material, uint32_t maxInstances);
    RenderObject* createRenderObject(DrawCall* drawCall);
    RenderObject* createPointLight();

    //

    float getSecondsFromStart() const { return m_secondsFromStart; }
    float getSecondsFromPrevFrame() const { return m_secondsFromPrevFrame; }

private:

    struct FrameResources
    {
        VkCommandBuffer commandBuffer;

        VkSemaphore imageAvailableSemaphore;
        VkSemaphore renderFinishedSemaphore;
        VkFence inFlightFence;

        VkBuffer globalDataBuffer;
        VkDeviceMemory globalDataBufferMemory;
        VkDescriptorSet globalDataDescriptorSet;

        VkBuffer perObjectDataBuffer;
        VkDeviceMemory perObjectDataBufferMemory;
        VkDescriptorSet perObjectDataDescriptorSet;
    };

    Window* m_window;

    VkGeneralResources* m_vkGeneralResources;
    VkHelper* m_vkHelper;
    ForwardRenderPass* m_forwardPass;
    DeferredRenderPass* m_deferredPass;
    RenderPass* m_imGuiPassPtr;
    RenderPass* m_activePassPtr;

    //

    VkDescriptorPool m_descriptorPool;

    DescriptorSetLayoutBuilder m_globalData_descriptorSetLayout;
    DescriptorSetLayoutBuilder m_perObjectData_descriptorSetLayout;

    GpuDrivenRendering* m_gpuDrivenRendering;

    //

    std::vector<FrameResources> m_framesResources;

    //

    VkBuffer m_verticesBuffer;
    VkDeviceMemory m_verticesBufferMemory;

    VkBuffer m_vertexIndicesBuffer;
    VkDeviceMemory m_vertexIndicesBufferMemory;

    uint32_t m_vertexCount = 0;
    uint32_t m_vertexIndexCount = 0;

    // 

    std::vector<Mesh> m_meshes;
    std::vector<Material> m_materials;
    std::vector<DrawCall> m_drawCalls;
    std::vector<RenderObject> m_objects;

    DrawCall* m_deferredLightDrawCall;
    Material* m_deferredFinalMat;

    Mesh* m_axisMesh;
    Material* m_axisMat;

    //

    uint32_t m_frames = 0;

    std::chrono::steady_clock::time_point m_startTime;
    std::chrono::steady_clock::time_point m_prevFrameTime;
    std::chrono::steady_clock::time_point m_frameTime;
    float m_secondsFromStart;
    float m_secondsFromPrevFrame;

    double m_prevCursorPosX, m_prevCursorPosY;
    double m_cursorPosX, m_cursorPosY;
    double m_cursorPosDx, m_cursorPosDy;

    void createDescriptorLayouts();
    void createDescriptorPool();
    void createCommandBuffer();
    void createSyncObjects();
    void createBuffers();
    void createDescriptorSets();

    //

    void updateImGUI();
    void moveCamera();
    void drawFrame();
    void recordCommandBuffer(FrameResources& frameResources, uint32_t imageIndex, int frameIdx);

    //

    void createVerticesBuffer(const std::vector<Vertex>& verteces, Mesh& mesh);
    void createVertexIndicesBuffer(const std::vector<uint32_t>& indices, Mesh& mesh);
    void destroyMesh(Mesh& mesh);

    //

    void createGraphicsPipeline(MaterialCreateInfo materialCreateInfo, Material& material);
    void destroyGraphicsPipeline(Material& material);
};
