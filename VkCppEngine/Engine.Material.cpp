#include "Engine.h"

#include "VkGeneralResources.h"
#include "VkHelper.h"
#include "HelperFunctions.h"
#include "RenderPass.h"

#include <array>
#include <stdexcept>

struct MaterialCreateInfo
{
    VkShaderModule vertShaderModule;
    VkShaderModule fragShaderModule;

    VkPrimitiveTopology topology;

    VkCullModeFlagBits cullMode;

    VkBool32 depthTestEnable;
    VkBool32 depthWriteEnable;

    uint32_t attachmentCount;
    VkPipelineColorBlendAttachmentState* pAttachments;

    uint32_t setLayoutCount;
    const VkDescriptorSetLayout* pSetLayouts;

    VkRenderPass renderPass;
    uint32_t subpass;
};

Material* Engine::createMaterial(const char* vertShaderFilePath, const char* fragShaderPath, MaterialType matType)
{
    m_materials.push_back(Material());

    Material& material = m_materials.back();

    auto vertShaderCode = readFile(vertShaderFilePath);
    auto fragShaderCode = readFile(fragShaderPath);
    VkShaderModule vertShaderModule = m_vkHelper->createShaderModule(vertShaderCode);
    VkShaderModule fragShaderModule = m_vkHelper->createShaderModule(fragShaderCode);

    std::vector<VkPipelineColorBlendAttachmentState> colorBlendAttachments;

    VkPipelineColorBlendAttachmentState colorBlendAttachment;
    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    if (matType == MaterialType::DeferredLight)
    {
        colorBlendAttachment.blendEnable = VK_TRUE;
        colorBlendAttachment.srcColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.dstColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.colorBlendOp = VkBlendOp::VK_BLEND_OP_ADD;
    }
    else
    {
        colorBlendAttachment.blendEnable = VK_FALSE;
        colorBlendAttachment.srcColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
        colorBlendAttachment.dstColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ZERO;
        colorBlendAttachment.colorBlendOp = VkBlendOp::VK_BLEND_OP_ADD;
    }
    colorBlendAttachment.srcAlphaBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
    colorBlendAttachment.dstAlphaBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ZERO;
    colorBlendAttachment.alphaBlendOp = VkBlendOp::VK_BLEND_OP_ADD;
    colorBlendAttachments.push_back(colorBlendAttachment);
    if (matType == MaterialType::DeferredWrite)
    {
        VkPipelineColorBlendAttachmentState normalBlendAttachment;
        normalBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        normalBlendAttachment.blendEnable = VK_FALSE;
        normalBlendAttachment.srcColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
        normalBlendAttachment.dstColorBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ZERO;
        normalBlendAttachment.colorBlendOp = VkBlendOp::VK_BLEND_OP_ADD;
        normalBlendAttachment.srcAlphaBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ONE;
        normalBlendAttachment.dstAlphaBlendFactor = VkBlendFactor::VK_BLEND_FACTOR_ZERO;
        normalBlendAttachment.alphaBlendOp = VkBlendOp::VK_BLEND_OP_ADD;
        colorBlendAttachments.push_back(normalBlendAttachment);
    }

    std::vector<VkDescriptorSetLayout> descriptorSetLayouts =
    {
        m_globalData_descriptorSetLayout.getLayout(),
        m_perObjectData_descriptorSetLayout.getLayout()
    };
    if (matType == MaterialType::DeferredRead || matType == MaterialType::DeferredLight) 
    {
        descriptorSetLayouts.push_back(m_deferredPass->m_frameBufferAttachments_descriptorSetLayout.getLayout());
    }

    MaterialCreateInfo materialCreateInfo;
    materialCreateInfo.vertShaderModule = vertShaderModule;
    materialCreateInfo.fragShaderModule = fragShaderModule;
    if (matType == MaterialType::DbgLocalAxis)
    {
        materialCreateInfo.topology = VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
    }
    else
    {
        materialCreateInfo.topology = VkPrimitiveTopology::VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    }
    materialCreateInfo.cullMode = VK_CULL_MODE_BACK_BIT;
    materialCreateInfo.depthTestEnable = matType != MaterialType::DbgLocalAxis;
    materialCreateInfo.depthWriteEnable = (matType != MaterialType::DeferredRead && matType != MaterialType::DeferredLight && matType != MaterialType::DbgLocalAxis);
    materialCreateInfo.attachmentCount = colorBlendAttachments.size();
    materialCreateInfo.pAttachments = colorBlendAttachments.data();
    materialCreateInfo.setLayoutCount = descriptorSetLayouts.size();
    materialCreateInfo.pSetLayouts = descriptorSetLayouts.data();
    switch (matType)
    {
    case MaterialType::DeferredWrite:
        materialCreateInfo.renderPass = m_deferredPass->m_renderPass;
        materialCreateInfo.subpass = 0;
        break;
    case MaterialType::DeferredRead:
    case MaterialType::DeferredLight:
    case MaterialType::DbgLocalAxis:
        materialCreateInfo.renderPass = m_deferredPass->m_renderPass;
        materialCreateInfo.subpass = 1;
        break;
    default:
        materialCreateInfo.renderPass = m_forwardPass->m_renderPass;
        materialCreateInfo.subpass = 0;
        break;
    }

    createGraphicsPipeline(materialCreateInfo, material);

    vkDestroyShaderModule(m_vkGeneralResources->getDevice(), vertShaderModule, nullptr);
    vkDestroyShaderModule(m_vkGeneralResources->getDevice(), fragShaderModule, nullptr);

    return &material;
}

void Engine::createGraphicsPipeline(MaterialCreateInfo materialCreateInfo, Material& material) 
{

    VkPipelineShaderStageCreateInfo vertShaderStage{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr };
    vertShaderStage.stage = VkShaderStageFlagBits::VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStage.pName = "main";
    vertShaderStage.module = materialCreateInfo.vertShaderModule;

    VkPipelineShaderStageCreateInfo fragShaderStage{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr };
    fragShaderStage.stage = VkShaderStageFlagBits::VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStage.pName = "main";
    fragShaderStage.module = materialCreateInfo.fragShaderModule;

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertShaderStage, fragShaderStage };

    VkVertexInputBindingDescription vertexBindingDescription = Vertex::getBindingDescription();
    auto vertexAttributeDescriptions = Vertex::getAttributeDescription();

    VkPipelineVertexInputStateCreateInfo vertexInputState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, nullptr };
    vertexInputState.vertexBindingDescriptionCount = 1;
    vertexInputState.pVertexBindingDescriptions = &vertexBindingDescription;
    vertexInputState.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributeDescriptions.size());
    vertexInputState.pVertexAttributeDescriptions = vertexAttributeDescriptions.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssamblyState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, nullptr };
    inputAssamblyState.topology = materialCreateInfo.topology;
    inputAssamblyState.primitiveRestartEnable = VK_FALSE;

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(m_vkGeneralResources->getSwapchainExtent().width);
    viewport.height = static_cast<float>(m_vkGeneralResources->getSwapchainExtent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = m_vkGeneralResources->getSwapchainExtent();
    VkPipelineViewportStateCreateInfo viewportState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, nullptr };
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo rasteriaztionState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, nullptr };
    rasteriaztionState.depthClampEnable = VK_FALSE;
    rasteriaztionState.rasterizerDiscardEnable = VK_FALSE;
    rasteriaztionState.polygonMode = VkPolygonMode::VK_POLYGON_MODE_FILL;
    rasteriaztionState.lineWidth = 1.0f;
    rasteriaztionState.cullMode = materialCreateInfo.cullMode;
    rasteriaztionState.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasteriaztionState.depthBiasEnable = VK_FALSE;
    rasteriaztionState.depthBiasConstantFactor = 0.0f;
    rasteriaztionState.depthBiasClamp = 0.0f;
    rasteriaztionState.depthBiasSlopeFactor = 0.0f;

    VkPipelineMultisampleStateCreateInfo multisampleState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, nullptr };
    multisampleState.sampleShadingEnable = VK_FALSE;
    multisampleState.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampleState.minSampleShading = 1.0f;
    multisampleState.pSampleMask = nullptr;
    multisampleState.alphaToCoverageEnable = VK_FALSE;
    multisampleState.alphaToOneEnable = VK_FALSE;

    VkPipelineDepthStencilStateCreateInfo depthStencilState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, nullptr };
    depthStencilState.depthTestEnable = materialCreateInfo.depthTestEnable;
    depthStencilState.depthWriteEnable = materialCreateInfo.depthWriteEnable;
    depthStencilState.depthCompareOp = VkCompareOp::VK_COMPARE_OP_LESS_OR_EQUAL;
    depthStencilState.depthBoundsTestEnable = VK_FALSE;
    depthStencilState.minDepthBounds = 0.0f;
    depthStencilState.maxDepthBounds = 1.0f;
    depthStencilState.stencilTestEnable = VK_FALSE;
    depthStencilState.front = {};
    depthStencilState.back = {};

    VkPipelineColorBlendStateCreateInfo colorBlendState{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, nullptr };
    colorBlendState.logicOpEnable = VK_FALSE;
    colorBlendState.logicOp = VkLogicOp::VK_LOGIC_OP_COPY;
    colorBlendState.attachmentCount = materialCreateInfo.attachmentCount;
    colorBlendState.pAttachments = materialCreateInfo.pAttachments;
    colorBlendState.blendConstants[0] = 0.0f;
    colorBlendState.blendConstants[1] = 0.0f;
    colorBlendState.blendConstants[2] = 0.0f;
    colorBlendState.blendConstants[3] = 0.0f;

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo{ VkStructureType::VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, nullptr };
    pipelineLayoutCreateInfo.setLayoutCount = materialCreateInfo.setLayoutCount;
    pipelineLayoutCreateInfo.pSetLayouts = materialCreateInfo.pSetLayouts;
    pipelineLayoutCreateInfo.pushConstantRangeCount = 0;

    if (vkCreatePipelineLayout(m_vkGeneralResources->getDevice(), &pipelineLayoutCreateInfo, nullptr, &material.pipelineLayout) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create pipeline layout!");
    }

    VkGraphicsPipelineCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, nullptr };
    createInfo.stageCount = 2;
    createInfo.pStages = shaderStages;
    createInfo.pVertexInputState = &vertexInputState;
    createInfo.pInputAssemblyState = &inputAssamblyState;
    createInfo.pViewportState = &viewportState;
    createInfo.pRasterizationState = &rasteriaztionState;
    createInfo.pMultisampleState = &multisampleState;
    createInfo.pDepthStencilState = &depthStencilState;
    createInfo.pColorBlendState = &colorBlendState;
    createInfo.pDynamicState = nullptr;
    createInfo.layout = material.pipelineLayout;
    createInfo.renderPass = materialCreateInfo.renderPass;
    createInfo.subpass = materialCreateInfo.subpass;
    createInfo.basePipelineHandle = VK_NULL_HANDLE;
    createInfo.basePipelineIndex = -1;

    if (vkCreateGraphicsPipelines(m_vkGeneralResources->getDevice(), VK_NULL_HANDLE, 1, &createInfo, nullptr, &material.graphicsPipeline) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create graphics pipeline!");
    }
}

void Engine::destroyGraphicsPipeline(Material& material) 
{
    vkDestroyPipeline(m_vkGeneralResources->getDevice(), material.graphicsPipeline, nullptr);
    vkDestroyPipelineLayout(m_vkGeneralResources->getDevice(), material.pipelineLayout, nullptr);
}