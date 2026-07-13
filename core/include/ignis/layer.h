#pragma once
#include <vulkan/vulkan.h>

namespace ignis {

// Vulkan explicit layer entry points — dispatched by the Vulkan loader.
VkResult VKAPI_CALL ignis_CreateInstance(
    const VkInstanceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkInstance* pInstance);

void VKAPI_CALL ignis_DestroyInstance(
    VkInstance instance,
    const VkAllocationCallbacks* pAllocator);

VkResult VKAPI_CALL ignis_CreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDevice* pDevice);

void VKAPI_CALL ignis_DestroyDevice(
    VkDevice device,
    const VkAllocationCallbacks* pAllocator);

PFN_vkVoidFunction VKAPI_CALL ignis_GetInstanceProcAddr(
    VkInstance instance, const char* pName);

PFN_vkVoidFunction VKAPI_CALL ignis_GetDeviceProcAddr(
    VkDevice device, const char* pName);

} // namespace ignis
