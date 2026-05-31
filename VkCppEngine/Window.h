#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

/// <summary>
/// an abstraction of window system and input system
/// </summary>
class Window
{
public:

    // init release

    void init() 
    {
        glfwInit();
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        m_window = glfwCreateWindow(1067, 600, "Vulkan window", nullptr, nullptr);
        glfwSetWindowUserPointer(m_window, this);
    }

    void release() 
    {
        glfwDestroyWindow(m_window);
        glfwTerminate();
    }

    // VK init

    const char** getRequiredInstanceExtensions(uint32_t* extensionCount) const 
    {
        return glfwGetRequiredInstanceExtensions(extensionCount);
    }

    VkResult createWindowSurface(VkInstance m_instance, VkSurfaceKHR* surface) const 
    {
        return glfwCreateWindowSurface(m_instance, m_window, nullptr, surface);
    }

    void getWindowSizeInPixels(int* width, int* height) const 
    {
        glfwGetFramebufferSize(m_window, width, height);
    }

    // ImGUI init

    GLFWwindow* getGLFWwindowPtr() const 
    {
        return m_window;
    }

    // input

    void pollEvents() const
    {
        glfwPollEvents();
    }

    bool windowShouldClose() const 
    {
        return glfwWindowShouldClose(m_window);
    }

    void getCursorPos(double* posX, double* posY) const 
    {
        glfwGetCursorPos(m_window, posX, posY);
    }

    void showCursor() const 
    {
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    }

    void hideAndGrabCursor() const 
    {
        glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }

    bool isCursorDisaplyed() const 
    {
        return glfwGetInputMode(m_window, GLFW_CURSOR) == GLFW_CURSOR_NORMAL;
    }

    bool isKeyPressed(int key) const 
    {
        return glfwGetKey(m_window, key) == GLFW_PRESS;
    }

private:
    GLFWwindow* m_window;
};

