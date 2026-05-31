#include "VkEnumsToString.h"

#define CASE_RETURN(ENM_TYPE, ENM_VALUE) case ENM_TYPE::ENM_VALUE: return #ENM_VALUE;

#define IF_BIT_ADD(VAL, ENM_TYPE, ENM_VALUE, STR) if (VAL & ENM_TYPE::ENM_VALUE) { STR += #ENM_VALUE; STR += " "; }


std::string VkColorSpaceKHRToStr(VkColorSpaceKHR colorSpace)
{
    switch (colorSpace)
    {
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_DISPLAY_P3_NONLINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_EXTENDED_SRGB_LINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_DISPLAY_P3_LINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_DCI_P3_NONLINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_BT709_LINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_BT709_NONLINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_BT2020_LINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_HDR10_ST2084_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_DOLBYVISION_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_HDR10_HLG_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_ADOBERGB_LINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_ADOBERGB_NONLINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_PASS_THROUGH_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_EXTENDED_SRGB_NONLINEAR_EXT)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_DISPLAY_NATIVE_AMD)
    CASE_RETURN(VkColorSpaceKHR, VK_COLOR_SPACE_MAX_ENUM_KHR)
    default:
        return "unknown VkColorSpaceKHR";
    }
}

std::string VkFormatToStr(VkFormat format)
{
    switch (format)
    {
    CASE_RETURN(VkFormat, VK_FORMAT_B8G8R8A8_UNORM)
    CASE_RETURN(VkFormat, VK_FORMAT_B8G8R8A8_SRGB)
    CASE_RETURN(VkFormat, VK_FORMAT_A2B10G10R10_UNORM_PACK32)
    default:
        return "unknown VkFormat";
    }
}

std::string VkMemoryPropertyFlagsToStr(VkMemoryPropertyFlags memProp)
{
    std::string str;

    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_HOST_CACHED_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_PROTECTED_BIT, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_DEVICE_COHERENT_BIT_AMD, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_DEVICE_UNCACHED_BIT_AMD, str)
    IF_BIT_ADD(memProp, VkMemoryPropertyFlagBits, VK_MEMORY_PROPERTY_RDMA_CAPABLE_BIT_NV, str)

    return str;
}

std::string VkQueueFlagsToStr(VkQueueFlags queueFlags)
{
    std::string str;

    IF_BIT_ADD(queueFlags, VkQueueFlagBits, VK_QUEUE_GRAPHICS_BIT, str)
    IF_BIT_ADD(queueFlags, VkQueueFlagBits, VK_QUEUE_COMPUTE_BIT, str)
    IF_BIT_ADD(queueFlags, VkQueueFlagBits, VK_QUEUE_TRANSFER_BIT, str)
    IF_BIT_ADD(queueFlags, VkQueueFlagBits, VK_QUEUE_SPARSE_BINDING_BIT, str)
    IF_BIT_ADD(queueFlags, VkQueueFlagBits, VK_QUEUE_PROTECTED_BIT, str)

    return str;
}
