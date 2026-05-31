#pragma once

#include <vulkan/vulkan.h>

#include <optional>
#include <vector>


struct QueueFamilyIndices
{
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;
};


class Window;


class VkGeneralResources
{

public:
    void init(Window* window);
    void release();

    void initImGUI(VkRenderPass renderPass, uint32_t subpass);
    void releaseImGUI();

    void beginFrame_ImGUI() const;
    void endFrame_ImGUI(VkCommandBuffer cmdBuffer) const;

    const VkInstance& getVkInstance() const { return m_instance; }

    const VkPhysicalDevice& getPhyscialDevice() const { return m_physicalDevice; }

    const VkQueue& getGraphicsQueue() const { return m_graphicsQueue; }
    const VkQueue& getPresentQueue() const { return m_presentQueue; }
    const QueueFamilyIndices& getQueueFamilyIndices() const { return m_queueFamilyIndices; }

    const VkDevice& getDevice() const { return m_device; }

    const VkCommandPool& getCommandPool() const { return m_commandPool; }

    const VkSwapchainKHR& getSwapchain() const { return m_swapchain; }
    const std::vector<VkImage>& getSwapchainImages() const { return m_swapchainImages; }
    const VkFormat getSwapchainImageFormat() const { return m_swapchainImageFormat; }
    const VkExtent2D getSwapchainExtent() const { return m_swapchainExtent; }
    const std::vector<VkImageView>& getSwapchainImageViews() const { return m_swapchainImageViews; }

private:

    Window* m_window;

    VkInstance m_instance;
    VkDebugUtilsMessengerEXT m_debugMessenger;
    VkPhysicalDeviceProperties m_deviceProperties;

    VkSurfaceKHR m_surface;

    VkPhysicalDevice m_physicalDevice;

    QueueFamilyIndices m_queueFamilyIndices;

    VkQueue m_graphicsQueue;
    VkQueue m_presentQueue;

    VkDevice m_device;

    VkCommandPool m_commandPool;

    VkSwapchainKHR m_swapchain;
    std::vector<VkImage> m_swapchainImages;
    VkFormat m_swapchainImageFormat;
    VkExtent2D m_swapchainExtent;
    std::vector<VkImageView> m_swapchainImageViews;

    VkDescriptorPool m_imgui_descriptorPool;

    void createInstance();
    void setupDebugMessenger();
    void createSurface();
    void pickPhysicalDevice();
    void createLogicalDevice();
    void createCommandPool();
    VkExtent2D chooseSpawnExtend(const VkSurfaceCapabilitiesKHR& surfaceCapabilities);
    void createSwapchain();
    void createSwapchainImageViews();
};

