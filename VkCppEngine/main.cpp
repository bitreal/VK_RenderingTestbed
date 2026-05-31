#include "Engine.h"

#include <glm/gtx/rotate_vector.hpp>

#include <cstdlib>
#include <iostream>

const std::vector<Vertex> quadVerteces = 
{
    {{-0.5f, -0.5f, 0.0f},    {1.0f, 0.0f, 0.0f},   {0.0f, 0.0f, 1.0f},       {1.0f, 0.0f}},
    {{0.5f, -0.5f, 0.0f},     {1.0f, 1.0f, 1.0f},   {0.0f, 0.0f, 1.0f},       {0.0f, 0.0f}},
    {{0.5f, 0.5f, 0.0f},      {0.0f, 0.0f, 1.0f},   {0.0f, 0.0f, 1.0f},       {0.0f, 1.0f}},
    {{-0.5f, 0.5f, 0.0f},     {0.0f, 1.0f, 0.0f},   {0.0f, 0.0f, 1.0f},       {1.0f, 1.0f}},
};

const std::vector<uint32_t> quadIndices = 
{
    0, 1, 2, 2, 3, 0,
    4, 5, 6, 6, 7, 4,
};

class VkApp 
{

public:

    void run() 
    {
        init();
        mainLoop();
        release();
    }

private:

    Engine m_engine;
    RenderObject* m_object;

    void init() 
    {
        m_engine.init();
        loadScene();
    }

    void loadScene()
    {
        Environment& environment = m_engine.environment;
        environment.backgroundColor = {0.03f, 0.03f, 0.03f, 1.0f};

        environment.ambientLight = glm::vec4(0.1f, 0.1f, 0.1f, 0.0f);
        environment.cameraPosition = glm::vec3(0.0f, 0.0f, 5.0f);
        environment.cameraRotation = glm::vec3(0.0f, 0.0f, 0.0f);

        environment.lightColor = glm::vec4(0.3f, 0.5f, 0.3f, 0.0f);
        environment.lightDir = glm::normalize(glm::vec4(1.0f, 1.0f, 1.0f, 0.0f));

        Mesh* vikingRoomMesh = m_engine.createMesh("Data/VikingRoom/viking_room.obj");
        Mesh* cubeMesh = m_engine.createMesh("Data/cube.obj");
        Mesh* smoothCubeMesh = m_engine.createMesh("Data/smoothCube.obj");
        Mesh* sphereMesh = m_engine.createMesh("Data/sphere.obj");
        Mesh* torusMesh = m_engine.createMesh("Data/torus.obj");
        Mesh* treeMesh = m_engine.createMesh("Data/ChristmasTree.obj");

        //Material* material = m_engine.createMaterial("Data/Shaders/shader_vert.spv", "Data/Shaders/shader_frag.spv", MaterialType::Forward);
        Material* material = m_engine.createMaterial("Data/Shaders/shader_vert.spv", "Data/Shaders/draw_into_gbuffer_frag.spv", MaterialType::DeferredWrite);
        
        DrawCall* vikingRoomDC = m_engine.createDrawCall(vikingRoomMesh, material, 10);
        DrawCall* cubeDC = m_engine.createDrawCall(cubeMesh, material, 10);
        DrawCall* smoothCubeDC = m_engine.createDrawCall(smoothCubeMesh, material, 3000);
        DrawCall* sphereDC = m_engine.createDrawCall(sphereMesh, material, 10);
        DrawCall* torusDC = m_engine.createDrawCall(torusMesh, material, 10);
        DrawCall* treeDC = m_engine.createDrawCall(treeMesh, material, 10);

        for (int x = 0; x <= 50; x++)
        {
            for (int z = 0; z <= 50; z++)
            {
                RenderObject* obj = m_engine.createRenderObject(smoothCubeDC);
                obj->position = glm::vec3(x, -2.0f, z);
                obj->rotation = glm::vec3(0.0f);
                obj->scale = glm::vec3(0.5f);

                if (x % 3 == 0 && z % 3 == 0)
                {
                    RenderObject* pointLight = m_engine.createPointLight();
                    pointLight->position = glm::vec3(x, -1.0f, z);
                    pointLight->rotation = glm::vec3(0.0f);
                    pointLight->scale = glm::vec3(1.5f);
                }
            }
        }
        
        m_object = m_engine.createRenderObject(vikingRoomDC);
        m_object->position = glm::vec3(0.0f);
        m_object->rotation = glm::vec3(0.0f);
        m_object->scale = glm::vec3(0.1f);

        RenderObject* cube = m_engine.createRenderObject(cubeDC);
        cube->position = glm::vec3(1.0f, 0.0f, 0.0f);
        cube->rotation = glm::vec3(0.0f);
        cube->scale = glm::vec3(0.2f);

        RenderObject* torus = m_engine.createRenderObject(torusDC);
        torus->position = glm::vec3(0.0f, 1.0f, 0.0f);
        torus->rotation = glm::vec3(0.0f);
        torus->scale = glm::vec3(0.2f);

        RenderObject* sphere = m_engine.createRenderObject(sphereDC);
        sphere->position = glm::vec3(0.0f, 0.0f, 1.0f);
        sphere->rotation = glm::vec3(0.0f);
        sphere->scale = glm::vec3(0.2f);

        RenderObject* tree = m_engine.createRenderObject(treeDC);
        tree->position = glm::vec3(10.0f, -2.0f, 10.0f);
        tree->rotation = glm::vec3(0.0f);
        tree->scale = glm::vec3(0.2f);

        RenderObject* pointLight2 = m_engine.createPointLight();
        pointLight2->position = glm::vec3(10.0f, 4.0f, 10.0);
        pointLight2->rotation = glm::vec3(0.0f);
        pointLight2->scale = glm::vec3(2.0f);
    }

    void mainLoop() 
    {
        do
        {
            m_engine.beginFrame();

            float r = m_engine.getSecondsFromStart() * -0.5f * glm::radians(90.0f);
            m_object->rotation = glm::vec3(glm::radians(-90.0f), r, 0.0f);

            Environment& environment = m_engine.environment;
            environment.lightDir = glm::rotateY(environment.lightDir, glm::radians(m_engine.getSecondsFromPrevFrame() * 90.0f));

        } while (!m_engine.renderAndEndFrame());
    }

    void release() 
    {
        m_engine.release();
    }
};

int main()
{
    VkApp app;

    try 
    {
        app.run();
    }
    catch (const std::exception& e) 
    {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}