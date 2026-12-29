#include <vulkan/vulkan.h>

#include <memory>
#include <new>

namespace {
VkResult try_graphics_queue(VkPhysicalDevice physical) noexcept {
    uint32_t count = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, nullptr);
    if (count == 0) {
        return VK_ERROR_FEATURE_NOT_PRESENT;
    }
    std::unique_ptr<VkQueueFamilyProperties[]> families(new (std::nothrow)
                                                            VkQueueFamilyProperties[count]);
    if (!families) {
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }
    vkGetPhysicalDeviceQueueFamilyProperties(physical, &count, families.get());

    for (uint32_t index = 0; index < count; ++index) {
        if (families[index].queueCount == 0 ||
            !(families[index].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
            continue;
        }
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo queue{};
        queue.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue.queueFamilyIndex = index;
        queue.queueCount = 1;
        queue.pQueuePriorities = &priority;

        VkDeviceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &queue;
        VkDevice device = VK_NULL_HANDLE;
        const auto result = vkCreateDevice(physical, &info, nullptr, &device);
        if (result == VK_SUCCESS) {
            vkDestroyDevice(device, nullptr);
        }
        return result;
    }
    return VK_ERROR_FEATURE_NOT_PRESENT;
}

VkResult find_graphics_device(VkInstance instance) noexcept {
    uint32_t count = 0;
    auto result = vkEnumeratePhysicalDevices(instance, &count, nullptr);
    if (result != VK_SUCCESS) {
        return result;
    }
    if (count == 0) {
        return VK_ERROR_INITIALIZATION_FAILED;
    }
    std::unique_ptr<VkPhysicalDevice[]> devices(new (std::nothrow) VkPhysicalDevice[count]);
    if (!devices) {
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }
    result = vkEnumeratePhysicalDevices(instance, &count, devices.get());
    if (result != VK_SUCCESS) {
        return result;
    }
    result = VK_ERROR_FEATURE_NOT_PRESENT;
    for (uint32_t index = 0; index < count; ++index) {
        const auto attempt = try_graphics_queue(devices[index]);
        if (attempt == VK_SUCCESS) {
            return VK_SUCCESS;
        }
        if (attempt != VK_ERROR_FEATURE_NOT_PRESENT) {
            result = attempt;
        }
    }
    return result;
}
} // namespace

int vulkan_probe() noexcept {
    VkApplicationInfo app{};
    app.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    app.apiVersion = VK_API_VERSION_1_0;
    VkInstanceCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    info.pApplicationInfo = &app;

    VkInstance instance = VK_NULL_HANDLE;
    const auto result = vkCreateInstance(&info, nullptr, &instance);
    if (result != VK_SUCCESS) {
        return result;
    }
    const auto status = find_graphics_device(instance);
    vkDestroyInstance(instance, nullptr);
    return status;
}
