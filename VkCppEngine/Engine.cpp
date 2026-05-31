#include "Engine.h"

#include "Window.h"
#include "VkGeneralResources.h"
#include "VkHelper.h"
#include "GpuDrivenRendering.h"
#include "RenderPass.h"
#include "DescriptorSetLayoutBuilder.h"

#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <stdexcept>
#include <cstdlib>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <numeric>


static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

static constexpr uint32_t MAX_VERTEXES = 100000;
static constexpr uint32_t MAX_INDEXES = MAX_VERTEXES * 3;

static constexpr uint32_t MAX_MESHES = 10;
static constexpr uint32_t MAX_MATERIALS = 1000;
static constexpr uint32_t MAX_DRAWCALLS = 1000;
static constexpr uint32_t MAX_OBJECTS = 5000;
static constexpr uint32_t MAX_POIT_LIGHTS = 1000;


static glm::vec4 getPlane(glm::vec3 a, glm::vec3 b, glm::vec3 c) 
{
    glm::vec3 norm = glm::normalize(glm::cross((b - a), (c - a)));
    float distance = -glm::dot(norm, a);
    return glm::vec4(norm.x, norm.y, norm.z, distance);
}

static void getCameraPlanes(glm::vec4* planes, glm::mat4x4 pvMatInv) 
{
    glm::vec4 n00_v4 = pvMatInv * glm::vec4(-1.0f, 1.0f,  0.0f, 1.0f);
    glm::vec4 n01_v4 = pvMatInv * glm::vec4(-1.0f, -1.0f,   0.0f, 1.0f);
    glm::vec4 n11_v4 = pvMatInv * glm::vec4(1.0f,  -1.0f,   0.0f, 1.0f);
    glm::vec4 n10_v4 = pvMatInv * glm::vec4(1.0f,  1.0f,  0.0f, 1.0f);

    glm::vec4 f00_v4 = pvMatInv * glm::vec4(-1.0f, 1.0f,  1.0f, 1.0f);
    glm::vec4 f01_v4 = pvMatInv * glm::vec4(-1.0f, -1.0f,   1.0f, 1.0f);
    glm::vec4 f11_v4 = pvMatInv * glm::vec4(1.0f,  -1.0f,   1.0f, 1.0f);
    glm::vec4 f10_v4 = pvMatInv * glm::vec4(1.0f,  1.0f,  1.0f, 1.0f);


    glm::vec3 n00 = n00_v4 / n00_v4.w;
    glm::vec3 n01 = n01_v4 / n01_v4.w;
    glm::vec3 n11 = n11_v4 / n11_v4.w;
    glm::vec3 n10 = n10_v4 / n10_v4.w;

    glm::vec3 f00 = f00_v4 / f00_v4.w;
    glm::vec3 f01 = f01_v4 / f01_v4.w;
    glm::vec3 f11 = f11_v4 / f11_v4.w;
    glm::vec3 f10 = f10_v4 / f10_v4.w;


    planes[0] = getPlane(n00, f00, n01);    // left
    planes[1] = getPlane(n01, f01, n11);    // top
    planes[2] = getPlane(n11, f11, n10);    // right
    planes[3] = getPlane(n10, f10, n00);    // bottom
    planes[4] = getPlane(n01, n11, n00);    // near
    planes[5] = getPlane(f11, f01, f10);    // far
}


static glm::mat4x4 TRS(glm::vec3 pos, glm::vec3 rot, glm::vec3 scale) 
{
    glm::mat4x4 mat = glm::translate(glm::mat4(1.0f), pos);
    mat = glm::rotate(mat, rot.z, glm::vec3(0.0f, 0.0f, 1.0f));
    mat = glm::rotate(mat, rot.y, glm::vec3(0.0f, 1.0f, 0.0f));
    mat = glm::rotate(mat, rot.x, glm::vec3(1.0f, 0.0f, 0.0f));
    mat = glm::scale(mat, scale);
    return mat;
}


const std::vector<Vertex> axisVerteces = 
{
    // x
    {{0.0f, 0.0f, 0.0f},    {1.0f, 0.0f, 0.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
    {{1.0f, 0.0f, 0.0f},    {1.0f, 0.0f, 0.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
    // y
    {{0.0f, 0.0f, 0.0f},    {0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
    {{0.0f, 1.0f, 0.0f},    {0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
    // z
    {{0.0f, 0.0f, 0.0f},    {0.0f, 0.0f, 1.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
    {{0.0f, 0.0f, 1.0f},    {0.0f, 0.0f, 1.0f},   {0.0f, 0.0f, 0.0f},       {0.0f, 0.0f}},
};

const std::vector<uint32_t> axisIndices = 
{
    0, 1,
    2, 3,
    4, 5,
};


void Engine::init()
{
    m_materials.reserve(MAX_MATERIALS);
    m_meshes.reserve(MAX_MESHES);
    m_drawCalls.reserve(MAX_DRAWCALLS);
    m_objects.reserve(MAX_OBJECTS);

    m_window = new Window();
    m_window->init();

    m_vkGeneralResources = new VkGeneralResources();
    m_vkGeneralResources->init(m_window);

    m_vkHelper = new VkHelper(m_vkGeneralResources);

    m_forwardPass = new ForwardRenderPass(m_vkGeneralResources, m_vkHelper);
    m_forwardPass->createRenderPass();
    m_forwardPass->createFrameBuffer();

    m_deferredPass = new DeferredRenderPass(m_vkGeneralResources, m_vkHelper, MAX_FRAMES_IN_FLIGHT);
    m_deferredPass->createRenderPass();
    m_deferredPass->createFrameBuffer();

    m_activePassPtr = m_deferredPass;
    m_imGuiPassPtr = m_deferredPass;

    m_vkGeneralResources->initImGUI(m_imGuiPassPtr->m_renderPass, 1);

    createDescriptorLayouts();
    m_deferredPass->createDescriptorSetLayout();

    m_framesResources.resize(MAX_FRAMES_IN_FLIGHT);
    createCommandBuffer();
    createSyncObjects();

    createDescriptorPool();

    m_gpuDrivenRendering = new GpuDrivenRendering(m_vkGeneralResources, m_descriptorPool, MAX_OBJECTS, MAX_MESHES, 
        MAX_DRAWCALLS, MAX_FRAMES_IN_FLIGHT, m_vkHelper);
    m_gpuDrivenRendering->init();

    createBuffers();
    createDescriptorSets();
    m_deferredPass->createDescriptorSets(m_descriptorPool);

    m_axisMesh = createMesh(axisVerteces, axisIndices);
    m_axisMat = createMaterial("Data/Shaders/shader_vert.spv", "Data/Shaders/unlit_frag.spv", MaterialType::DbgLocalAxis);

    m_deferredFinalMat = createMaterial("Data/Shaders/read_from_gbuffer_vert.spv", "Data/Shaders/read_from_gbuffer_frag.spv", MaterialType::DeferredRead);

    auto* deferredPointLightMesh = createMesh("Data/sphere.obj");
    auto* deferredLightMat = createMaterial("Data/Shaders/deferred_point_light_vert.spv", "Data/Shaders/deferred_point_light_frag.spv", MaterialType::DeferredLight);
    m_deferredLightDrawCall = createDrawCall(deferredPointLightMesh, deferredLightMat, MAX_POIT_LIGHTS);

    m_startTime = std::chrono::high_resolution_clock::now();
    m_prevFrameTime = m_startTime;

    m_window->getCursorPos(&m_prevCursorPosX, &m_prevCursorPosY);
}

void Engine::beginFrame()
{
    m_frameTime = std::chrono::high_resolution_clock::now();

    m_secondsFromStart = std::chrono::duration<float, std::chrono::seconds::period>(m_frameTime - m_startTime).count();
    m_secondsFromPrevFrame = std::chrono::duration<float, std::chrono::seconds::period>(m_frameTime - m_prevFrameTime).count();

    m_window->getCursorPos(&m_cursorPosX, &m_cursorPosY);
    m_cursorPosDx = m_cursorPosX - m_prevCursorPosX;
    m_cursorPosDy = m_cursorPosY - m_prevCursorPosY;
}

bool Engine::renderAndEndFrame()
{
    bool shouldClose = m_window->windowShouldClose();

    glfwPollEvents();

    if (m_activePassPtr == m_imGuiPassPtr)
    {
        updateImGUI();
    }

    moveCamera();
    drawFrame();

    m_frames++;

    m_prevFrameTime = m_frameTime;

    m_prevCursorPosX = m_cursorPosX;
    m_prevCursorPosY = m_cursorPosY;

    if (shouldClose) 
    {
        vkDeviceWaitIdle(m_vkGeneralResources->getDevice());
    }

    return shouldClose;
}

void Engine::release()
{
    for (auto& material : m_materials)
    {
        destroyGraphicsPipeline(material);
    }

    for (auto& mesh : m_meshes)
    {
        destroyMesh(mesh);
    }

    m_deferredLightDrawCall = nullptr;
    m_deferredFinalMat = nullptr;

    m_axisMesh = nullptr;
    m_axisMat = nullptr;

    vkFreeMemory(m_vkGeneralResources->getDevice(), m_vertexIndicesBufferMemory, nullptr);
    vkDestroyBuffer(m_vkGeneralResources->getDevice(), m_vertexIndicesBuffer, nullptr);

    vkFreeMemory(m_vkGeneralResources->getDevice(), m_verticesBufferMemory, nullptr);
    vkDestroyBuffer(m_vkGeneralResources->getDevice(), m_verticesBuffer, nullptr);

    for (const auto& frameResources : m_framesResources)
    {
        vkDestroySemaphore(m_vkGeneralResources->getDevice(), frameResources.imageAvailableSemaphore, nullptr);
        vkDestroySemaphore(m_vkGeneralResources->getDevice(), frameResources.renderFinishedSemaphore, nullptr);
        vkDestroyFence(m_vkGeneralResources->getDevice(), frameResources.inFlightFence, nullptr);

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.globalDataBuffer, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.globalDataBufferMemory, nullptr);

        vkDestroyBuffer(m_vkGeneralResources->getDevice(), frameResources.perObjectDataBuffer, nullptr);
        vkFreeMemory(m_vkGeneralResources->getDevice(), frameResources.perObjectDataBufferMemory, nullptr);
    }

    m_gpuDrivenRendering->release();
    delete m_gpuDrivenRendering;
    m_gpuDrivenRendering = nullptr;

    vkDestroyDescriptorPool(m_vkGeneralResources->getDevice(), m_descriptorPool, nullptr);

    m_globalData_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
    m_perObjectData_descriptorSetLayout.destroyLayout(m_vkGeneralResources->getDevice());
    m_deferredPass->destroyDescriptorSetLayout();

    m_forwardPass->destroyFrameBuffer();
    m_deferredPass->destroyFrameBuffer();

    delete m_vkHelper;
    m_vkHelper = nullptr;

    m_vkGeneralResources->releaseImGUI();

    m_forwardPass->destroyRenderPass();
    delete m_forwardPass;
    m_forwardPass = nullptr;

    m_deferredPass->destroyRenderPass();
    delete m_deferredPass;
    m_deferredPass = nullptr;

    m_imGuiPassPtr = nullptr;
    m_activePassPtr = nullptr;

    m_vkGeneralResources->release();
    delete m_vkGeneralResources;
    m_vkGeneralResources = nullptr;

    m_window->release();
    delete m_window;
    m_window = nullptr;
}

DrawCall* Engine::createDrawCall(Mesh* mesh, Material* material, uint32_t maxInstances)
{
    m_drawCalls.push_back(DrawCall());
    DrawCall& drawCall = m_drawCalls.back();

    drawCall.material = material;
    drawCall.mesh = mesh;
    drawCall.drawCallIdx = static_cast<uint32_t>(m_drawCalls.size() - 1);
    if (m_drawCalls.size() > 1)
    {
        auto& prevDrawCall = m_drawCalls[m_drawCalls.size() - 2];
        drawCall.firstInstance = prevDrawCall.firstInstance + prevDrawCall.maxInstances;
    }
    else
    {
        drawCall.firstInstance = 0;
    }
    drawCall.maxInstances = maxInstances;

    m_gpuDrivenRendering->registeDrawCall(drawCall, m_drawCalls.size());

    return &drawCall;
}

RenderObject* Engine::createRenderObject(DrawCall* drawCall)
{
    m_objects.push_back(RenderObject());
    RenderObject& renderObject = m_objects.back();

    renderObject.drawCall = drawCall;

    return &renderObject;
}

RenderObject* Engine::createPointLight()
{
    return createRenderObject(m_deferredLightDrawCall);
}

void Engine::createDescriptorLayouts()
{
    m_globalData_descriptorSetLayout.addBiding(
        VkDescriptorType::VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);
    m_globalData_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());

    m_perObjectData_descriptorSetLayout.addBiding(
        VkDescriptorType::VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);
    m_perObjectData_descriptorSetLayout.addBiding(
        VkDescriptorType::VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
        VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT);
    m_perObjectData_descriptorSetLayout.createLayout(m_vkGeneralResources->getDevice());
}

void Engine::createDescriptorPool()
{
    std::array<VkDescriptorPoolSize, 3> sizes;
    sizes[0] = { VkDescriptorType::VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, (20) * MAX_FRAMES_IN_FLIGHT };
    sizes[1] = { VkDescriptorType::VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, (20) * MAX_FRAMES_IN_FLIGHT };
    sizes[2] = { VkDescriptorType::VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, (20) * MAX_FRAMES_IN_FLIGHT };

    VkDescriptorPoolCreateInfo createPoolInfo{ VkStructureType::VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, nullptr };
    createPoolInfo.flags = 0;
    createPoolInfo.maxSets = 20 * MAX_FRAMES_IN_FLIGHT;
    createPoolInfo.poolSizeCount = static_cast<uint32_t>(sizes.size());
    createPoolInfo.pPoolSizes = sizes.data();

    if (vkCreateDescriptorPool(m_vkGeneralResources->getDevice(), &createPoolInfo, nullptr, &m_descriptorPool) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create DescriptorPool");
    }
}

void Engine::createCommandBuffer() 
{
    VkCommandBufferAllocateInfo allocateInfo{ VkStructureType::VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, nullptr };
    allocateInfo.commandPool = m_vkGeneralResources->getCommandPool();
    allocateInfo.level = VkCommandBufferLevel::VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocateInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

    std::vector<VkCommandBuffer> commandBuffers(MAX_FRAMES_IN_FLIGHT);
    if (vkAllocateCommandBuffers(m_vkGeneralResources->getDevice(), &allocateInfo, commandBuffers.data()) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to allocate command buffer!");
    }

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        m_framesResources[i].commandBuffer = commandBuffers[i];
    }
}

void Engine::createSyncObjects()
{
    VkSemaphoreCreateInfo semaphoreCreateInfo{ VkStructureType::VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, nullptr };

    VkFenceCreateInfo fenceCreateInfo{ VkStructureType::VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, nullptr };
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    std::vector<VkSemaphore> imageAvailableSemaphores(MAX_FRAMES_IN_FLIGHT);
    std::vector<VkSemaphore> renderFinishedSemaphores(MAX_FRAMES_IN_FLIGHT);
    std::vector<VkFence> inFlightFences(MAX_FRAMES_IN_FLIGHT);

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        if (vkCreateSemaphore(m_vkGeneralResources->getDevice(), &semaphoreCreateInfo, nullptr, &imageAvailableSemaphores[i]) != VkResult::VK_SUCCESS
            || vkCreateSemaphore(m_vkGeneralResources->getDevice(), &semaphoreCreateInfo, nullptr, &renderFinishedSemaphores[i]) != VkResult::VK_SUCCESS
            || vkCreateFence(m_vkGeneralResources->getDevice(), &fenceCreateInfo, nullptr, &inFlightFences[i]) != VkResult::VK_SUCCESS)
        {
            throw std::runtime_error("failed to create synchronization objects for a frame!");
        }
    }

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
    {
        m_framesResources[i].imageAvailableSemaphore = imageAvailableSemaphores[i];
        m_framesResources[i].renderFinishedSemaphore = renderFinishedSemaphores[i];
        m_framesResources[i].inFlightFence = inFlightFences[i];
    }
}

void Engine::createBuffers()
{
    m_vkHelper->createBuffer(VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, sizeof(Vertex) * MAX_VERTEXES,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_verticesBuffer, m_verticesBufferMemory);

    m_vkHelper->createBuffer(VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT, sizeof(uint32_t) * MAX_INDEXES,
        VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_vertexIndicesBuffer, m_vertexIndicesBufferMemory);

    for (int i = 0; i < m_framesResources.size(); i++)
    {
        auto& frameResources = m_framesResources[i];

        m_vkHelper->createBuffer(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, sizeof(GlobalData), VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            frameResources.globalDataBuffer, frameResources.globalDataBufferMemory);

        m_vkHelper->createBuffer(VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, sizeof(InstanceData) * MAX_OBJECTS, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT,
            frameResources.perObjectDataBuffer, frameResources.perObjectDataBufferMemory);
    }
}

void Engine::createDescriptorSets() 
{
    for (int i = 0; i < m_framesResources.size(); i++)
    {
        auto& frameResources = m_framesResources[i];

        // global data
        {
            DescriptorSetBuilder setBuilder(&m_globalData_descriptorSetLayout);
            setBuilder.setBuffer(0, VkDescriptorBufferInfo{ frameResources.globalDataBuffer, 0, sizeof(GlobalData) });
            frameResources.globalDataDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), m_descriptorPool);
        }

        // per object data
        {
            DescriptorSetBuilder setBuilder(&m_perObjectData_descriptorSetLayout);
            setBuilder.setBuffer(0, VkDescriptorBufferInfo{ frameResources.perObjectDataBuffer, 0, sizeof(InstanceData) * MAX_OBJECTS });
            setBuilder.setBuffer(1, m_gpuDrivenRendering->getInstanceIndexPointer(i));
            frameResources.perObjectDataDescriptorSet = setBuilder.createSet(m_vkGeneralResources->getDevice(), m_descriptorPool);
        }
    }
}

struct GuiContext
{
    bool guiOpen;
    bool drawLocalAxis;

    GuiContext() :
        guiOpen{ false },
        drawLocalAxis{ false }
    {

    }
};
GuiContext guiContext;

void Engine::updateImGUI()
{
    m_vkGeneralResources->beginFrame_ImGUI();

    //ImGui::ShowDemoWindow();

    ImGui::Begin("dbg GUI", &guiContext.guiOpen);

    ImGui::Text("Controlls:");
    ImGui::Text("F1 - mouse mode");
    ImGui::Text("F2 - fly mode");
    ImGui::Text("move mouse - rotate camera");
    ImGui::Text("a/w/s/d - fly");
    ImGui::Text("q/e - fly down/up");
    ImGui::Text("shift - run");

    ImGui::Separator();

    ImGui::Text("Stats:");
    ImGui::Text("meshes: %d / %d (<loaded>/<max>)", m_meshes.size(), MAX_MESHES);
    ImGui::Text("vertices (loaded): %.1fk / %.1fk (<loaded>/<max>)", m_vertexCount / 1000.0f, MAX_VERTEXES / 1000.0f);
    ImGui::Text("materials: %d / %d (<loaded>/<max>)", m_materials.size(), MAX_MATERIALS);
    ImGui::Text("drawcalls: %d / %d (<currently>/<max>)", m_drawCalls.size(), MAX_DRAWCALLS);
    ImGui::Text("objects (and point lights): %d / %d / %d (<afterCulling>/<onScene>/<max>)", -1, m_objects.size(), MAX_OBJECTS);
    uint32_t verticesOnScene = std::accumulate(m_objects.begin(), m_objects.end(), 0, [](auto sum, const auto& obj) { return sum + obj.drawCall->mesh->indices; });
    ImGui::Text("vertices on scene: %.1fk / %.1fk (<afterCulling>/<onScene>)", -1, verticesOnScene / 1000.0f);

    ImGui::Separator();

    ImGui::Text("Enviroment:");
    ImGui::ColorEdit4("ambientLight", &environment.ambientLight.x);
    ImGui::ColorEdit4("sunLight", &environment.lightColor.x);

    ImGui::Separator();

    ImGui::Text("Dbg");
    ImGui::Checkbox("drawLocalAxis: ", &guiContext.drawLocalAxis);

    ImGui::End();
}

void Engine::moveCamera()
{
    if (m_window->isKeyPressed(GLFW_KEY_F1)) 
    {
        m_window->showCursor();
    }
    if (m_window->isKeyPressed(GLFW_KEY_F2)) 
    {
        m_window->hideAndGrabCursor();
    }

    if (!m_window->isCursorDisaplyed())
    {
        glm::vec3 cameraRotDir = glm::vec3(0.0f);

        cameraRotDir += glm::vec3(-m_cursorPosDy, 0.0f, 0.0f);
        cameraRotDir += glm::vec3(0.0f, -m_cursorPosDx, 0.0f);

        environment.cameraRotation += cameraRotDir * m_secondsFromPrevFrame * 0.1f;
    }

    glm::vec3 cameraMoveDir = glm::vec3(0.0f);
    if (m_window->isKeyPressed(GLFW_KEY_W)) 
    {
        cameraMoveDir += glm::vec3(0.0f, 0.0f, -1.0f);
    }
    if (m_window->isKeyPressed(GLFW_KEY_S))
    {
        cameraMoveDir += glm::vec3(0.0f, 0.0f, 1.0f);
    }
    if (m_window->isKeyPressed(GLFW_KEY_D)) 
    {
        cameraMoveDir += glm::vec3(1.0f, 0.0f, 0.0f);
    }
    if (m_window->isKeyPressed(GLFW_KEY_A)) 
    {
        cameraMoveDir += glm::vec3(-1.0f, 0.0f, 0.0f);
    }
    if (m_window->isKeyPressed(GLFW_KEY_Q)) 
    {
        cameraMoveDir += glm::vec3(0.0f, -1.0f, 0.0f);
    }
    if (m_window->isKeyPressed(GLFW_KEY_E)) 
    {
        cameraMoveDir += glm::vec3(0.0f, 1.0f, 0.0f);
    }

    if (glm::dot(cameraMoveDir, cameraMoveDir) > 0.0f) 
    {
        glm::vec3 rot = environment.cameraRotation;
        glm::mat4x4 cameraModel = glm::rotate(glm::mat4(1.0f), rot.z, glm::vec3(0.0f, 0.0f, 1.0f));
        cameraModel = glm::rotate(cameraModel, rot.y, glm::vec3(0.0f, 1.0f, 0.0f));
        cameraModel = glm::rotate(cameraModel, rot.x, glm::vec3(1.0f, 0.0f, 0.0f));

        cameraMoveDir = glm::normalize(cameraMoveDir);
        if (m_window->isKeyPressed(GLFW_KEY_LEFT_SHIFT)) 
        {
            cameraMoveDir *= 3.0f;
        }
        glm::vec4 cameraMoveDirV4 = glm::vec4(cameraMoveDir, 0.0f);
        cameraMoveDir = cameraModel * cameraMoveDirV4;  // transform cameraMoveDir from local to world 

        environment.cameraPosition += cameraMoveDir * m_secondsFromPrevFrame * 2.0f;
    }
}

void Engine::drawFrame()
{
    int frameIdx = m_frames % MAX_FRAMES_IN_FLIGHT;

    FrameResources& frameResources = m_framesResources[frameIdx];

    if (vkWaitForFences(m_vkGeneralResources->getDevice(), 1, &frameResources.inFlightFence, VK_TRUE, UINT64_MAX) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("vkWaitForFences");
    }
    if (vkResetFences(m_vkGeneralResources->getDevice(), 1, &frameResources.inFlightFence) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("vkResetFences");
    }

    uint32_t imageIndex;
    if (vkAcquireNextImageKHR(m_vkGeneralResources->getDevice(), m_vkGeneralResources->getSwapchain(), UINT64_MAX,
        frameResources.imageAvailableSemaphore, VK_NULL_HANDLE, &imageIndex) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("vkAcquireNextImageKHR");
    }

    if (vkResetCommandBuffer(frameResources.commandBuffer, 0) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("vkResetCommandBuffer");
    }

    recordCommandBuffer(frameResources, imageIndex, frameIdx);

    VkSubmitInfo submitInfo{ VkStructureType::VK_STRUCTURE_TYPE_SUBMIT_INFO, nullptr };
    submitInfo.waitSemaphoreCount = 1;
    VkSemaphore waitSemaphores[] = { frameResources.imageAvailableSemaphore };
    submitInfo.pWaitSemaphores = waitSemaphores;
    VkPipelineStageFlags waitStages[]{ VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &frameResources.commandBuffer;
    submitInfo.signalSemaphoreCount = 1;
    VkSemaphore signalSemaphores[] = { frameResources.renderFinishedSemaphore };
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(m_vkGeneralResources->getGraphicsQueue(), 1, &submitInfo, frameResources.inFlightFence) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to submit draw command buffer!");
    }

    VkPresentInfoKHR presentInfo{ VkStructureType::VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, nullptr };
    presentInfo.waitSemaphoreCount = 1;
    VkSemaphore presentWaitSemaphores[] = { frameResources.renderFinishedSemaphore };
    presentInfo.pWaitSemaphores = presentWaitSemaphores;
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = &m_vkGeneralResources->getSwapchain();
    presentInfo.pImageIndices = &imageIndex;
    presentInfo.pResults = nullptr;

    if (vkQueuePresentKHR(m_vkGeneralResources->getPresentQueue(), &presentInfo) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to present swap chain image!");
    }
}

void Engine::recordCommandBuffer(FrameResources& frameResources, uint32_t imageIndex, int frameIdx) 
{
    // beging cmd buffer

    VkCommandBufferBeginInfo beginInfo{ VkStructureType::VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, nullptr };
    beginInfo.flags = 0;
    beginInfo.pInheritanceInfo = nullptr;

    if (vkBeginCommandBuffer(frameResources.commandBuffer, &beginInfo) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to begin recording command buffer!");
    }

    // V P matrices

    glm::mat4x4 view = glm::inverse(TRS(environment.cameraPosition, environment.cameraRotation, glm::vec3(1.0f)));
    glm::mat4x4 proj = glm::perspective(glm::radians(45.0f), (float)m_vkGeneralResources->getSwapchainExtent().width / m_vkGeneralResources->getSwapchainExtent().height, 0.1f, 50.0f);
    proj[1][1] *= -1.0;
    glm::mat4x4 pvMat = proj * view;

    // gpu drive rendering (compute shaders)

    int objectCount = m_objects.size();
    {
        GpuDrivenRendering::ConfigData globalData;
        getCameraPlanes(globalData.cameraPlanes, glm::inverse(pvMat));
        globalData.drawCalls = static_cast<uint32_t>(m_drawCalls.size());
        globalData.objects = objectCount;
        globalData.replaceWithMeshIdx = m_axisMesh->meshIdx;
        m_gpuDrivenRendering->updateGlobalData(frameIdx, globalData);
        m_gpuDrivenRendering->updateObjectData(frameIdx, m_objects.data(), objectCount);
        m_gpuDrivenRendering->dispatch(frameIdx, frameResources.commandBuffer, m_drawCalls.size(), objectCount, guiContext.drawLocalAxis);
        m_gpuDrivenRendering->setBarriers(frameIdx, frameResources.commandBuffer, m_drawCalls.size(), objectCount, guiContext.drawLocalAxis);
    }

    // update global data

    {
        GlobalData globalData;
        globalData.pvMat = pvMat;
        globalData.inv_view_projection = glm::inverse(pvMat);
        globalData.inv_resolution = glm::vec4(1.0f / m_vkGeneralResources->getSwapchainExtent().width, 1.0f / m_vkGeneralResources->getSwapchainExtent().height, 0.0f, 0.0f);
        globalData.ambientLight = environment.ambientLight;
        globalData.lightDir = environment.lightDir;
        globalData.lightColor = environment.lightColor;

        void* data;
        vkMapMemory(m_vkGeneralResources->getDevice(), frameResources.globalDataBufferMemory, 0, sizeof(GlobalData), 0, &data);
        memcpy(data, &globalData, sizeof(GlobalData));
        vkUnmapMemory(m_vkGeneralResources->getDevice(), frameResources.globalDataBufferMemory);
    }

    // update per object data

    {
        void* data;
        vkMapMemory(m_vkGeneralResources->getDevice(), frameResources.perObjectDataBufferMemory, 0, sizeof(InstanceData) * objectCount, 0, &data);
        InstanceData* instanceData = (InstanceData*)data;
        for (int i = 0; i < objectCount; i++)
        {
            RenderObject& renderObject = m_objects[i];
            instanceData[i].mMat = TRS(renderObject.position, renderObject.rotation, renderObject.scale);
        }
        vkUnmapMemory(m_vkGeneralResources->getDevice(), frameResources.perObjectDataBufferMemory);
    }

    // begin pass (g buffer)

    m_activePassPtr->beginPass(frameResources.commandBuffer, imageIndex, environment.backgroundColor);

    // render loop

    std::array<VkBuffer, 1> vertexBuffers = { m_verticesBuffer };
    std::array<VkDeviceSize, 1> vertexBufferOffsets{ 0 };
    vkCmdBindVertexBuffers(frameResources.commandBuffer, 0, static_cast<uint32_t>(vertexBuffers.size()), vertexBuffers.data(), vertexBufferOffsets.data());
    vkCmdBindIndexBuffer(frameResources.commandBuffer, m_vertexIndicesBuffer, 0, VkIndexType::VK_INDEX_TYPE_UINT32);

    for (int i = 0; i < m_drawCalls.size(); i++)
    {
        if (i == m_deferredLightDrawCall->drawCallIdx)
        {
            continue;
        }

        const auto& drawCall = m_drawCalls[i];

        vkCmdBindPipeline(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, drawCall.material->graphicsPipeline);
        
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, drawCall.material->pipelineLayout,
            0, 1, &frameResources.globalDataDescriptorSet, 0, nullptr);
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, drawCall.material->pipelineLayout,
            1, 1, &frameResources.perObjectDataDescriptorSet, 0, nullptr);

        vkCmdDrawIndexedIndirect(
            frameResources.commandBuffer,
            m_gpuDrivenRendering->getDrawArgsBuffer(frameIdx),
            sizeof(VkDrawIndexedIndirectCommand) * drawCall.drawCallIdx,
            1,
            sizeof(VkDrawIndexedIndirectCommand));
    }

    if (m_activePassPtr == m_deferredPass)
    {
        m_deferredPass->nextSubPass(frameResources.commandBuffer);

        // "final"

        vkCmdBindPipeline(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredFinalMat->graphicsPipeline);
        
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredFinalMat->pipelineLayout,
            0, 1, &frameResources.globalDataDescriptorSet, 0, nullptr);
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredFinalMat->pipelineLayout,
            2, 1, &m_deferredPass->m_framesResources[frameIdx].attachmentsDescriptorSet, 0, nullptr);

        vkCmdDrawIndexed(frameResources.commandBuffer, 3, 1, 0, 0, 1);

        // light

        vkCmdBindPipeline(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredLightDrawCall->material->graphicsPipeline);
        
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredLightDrawCall->material->pipelineLayout,
            0, 1, &frameResources.globalDataDescriptorSet, 0, nullptr);
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredLightDrawCall->material->pipelineLayout,
            1, 1, &frameResources.perObjectDataDescriptorSet, 0, nullptr);
        vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_deferredLightDrawCall->material->pipelineLayout,
            2, 1, &m_deferredPass->m_framesResources[frameIdx].attachmentsDescriptorSet, 0, nullptr);

        vkCmdDrawIndexedIndirect(
            frameResources.commandBuffer,
            m_gpuDrivenRendering->getDrawArgsBuffer(frameIdx),
            sizeof(VkDrawIndexedIndirectCommand) * m_deferredLightDrawCall->drawCallIdx,
            1,
            sizeof(VkDrawIndexedIndirectCommand));
    }

    // dbg local axis of objects

    if (guiContext.drawLocalAxis)
    {
        for (int i = 0; i < m_drawCalls.size(); i++)
        {
            const auto& drawCall = m_drawCalls[i];

            vkCmdBindPipeline(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_axisMat->graphicsPipeline);
            
            vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_axisMat->pipelineLayout,
                0, 1, &frameResources.globalDataDescriptorSet, 0, nullptr);
            vkCmdBindDescriptorSets(frameResources.commandBuffer, VkPipelineBindPoint::VK_PIPELINE_BIND_POINT_GRAPHICS, m_axisMat->pipelineLayout,
                1, 1, &frameResources.perObjectDataDescriptorSet, 0, nullptr);

            vkCmdDrawIndexedIndirect(
                frameResources.commandBuffer,
                m_gpuDrivenRendering->getDrawArgsBufferCopy(frameIdx),
                sizeof(VkDrawIndexedIndirectCommand) * drawCall.drawCallIdx,
                1,
                sizeof(VkDrawIndexedIndirectCommand));
        }
    }

    if (m_activePassPtr == m_imGuiPassPtr)
    {
        m_vkGeneralResources->endFrame_ImGUI(frameResources.commandBuffer);
    }

    // end pass

    m_activePassPtr->endPass(frameResources.commandBuffer);

    // end cmd buffer

    if (vkEndCommandBuffer(frameResources.commandBuffer) != VkResult::VK_SUCCESS)
    {
        throw std::runtime_error("failed to record command buffer!");
    }
}
