#pragma once

#include <vulkan/vulkan.h>

#include <string>


std::string VkColorSpaceKHRToStr(VkColorSpaceKHR colorSpace);
std::string VkFormatToStr(VkFormat format);
std::string VkMemoryPropertyFlagsToStr(VkMemoryPropertyFlags memProp);
std::string VkQueueFlagsToStr(VkQueueFlags queueFlags);
