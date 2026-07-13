#include "ignis/layer.h"
#include <vulkan/vk_layer.h>
#include <spdlog/spdlog.h>

namespace ignis {

VkResult VKAPI_CALL ignis_CreateInstance(
    const VkInstanceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkInstance* pInstance)
{
    spdlog::info("[IGNIS] CreateInstance");
    // TODO: chain to next layer
    return VK_SUCCESS;
}

void VKAPI_CALL ignis_DestroyInstance(
    VkInstance instance,
    const VkAllocationCallbacks* pAllocator)
{
    spdlog::info("[IGNIS] DestroyInstance");
}

VkResult VKAPI_CALL ignis_CreateDevice(
    VkPhysicalDevice physicalDevice,
    const VkDeviceCreateInfo* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDevice* pDevice)
{
    spdlog::info("[IGNIS] CreateDevice");
    // TODO: chain to next layer
    return VK_SUCCESS;
}

void VKAPI_CALL ignis_DestroyDevice(
    VkDevice device,
    const VkAllocationCallbacks* pAllocator)
{
    spdlog::info("[IGNIS] DestroyDevice");
}

PFN_vkVoidFunction VKAPI_CALL ignis_GetInstanceProcAddr(
    VkInstance instance, const char* pName)
{
    if (strcmp(pName, "vkCreateInstance")  == 0) return reinterpret_cast<PFN_vkVoidFunction>(ignis_CreateInstance);
    if (strcmp(pName, "vkDestroyInstance") == 0) return reinterpret_cast<PFN_vkVoidFunction>(ignis_DestroyInstance);
    if (strcmp(pName, "vkCreateDevice")    == 0) return reinterpret_cast<PFN_vkVoidFunction>(ignis_CreateDevice);
    if (strcmp(pName, "vkDestroyDevice")   == 0) return reinterpret_cast<PFN_vkVoidFunction>(ignis_DestroyDevice);
    return nullptr;
}

PFN_vkVoidFunction VKAPI_CALL ignis_GetDeviceProcAddr(
    VkDevice device, const char* pName)
{
    return ignis_GetInstanceProcAddr(VK_NULL_HANDLE, pName);
}

} // namespace ignis

// C-linkage exports required by the Vulkan loader
extern "C" {

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetInstanceProcAddr(
    VkInstance instance, const char* pName)
{
    return ignis::ignis_GetInstanceProcAddr(instance, pName);
}

VKAPI_ATTR PFN_vkVoidFunction VKAPI_CALL vkGetDeviceProcAddr(
    VkDevice device, const char* pName)
{
    return ignis::ignis_GetDeviceProcAddr(device, pName);
}

} // extern "C"
