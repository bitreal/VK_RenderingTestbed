#include "VkGeneralResources.h"

#include "Window.h"
#include "VkHelper.h"
#include "VkEnumsToString.h"

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include <iostream>
#include <algorithm>


static constexpr bool VALIDATION_LAYER = true;


static VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo, 
    const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pMessenger) 
{
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) 
    {
        return func(instance, pCreateInfo, pAllocator, pMessenger);
    }
    else 
    {
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }
}

static void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT messenger, const VkAllocationCallbacks* pAllocator) 
{
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr) 
    {
        func(instance, messenger, pAllocator);
    }
}

static VKAPI_ATTR VkBool32 VKAPI_CALL messengerCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageTypes,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) 
{
    std::cerr << "validation layer: " << pCallbackData->pMessage << "\n\n";
    return VK_FALSE;
}


static QueueFamilyIndices GetQueueFamilyIndices(const VkPhysicalDevice& physicalDevice, const VkSurfaceKHR& surface)
{
    QueueFamilyIndices indices;

    uint32_t queueFamilyCount;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies.data());
    for (uint32_t i = 0; i < queueFamilyCount; i++) 
    {
        const VkQueueFamilyProperties& queueFamily = queueFamilies[i];
        if (queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT) 
        {
            indices.graphicsFamily = i;
        }

        VkBool32 presentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &presentSupport);
        if (presentSupport) 
        {
            indices.presentFamily = i;
        }
    }

    return indices;
}


void logAvailableInstanceExtensions() 
{
    uint32_t extenstionCount = 0;
    vkEnumerateInstanceExtensionProperties(nullptr, &extenstionCount, nullptr);

    std::vector<VkExtensionProperties> extensions(extenstionCount);
    vkEnumerateInstanceExtensionProperties(nullptr, &extenstionCount, extensions.data());

    std::cout << "available isntance extensions:\n";

    for (const VkExtensionProperties& extension : extensions) 
    {
        std::cout << "\t" << extension.extensionName << "\n";
    }

    std::cout << "\n";
}

void logAvailableInstanceLayers() 
{
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, nullptr);

    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateInstanceLayerProperties(&layerCount, layers.data());

    std::cout << "available isntance layers:\n";

    for (const VkLayerProperties& layer : layers) 
    {
        std::cout << "\t" << layer.layerName << "\n";
    }

    std::cout << "\n";
}

void logAvailableMemTypes(VkPhysicalDevice physicalDevice)
{
    VkPhysicalDeviceMemoryProperties memProperties;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProperties);

    std::cout << "memory types:\n";

    for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
    {
        std::cout << "\t[" << i << "]: " << VkMemoryPropertyFlagsToStr(memProperties.memoryTypes[i].propertyFlags) << "\n";
    }

    std::cout << "\n";
}

void logAvailableQueues(VkPhysicalDevice physicalDevice)
{

    uint32_t queueFamilyCount;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilies.data());

    std::cout << "available queues:\n";

    for (uint32_t i = 0; i < queueFamilyCount; i++)
    {
        std::cout << "\t[" << i << "]: " << VkQueueFlagsToStr(queueFamilies[i].queueFlags) << "\n";
    }

    std::cout << "\n";
}

void logAvailableDeviceExtensions(VkPhysicalDevice physicalDevice) 
{
    uint32_t extenstionCount = 0;
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extenstionCount, nullptr);

    std::vector<VkExtensionProperties> extensions(extenstionCount);
    vkEnumerateDeviceExtensionProperties(physicalDevice, nullptr, &extenstionCount, extensions.data());

    std::cout << "available device extensions:\n";

    for (const VkExtensionProperties& extension : extensions) 
    {
        std::cout << "\t" << extension.extensionName << "\n";
    }

    std::cout << "\n";
}

void logAvailableDeviceLayers(VkPhysicalDevice physicalDevice) 
{
    uint32_t layerCount;
    vkEnumerateDeviceLayerProperties(physicalDevice, &layerCount, nullptr);

    std::vector<VkLayerProperties> layers(layerCount);
    vkEnumerateDeviceLayerProperties(physicalDevice, &layerCount, layers.data());

    std::cout << "available device layers:\n";

    for (const VkLayerProperties& layer : layers) 
    {
        std::cout << "\t" << layer.layerName << "\n";
    }

    std::cout << "\n";
}

void logSurfaceInfo(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface)
{
    std::cout << "surface info:\n";

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
    std::cout << "\t surfaceCapabilities:\n";
    std::cout << "\t\t minImageCount: " << surfaceCapabilities.minImageCount << "\n";
    std::cout << "\t\t maxImageCount: " << surfaceCapabilities.maxImageCount << "\n";
    std::cout << "\t\t surfaceCapabilities.currentExtent: " << surfaceCapabilities.currentExtent.width << " * " << surfaceCapabilities.currentExtent.height << "\n";
    std::cout << "\t\t surfaceCapabilities.minImageExtent: " << surfaceCapabilities.minImageExtent.width << " * " << surfaceCapabilities.minImageExtent.height << "\n";
    std::cout << "\t\t surfaceCapabilities.maxImageExtent: " << surfaceCapabilities.maxImageExtent.width << " * " << surfaceCapabilities.maxImageExtent.height << "\n";

    uint32_t surfaceForamtCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceForamtCount, nullptr);
    std::vector<VkSurfaceFormatKHR> surfaceForamts(surfaceForamtCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceForamtCount, surfaceForamts.data());
    std::cout << "\t surfaceForamts:\n";
    for (const VkSurfaceFormatKHR& format : surfaceForamts) 
    {
        std::cout << "\t\t format: " << VkFormatToStr(format.format) << "\t colorSpace: " << VkColorSpaceKHRToStr(format.colorSpace) << "\n";
    }

    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);
    std::vector<VkPresentModeKHR> presentModes(presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes.data());
    std::cout << "\t presentModes:\n";
    for (const VkPresentModeKHR& presentMode : presentModes) 
    {
        std::cout << "\t\t " << presentMode << "\n";
    }

    std::cout << "\n";
}


void VkGeneralResources::init(Window* window) 
{
    m_window = window;

    createInstance();
    if (VALIDATION_LAYER) 
    {
        setupDebugMessenger();
    }

    createSurface();

    pickPhysicalDevice();

    createLogicalDevice();

    createCommandPool();

    createSwapchain();
    createSwapchainImageViews();
}

void VkGeneralResources::release() 
{
    for (const VkImageView& imageView : m_swapchainImageViews) 
    {
        vkDestroyImageView(m_device, imageView, nullptr);
    }
    vkDestroySwapchainKHR(m_device, m_swapchain, nullptr);

    vkDestroyCommandPool(m_device, m_commandPool, nullptr);

    vkDestroyDevice(m_device, nullptr);

    vkDestroySurfaceKHR(m_instance, m_surface, nullptr);

    if (VALIDATION_LAYER) 
    {
        DestroyDebugUtilsMessengerEXT(m_instance, m_debugMessenger, nullptr);
    }

    vkDestroyInstance(m_instance, nullptr);

    m_window = nullptr;
}

void VkGeneralResources::initImGUI(VkRenderPass renderPass, uint32_t subpass) 
{
    ImGui::CreateContext();

    VkDescriptorPoolSize pool_sizes[] =
    {
        { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
    };

    VkDescriptorPoolCreateInfo pool_info = {};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pool_info.maxSets = 1000;
    pool_info.poolSizeCount = static_cast<uint32_t>(std::size(pool_sizes));
    pool_info.pPoolSizes = pool_sizes;

    if (vkCreateDescriptorPool(m_device, &pool_info, nullptr, &m_imgui_descriptorPool) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create DescriptorPool");
    }

    ImGui_ImplVulkan_InitInfo init_info = {};
    init_info.Instance = m_instance;
    init_info.PhysicalDevice = m_physicalDevice;
    init_info.Device = m_device;
    init_info.QueueFamily = m_queueFamilyIndices.graphicsFamily.value();
    init_info.Queue = m_graphicsQueue;
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = m_imgui_descriptorPool;
    init_info.Subpass = subpass;
    init_info.MinImageCount = 2;
    init_info.ImageCount = static_cast<int>(m_swapchainImages.size());
    init_info.MSAASamples = VK_SAMPLE_COUNT_1_BIT;  // <--- need argument?
    init_info.CheckVkResultFn = nullptr;
    init_info.Allocator = nullptr;

    ImGui_ImplVulkan_Init(&init_info, renderPass);

    VkCommandBuffer cmdBuffer = beginSingleTimeCommandsFunc(m_device, m_commandPool);
    ImGui_ImplVulkan_CreateFontsTexture(cmdBuffer);
    endSingleCommandBufferFunc(m_device, m_graphicsQueue, m_commandPool, cmdBuffer);
    ImGui_ImplVulkan_DestroyFontUploadObjects();

    ImGui_ImplGlfw_InitForVulkan(m_window->getGLFWwindowPtr(), true);
}

void VkGeneralResources::releaseImGUI() 
{
    if (ImGui::GetCurrentContext() != nullptr)
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui::DestroyContext();
    }

    vkDestroyDescriptorPool(m_device, m_imgui_descriptorPool, nullptr);
}

void VkGeneralResources::beginFrame_ImGUI() const
{
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void VkGeneralResources::endFrame_ImGUI(VkCommandBuffer cmdBuffer) const
{
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), cmdBuffer);
}

void VkGeneralResources::createInstance() 
{
    VkApplicationInfo appInfo{ VK_STRUCTURE_TYPE_APPLICATION_INFO , nullptr };
    appInfo.pApplicationName = "my app";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "br vk cpp engine";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_2;

    logAvailableInstanceExtensions();
    std::vector<const char*> extensions;
    if (VALIDATION_LAYER) 
    {
        extensions.push_back("VK_EXT_debug_utils");
    }
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    for (uint32_t i = 0; i < glfwExtensionCount; i++) 
    {
        extensions.push_back(glfwExtensions[i]);
    }

    logAvailableInstanceLayers();
    std::vector<const char*> instanceLayer;
    if (VALIDATION_LAYER) 
    {
        instanceLayer.push_back("VK_LAYER_KHRONOS_validation");
    }

    VkInstanceCreateInfo createInfo{ VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO , nullptr };
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();
    createInfo.enabledLayerCount = static_cast<uint32_t>(instanceLayer.size());
    createInfo.ppEnabledLayerNames = instanceLayer.data();

    if (vkCreateInstance(&createInfo, nullptr, &m_instance) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create instance");
    }
}

void VkGeneralResources::setupDebugMessenger() 
{
    VkDebugUtilsMessengerCreateInfoEXT createInfo{ VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT, nullptr };
    createInfo.messageSeverity = /*VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT |*/ VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
    createInfo.pfnUserCallback = messengerCallback;
    createInfo.pUserData = nullptr;

    if (CreateDebugUtilsMessengerEXT(m_instance, &createInfo, nullptr, &m_debugMessenger) != VK_SUCCESS) 
    {
        throw std::runtime_error("failed to set up debug messenger!");
    }
}

void VkGeneralResources::createSurface() 
{
    if (m_window->createWindowSurface(m_instance, &m_surface) != VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create window surface!");
    }
}

void VkGeneralResources::pickPhysicalDevice() 
{
    uint32_t deviceCount;
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, nullptr);

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(m_instance, &deviceCount, devices.data());

    std::cout << "physical devices:\n";
    for (uint32_t i = 0; i < deviceCount; i++) 
    {
        const VkPhysicalDevice& m_device = devices[i];

        VkPhysicalDeviceProperties deviceProperties;
        vkGetPhysicalDeviceProperties(m_device, &deviceProperties);

        VkPhysicalDeviceFeatures deviceFeatures;
        vkGetPhysicalDeviceFeatures(m_device, &deviceFeatures);

        std::cout << "\t" << "[" << i << "] " << deviceProperties.deviceName << "\n";
    }
    std::cout << "\n";

    if (deviceCount < 1) 
    {
        throw std::runtime_error("there is no physical device");
    }
    else if (deviceCount == 1) 
    {
        m_physicalDevice = devices[0];
        vkGetPhysicalDeviceProperties(m_physicalDevice, &m_deviceProperties);
    }
    else 
    {
        throw std::runtime_error("TODO: choose device");
    }
}

void VkGeneralResources::createLogicalDevice() 
{
    logAvailableMemTypes(m_physicalDevice);
    logAvailableQueues(m_physicalDevice);

    m_queueFamilyIndices = GetQueueFamilyIndices(m_physicalDevice, m_surface);

    VkDeviceQueueCreateInfo graphicsQueueCreateInfo{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr };
    graphicsQueueCreateInfo.queueFamilyIndex = m_queueFamilyIndices.graphicsFamily.value();
    graphicsQueueCreateInfo.queueCount = 1;
    float graphicsQueuePriority = 1.0f;
    graphicsQueueCreateInfo.pQueuePriorities = &graphicsQueuePriority;

    VkDeviceQueueCreateInfo presentQueueCreateInfo{ VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, nullptr };
    presentQueueCreateInfo.queueFamilyIndex = m_queueFamilyIndices.presentFamily.value();
    presentQueueCreateInfo.queueCount = 1;
    float presentQueuePriority = 1.0f;
    presentQueueCreateInfo.pQueuePriorities = &presentQueuePriority;

    std::vector<VkDeviceQueueCreateInfo> queueCreateInfos = { graphicsQueueCreateInfo, presentQueueCreateInfo };

    VkPhysicalDeviceFeatures deviceFeatures{};

    logAvailableDeviceExtensions(m_physicalDevice);
    std::vector<const char*> deviceExtensions{ VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    //deviceExtensions.push_back(VK_KHR_SHADER_DRAW_PARAMETERS_EXTENSION_NAME);   // to use gl_BaseInstance in a shader

    logAvailableDeviceLayers(m_physicalDevice);
    std::vector<const char*> deviceLayer;
    if (VALIDATION_LAYER) 
    {
        deviceLayer.push_back("VK_LAYER_KHRONOS_validation");
    }

    VkDeviceCreateInfo createInfo{ VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, nullptr };
    createInfo.pQueueCreateInfos = queueCreateInfos.data();
    createInfo.queueCreateInfoCount = static_cast<uint32_t>(queueCreateInfos.size());
    createInfo.pEnabledFeatures = &deviceFeatures;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    createInfo.ppEnabledExtensionNames = deviceExtensions.data();
    createInfo.enabledLayerCount = static_cast<uint32_t>(deviceLayer.size());
    createInfo.ppEnabledLayerNames = deviceLayer.data();
    if (vkCreateDevice(m_physicalDevice, &createInfo, nullptr, &m_device) != VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create logical device!");
    }

    vkGetDeviceQueue(m_device, m_queueFamilyIndices.graphicsFamily.value(), 0, &m_graphicsQueue);
    vkGetDeviceQueue(m_device, m_queueFamilyIndices.presentFamily.value(), 0, &m_presentQueue);
}

void VkGeneralResources::createCommandPool() 
{
    VkCommandPoolCreateInfo createInfo{ VkStructureType::VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, nullptr };
    createInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    createInfo.queueFamilyIndex = m_queueFamilyIndices.graphicsFamily.value();

    if (vkCreateCommandPool(m_device, &createInfo, nullptr, &m_commandPool) != VkResult::VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create command pool!");
    }
}

VkExtent2D VkGeneralResources::chooseSpawnExtend(const VkSurfaceCapabilitiesKHR& surfaceCapabilities) 
{
    if (surfaceCapabilities.currentExtent.width != 0xFFFFFFFF) 
    {
        return surfaceCapabilities.currentExtent;
    }

    int width;
    int height;
    m_window->getWindowSizeInPixels(&width, &height);

    VkExtent2D extend = { static_cast<uint32_t>(width), static_cast<uint32_t>(height) };

    extend.width = std::clamp(extend.width, surfaceCapabilities.minImageExtent.width, surfaceCapabilities.maxImageExtent.width);
    extend.height = std::clamp(extend.height, surfaceCapabilities.minImageExtent.height, surfaceCapabilities.maxImageExtent.height);

    return extend;
}

void VkGeneralResources::createSwapchain() 
{
    logSurfaceInfo(m_physicalDevice, m_surface);

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physicalDevice, m_surface, &surfaceCapabilities);

    VkSwapchainCreateInfoKHR createInfo{ VkStructureType::VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, nullptr };
    createInfo.surface = m_surface;
    createInfo.minImageCount = surfaceCapabilities.minImageCount + 1;
    VkFormat imageFormat = VkFormat::VK_FORMAT_B8G8R8A8_SRGB;
    createInfo.imageFormat = imageFormat;
    createInfo.imageColorSpace = VkColorSpaceKHR::VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    VkExtent2D imageExtent = chooseSpawnExtend(surfaceCapabilities);
    createInfo.imageExtent = imageExtent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    const QueueFamilyIndices& queueFamilyIndices = m_queueFamilyIndices;
    uint32_t queueFamilyIndicesArr[] = { queueFamilyIndices.graphicsFamily.value(), queueFamilyIndices.presentFamily.value() };
    if (queueFamilyIndices.graphicsFamily == queueFamilyIndices.presentFamily) 
    {
        createInfo.imageSharingMode = VkSharingMode::VK_SHARING_MODE_EXCLUSIVE;
        createInfo.queueFamilyIndexCount = 0;
        createInfo.pQueueFamilyIndices = nullptr;
    }
    else 
    {
        createInfo.imageSharingMode = VkSharingMode::VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndicesArr;
    }

    createInfo.preTransform = surfaceCapabilities.currentTransform;
    createInfo.compositeAlpha = VkCompositeAlphaFlagBitsKHR::VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = VkPresentModeKHR::VK_PRESENT_MODE_FIFO_KHR;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(m_device, &createInfo, nullptr, &m_swapchain) != VK_SUCCESS) 
    {
        throw std::runtime_error("failed to create swap chain!");
    }

    uint32_t swapchainImageCount;
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, nullptr);
    m_swapchainImages.resize(swapchainImageCount);
    vkGetSwapchainImagesKHR(m_device, m_swapchain, &swapchainImageCount, m_swapchainImages.data());

    m_swapchainImageFormat = imageFormat;
    m_swapchainExtent = imageExtent;
}

void VkGeneralResources::createSwapchainImageViews() 
{
    m_swapchainImageViews.resize(m_swapchainImages.size());

    for (size_t i = 0; i < m_swapchainImageViews.size(); i++) 
    {
        m_swapchainImageViews[i] = createImageView(m_device, m_swapchainImages[i], m_swapchainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT);
    }
}
