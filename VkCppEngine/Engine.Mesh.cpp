#include "Engine.h"

#include "VkGeneralResources.h"
#include "VkHelper.h"
#include "GpuDrivenRendering.h"

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#include <stdexcept>
#include <algorithm>

void load3dModel(std::vector<Vertex>& vertices, std::vector<uint32_t>& indices, const char* modelFilePath) 
{
    tinyobj::attrib_t attrib;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warn, err;

    if (!tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, modelFilePath)) 
    {
        throw std::runtime_error(warn + err);
    }

    for (const auto& shape : shapes) 
    {
        for (const auto& index : shape.mesh.indices) 
        {
            Vertex vertex{};
            vertex.pos = 
            {
                attrib.vertices[3 * index.vertex_index + 0],
                attrib.vertices[3 * index.vertex_index + 1],
                attrib.vertices[3 * index.vertex_index + 2],
            };
            vertex.normal = 
            {
                attrib.normals[3 * index.normal_index + 0],
                attrib.normals[3 * index.normal_index + 1],
                attrib.normals[3 * index.normal_index + 2],
            };
            vertex.texCoord = 
            {
                attrib.texcoords[2 * index.texcoord_index + 0],
                1.0f - attrib.texcoords[2 * index.texcoord_index + 1],
            };
            vertex.color = { 1.0f, 1.0f, 1.0f };

            vertices.push_back(vertex);
            indices.push_back(static_cast<uint32_t>(indices.size()));
        }
    }
}

Mesh* Engine::createMesh(const char* modelFilePath) 
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    load3dModel(vertices, indices, modelFilePath);
    return createMesh(vertices, indices);
}

Mesh* Engine::createMesh(const std::vector<Vertex>& vertices, const std::vector<uint32_t>& indices) 
{
    m_meshes.push_back(Mesh());
    Mesh& mesh = m_meshes.back();

    std::vector<uint32_t> shiftedIndices(indices.size());
    for (int i = 0; i < indices.size(); i++) 
    {
        shiftedIndices[i] = m_vertexCount + indices[i];
    }

    mesh.meshIdx = static_cast<uint32_t>(m_meshes.size() - 1);
    mesh.firstIndex = m_vertexIndexCount;
    createVerticesBuffer(vertices, mesh);
    createVertexIndicesBuffer(shiftedIndices, mesh);
    mesh.indices = static_cast<uint32_t>(indices.size());
    if (vertices.size() > 0)
    {
        auto farthestVertex = std::max_element(
            vertices.begin(),
            vertices.end(),
            [](const auto& a, const auto& b) { return glm::dot(a.pos, a.pos) < glm::dot(b.pos, b.pos); });
        mesh.maxSizeLS = glm::length(farthestVertex->pos);
    }
    else
    {
        mesh.maxSizeLS = 0.0f;
    }

    m_gpuDrivenRendering->registerMesh(mesh, m_meshes.size());

    return &mesh;
}

void Engine::createVerticesBuffer(const std::vector<Vertex>& vertices, Mesh& mesh)
{
    VkDeviceSize bufferSize = sizeof(Vertex) * vertices.size();

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    m_vkHelper->createBuffer(VK_BUFFER_USAGE_TRANSFER_SRC_BIT, bufferSize, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer, stagingBufferMemory);

    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices.data(), (size_t)bufferSize);
    vkUnmapMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory);

    m_vkHelper->copyBuffer(stagingBuffer, sizeof(Vertex) * m_vertexCount, m_verticesBuffer, bufferSize);
    m_vertexCount += static_cast<uint32_t>(vertices.size());

    vkDestroyBuffer(m_vkGeneralResources->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory, nullptr);
}

void Engine::createVertexIndicesBuffer(const std::vector<uint32_t>& indices, Mesh& mesh) 
{
    VkDeviceSize bufferSize = sizeof(uint32_t) * indices.size();

    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    m_vkHelper->createBuffer(VK_BUFFER_USAGE_TRANSFER_SRC_BIT, bufferSize, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        stagingBuffer, stagingBufferMemory);

    void* data;
    vkMapMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, indices.data(), (size_t)bufferSize);
    vkUnmapMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory);

    m_vkHelper->copyBuffer(stagingBuffer, sizeof(uint32_t) * m_vertexIndexCount, m_vertexIndicesBuffer, bufferSize);
    m_vertexIndexCount += static_cast<uint32_t>(indices.size());

    vkDestroyBuffer(m_vkGeneralResources->getDevice(), stagingBuffer, nullptr);
    vkFreeMemory(m_vkGeneralResources->getDevice(), stagingBufferMemory, nullptr);
}

void Engine::destroyMesh(Mesh& mesh)
{
}