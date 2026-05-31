#pragma once

#include <vulkan/vulkan.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

#include <array>

struct Vertex 
{
    glm::vec3 pos;
    glm::vec3 color;
    glm::vec3 normal;
    glm::vec2 texCoord;

    static VkVertexInputBindingDescription getBindingDescription() 
    {
        VkVertexInputBindingDescription description{};
        description.binding = 0;
        description.stride = sizeof(Vertex);
        description.inputRate = VkVertexInputRate::VK_VERTEX_INPUT_RATE_VERTEX;
        return description;
    }

    static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescription() 
    {
        std::array<VkVertexInputAttributeDescription, 4> descriptions{};

        descriptions[0].location = 0;
        descriptions[0].binding = 0;
        descriptions[0].format = VkFormat::VK_FORMAT_R32G32B32_SFLOAT;
        descriptions[0].offset = offsetof(Vertex, pos);

        descriptions[1].location = 1;
        descriptions[1].binding = 0;
        descriptions[1].format = VkFormat::VK_FORMAT_R32G32B32_SFLOAT;
        descriptions[1].offset = offsetof(Vertex, normal);

        descriptions[2].location = 2;
        descriptions[2].binding = 0;
        descriptions[2].format = VkFormat::VK_FORMAT_R32G32B32_SFLOAT;
        descriptions[2].offset = offsetof(Vertex, color);

        descriptions[3].location = 3;
        descriptions[3].binding = 0;
        descriptions[3].format = VkFormat::VK_FORMAT_R32G32_SFLOAT;
        descriptions[3].offset = offsetof(Vertex, texCoord);

        return descriptions;
    }
};

struct GlobalData 
{
    glm::mat4x4 pvMat;
    glm::mat4x4 inv_view_projection;
    glm::vec4 inv_resolution;

    glm::vec4 ambientLight;
    glm::vec4 lightDir;
    glm::vec4 lightColor;
};

struct InstanceData 
{
    glm::mat4x4 mMat;
};