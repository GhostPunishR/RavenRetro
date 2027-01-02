// SPDX-License-Identifier: AGPL-3.0-only
#include "player.h"

#include <algorithm>
#include <new>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_android.h>

namespace corvusretro {
namespace {
constexpr auto source_format = VK_FORMAT_R8G8B8A8_UNORM;
constexpr VkImageSubresourceLayers layer{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
constexpr VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

template <class T> auto allocate(uint32_t count) noexcept {
    return std::unique_ptr<T[]>(count ? new (std::nothrow) T[count]{} : nullptr);
}

void transition(VkCommandBuffer cmd, VkImage image, VkImageLayout before, VkImageLayout after,
                VkAccessFlags src, VkAccessFlags dst) noexcept {
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = before;
    barrier.newLayout = after;
    barrier.srcAccessMask = src;
    barrier.dstAccessMask = dst;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = range;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0,
                         nullptr, 0, nullptr, 1, &barrier);
}
} // namespace

struct Video::Renderer {
    ANativeWindow* window{};
    VkInstance instance{};
    VkSurfaceKHR surface{};
    VkPhysicalDevice gpu{};
    VkDevice device{};
    VkQueue queue{};
    uint32_t family{};
    VkCommandPool pool{};
    VkCommandBuffer cmd{};
    VkFence complete{};
    VkSemaphore acquired{};

    VkExtent3D source{};
    VkBuffer upload{};
    VkDeviceMemory host_memory{};
    void* mapped{};
    VkImage texture{};
    VkDeviceMemory gpu_memory{};

    VkSwapchainKHR chain{};
    VkExtent2D extent{};
    uint32_t count{};
    std::unique_ptr<VkImage[]> images;
    std::unique_ptr<VkSemaphore[]> finished;
    bool resize{};

    ~Renderer() {
        if (device) {
            // Le pilote doit avoir fini de lire tous les objets avant leur libération.
            vkDeviceWaitIdle(device);
            destroy_chain();
            vkDestroyCommandPool(device, pool, nullptr);
            vkDestroySemaphore(device, acquired, nullptr);
            vkDestroyFence(device, complete, nullptr);
            if (mapped)
                vkUnmapMemory(device, host_memory);
            vkDestroyBuffer(device, upload, nullptr);
            vkDestroyImage(device, texture, nullptr);
            vkFreeMemory(device, host_memory, nullptr);
            vkFreeMemory(device, gpu_memory, nullptr);
            vkDestroyDevice(device, nullptr);
        }
        if (surface)
            vkDestroySurfaceKHR(instance, surface, nullptr);
        if (instance)
            vkDestroyInstance(instance, nullptr);
    }

    bool connect() {
        const char* extensions[] = {VK_KHR_SURFACE_EXTENSION_NAME,
                                    VK_KHR_ANDROID_SURFACE_EXTENSION_NAME};
        VkInstanceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        info.enabledExtensionCount = 2;
        info.ppEnabledExtensionNames = extensions;
        if (vkCreateInstance(&info, nullptr, &instance) != VK_SUCCESS)
            return false;
        VkAndroidSurfaceCreateInfoKHR android{};
        android.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
        android.window = window;
        if (vkCreateAndroidSurfaceKHR(instance, &android, nullptr, &surface) != VK_SUCCESS)
            return false;
        uint32_t n = 0;
        if (vkEnumeratePhysicalDevices(instance, &n, nullptr) != VK_SUCCESS)
            return false;
        auto devices = allocate<VkPhysicalDevice>(n);
        if (!devices || vkEnumeratePhysicalDevices(instance, &n, devices.get()) != VK_SUCCESS)
            return false;
        for (uint32_t i = 0; i < n; ++i) {
            gpu = devices[i];
            if (create_device())
                return true;
        }
        return false;
    }

    bool create_device() {
        VkFormatProperties format{};
        vkGetPhysicalDeviceFormatProperties(gpu, source_format, &format);
        if (!(format.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_SRC_BIT))
            return false;
        uint32_t n = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, nullptr);
        auto families = allocate<VkQueueFamilyProperties>(n);
        if (!families)
            return false;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu, &n, families.get());
        for (family = 0; family < n; ++family) {
            VkBool32 supported = VK_FALSE;
            if ((families[family].queueFlags & VK_QUEUE_GRAPHICS_BIT) &&
                vkGetPhysicalDeviceSurfaceSupportKHR(gpu, family, surface, &supported) ==
                    VK_SUCCESS &&
                supported)
                break;
        }
        if (family == n)
            return false;
        const float priority = 1.0f;
        VkDeviceQueueCreateInfo q{};
        q.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        q.queueFamilyIndex = family;
        q.queueCount = 1;
        q.pQueuePriorities = &priority;
        const char* extension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
        VkDeviceCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &q;
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &extension;
        if (vkCreateDevice(gpu, &info, nullptr, &device) != VK_SUCCESS)
            return false;
        vkGetDeviceQueue(device, family, 0, &queue);
        return true;
    }

    bool memory(const VkMemoryRequirements& requirements, VkMemoryPropertyFlags flags,
                VkDeviceMemory& result) {
        VkPhysicalDeviceMemoryProperties props{};
        vkGetPhysicalDeviceMemoryProperties(gpu, &props);
        for (uint32_t i = 0; i < props.memoryTypeCount; ++i) {
            if (!(requirements.memoryTypeBits & (1u << i)) ||
                (props.memoryTypes[i].propertyFlags & flags) != flags)
                continue;
            VkMemoryAllocateInfo info{};
            info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
            info.memoryTypeIndex = i;
            info.allocationSize = requirements.size;
            return vkAllocateMemory(device, &info, nullptr, &result) == VK_SUCCESS;
        }
        return false;
    }

    bool create_frame() {
        VkImageCreateInfo image{};
        image.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        image.imageType = VK_IMAGE_TYPE_2D;
        image.format = source_format;
        image.extent = source;
        image.mipLevels = image.arrayLayers = 1;
        image.samples = VK_SAMPLE_COUNT_1_BIT;
        image.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VkImageFormatProperties limit{};
        if (vkGetPhysicalDeviceImageFormatProperties(gpu, source_format, image.imageType,
                                                     image.tiling, image.usage, 0,
                                                     &limit) != VK_SUCCESS ||
            source.width > limit.maxExtent.width || source.height > limit.maxExtent.height)
            return false;
        if (vkCreateImage(device, &image, nullptr, &texture) != VK_SUCCESS)
            return false;
        VkMemoryRequirements requirements{};
        vkGetImageMemoryRequirements(device, texture, &requirements);
        if (!memory(requirements, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, gpu_memory) ||
            vkBindImageMemory(device, texture, gpu_memory, 0) != VK_SUCCESS)
            return false;
        VkBufferCreateInfo buffer{};
        buffer.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer.size = sizeof(uint32_t) * source.width * source.height;
        buffer.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        if (vkCreateBuffer(device, &buffer, nullptr, &upload) != VK_SUCCESS)
            return false;
        vkGetBufferMemoryRequirements(device, upload, &requirements);
        return memory(requirements,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                      host_memory) &&
               vkBindBufferMemory(device, upload, host_memory, 0) == VK_SUCCESS &&
               vkMapMemory(device, host_memory, 0, buffer.size, 0, &mapped) == VK_SUCCESS;
    }

    bool commands() {
        VkCommandPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool_info.queueFamilyIndex = family;
        pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        if (vkCreateCommandPool(device, &pool_info, nullptr, &pool) != VK_SUCCESS)
            return false;
        VkCommandBufferAllocateInfo alloc{};
        alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc.commandPool = pool;
        alloc.commandBufferCount = 1;
        VkFenceCreateInfo fence{};
        fence.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fence.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VkSemaphoreCreateInfo sem{};
        sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        return vkAllocateCommandBuffers(device, &alloc, &cmd) == VK_SUCCESS &&
               vkCreateFence(device, &fence, nullptr, &complete) == VK_SUCCESS &&
               vkCreateSemaphore(device, &sem, nullptr, &acquired) == VK_SUCCESS;
    }

    void destroy_chain() {
        if (finished) {
            for (uint32_t i = 0; i < count; ++i)
                vkDestroySemaphore(device, finished[i], nullptr);
            finished.reset();
        }
        vkDestroySwapchainKHR(device, chain, nullptr);
        chain = VK_NULL_HANDLE;
    }

    bool choose_format(VkSwapchainCreateInfoKHR& info) {
        uint32_t n = 0;
        if (vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, nullptr) != VK_SUCCESS)
            return false;
        auto formats = allocate<VkSurfaceFormatKHR>(n);
        if (!formats ||
            vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, formats.get()) != VK_SUCCESS)
            return false;
        for (uint32_t i = 0; i < n; ++i) {
            const auto candidate = formats[i];
            if (candidate.colorSpace != VK_COLOR_SPACE_SRGB_NONLINEAR_KHR ||
                (candidate.format != source_format && candidate.format != VK_FORMAT_B8G8R8A8_UNORM))
                continue;
            VkFormatProperties properties{};
            vkGetPhysicalDeviceFormatProperties(gpu, candidate.format, &properties);
            if (!(properties.optimalTilingFeatures & VK_FORMAT_FEATURE_BLIT_DST_BIT))
                continue;
            info.imageFormat = candidate.format;
            info.imageColorSpace = candidate.colorSpace;
            return true;
        }
        return false;
    }

    bool create_chain() {
        VkSurfaceCapabilitiesKHR caps{};
        if (vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &caps) != VK_SUCCESS ||
            !(caps.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT) ||
            !(caps.supportedTransforms & VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR))
            return false;
        // Android applique la rotation de l'écran. Compose dimensionne la surface au ratio du cœur.
        VkSwapchainCreateInfoKHR info{};
        info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        info.surface = surface;
        info.minImageCount = caps.minImageCount + 1;
        if (caps.maxImageCount)
            info.minImageCount = std::min(info.minImageCount, caps.maxImageCount);
        if (!choose_format(info))
            return false;
        extent = caps.currentExtent;
        if (extent.width == UINT32_MAX) {
            extent = {
                std::clamp(window_width, caps.minImageExtent.width, caps.maxImageExtent.width),
                std::clamp(window_height, caps.minImageExtent.height, caps.maxImageExtent.height)};
        }
        if (!extent.width || !extent.height || extent.width > INT32_MAX ||
            extent.height > INT32_MAX)
            return false;
        info.imageExtent = extent;
        info.imageArrayLayers = 1;
        info.imageUsage = VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        info.preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR;
        info.compositeAlpha = (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
                                  ? VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
                                  : VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
        if (!(caps.supportedCompositeAlpha & info.compositeAlpha))
            return false;
        info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        info.clipped = VK_TRUE;
        if (vkCreateSwapchainKHR(device, &info, nullptr, &chain) != VK_SUCCESS ||
            vkGetSwapchainImagesKHR(device, chain, &count, nullptr) != VK_SUCCESS)
            return false;
        images = allocate<VkImage>(count);
        finished = allocate<VkSemaphore>(count);
        if (!images || !finished ||
            vkGetSwapchainImagesKHR(device, chain, &count, images.get()) != VK_SUCCESS)
            return false;
        // La réacquisition de l'image garantit que la présentation a consommé son sémaphore.
        VkSemaphoreCreateInfo sem{};
        sem.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        for (uint32_t i = 0; i < count; ++i) {
            if (vkCreateSemaphore(device, &sem, nullptr, &finished[i]) != VK_SUCCESS)
                return false;
        }
        return true;
    }

    uint32_t window_width{}, window_height{};

    bool update_size() {
        const auto w = ANativeWindow_getWidth(window);
        const auto h = ANativeWindow_getHeight(window);
        if (w <= 0 || h <= 0)
            return false;
        if (!resize && chain && window_width == uint32_t(w) && window_height == uint32_t(h))
            return true;
        if (chain) {
            if (vkQueueWaitIdle(queue) != VK_SUCCESS)
                return false;
            destroy_chain();
        }
        window_width = w;
        window_height = h;
        resize = false;
        return create_chain();
    }

    bool record(VkImage target) {
        VkCommandBufferBeginInfo begin{};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        if (vkBeginCommandBuffer(cmd, &begin) != VK_SUCCESS)
            return false;
        constexpr auto dst = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        constexpr auto src = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        transition(cmd, texture, VK_IMAGE_LAYOUT_UNDEFINED, dst, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkBufferImageCopy copy{};
        copy.imageSubresource = layer;
        copy.imageExtent = source;
        vkCmdCopyBufferToImage(cmd, upload, texture, dst, 1, &copy);
        transition(cmd, texture, dst, src, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_ACCESS_TRANSFER_READ_BIT);
        transition(cmd, target, VK_IMAGE_LAYOUT_UNDEFINED, dst, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
        VkImageBlit blit{};
        blit.srcSubresource = blit.dstSubresource = layer;
        blit.srcOffsets[1] = {int32_t(source.width), int32_t(source.height), 1};
        blit.dstOffsets[1] = {int32_t(extent.width), int32_t(extent.height), 1};
        vkCmdBlitImage(cmd, texture, src, target, dst, 1, &blit, VK_FILTER_NEAREST);
        transition(cmd, target, dst, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_ACCESS_TRANSFER_WRITE_BIT,
                   0);
        return vkEndCommandBuffer(cmd) == VK_SUCCESS;
    }

    bool show(const uint32_t* argb) {
        // Un seul transfert en vol. Ne jamais ralentir l'horloge du cœur pour une trame perdue.
        const auto status = vkGetFenceStatus(device, complete);
        if (status == VK_NOT_READY)
            return true;
        if (status != VK_SUCCESS || !update_size())
            return false;
        uint32_t index = 0;
        const auto acquired_status =
            vkAcquireNextImageKHR(device, chain, 0, acquired, VK_NULL_HANDLE, &index);
        if (acquired_status == VK_NOT_READY || acquired_status == VK_TIMEOUT)
            return true;
        if (acquired_status == VK_ERROR_OUT_OF_DATE_KHR) {
            resize = true;
            return true;
        }
        if (acquired_status != VK_SUCCESS && acquired_status != VK_SUBOPTIMAL_KHR)
            return false;

        // ARM64 little endian. Un mot 0xAABBGGRR donne bien les quatre octets RGBA.
        auto* rgba = static_cast<uint32_t*>(mapped);
        const auto pixels = size_t(source.width) * source.height;
        for (size_t i = 0; i < pixels; ++i) {
            const auto p = argb[i];
            rgba[i] = (p & 0xff00ff00u) | ((p & 255) << 16) | ((p >> 16) & 255);
        }
        if (!record(images[index]) || vkResetFences(device, 1, &complete) != VK_SUCCESS)
            return false;
        const VkPipelineStageFlags stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
        VkSubmitInfo submit{};
        submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submit.waitSemaphoreCount = submit.signalSemaphoreCount = submit.commandBufferCount = 1;
        submit.pWaitSemaphores = &acquired;
        submit.pWaitDstStageMask = &stage;
        submit.pCommandBuffers = &cmd;
        submit.pSignalSemaphores = &finished[index];
        if (vkQueueSubmit(queue, 1, &submit, complete) != VK_SUCCESS)
            return false;
        VkPresentInfoKHR present{};
        present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present.waitSemaphoreCount = present.swapchainCount = 1;
        present.pWaitSemaphores = &finished[index];
        present.pSwapchains = &chain;
        present.pImageIndices = &index;
        const auto result = vkQueuePresentKHR(queue, &present);
        resize = result == VK_ERROR_OUT_OF_DATE_KHR;
        return result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR || resize;
    }
};

Video::Video() noexcept = default;
Video::~Video() = default;

bool Video::open(ANativeWindow* window, uint32_t width, uint32_t height) noexcept {
    renderer_.reset();
    if (!window || !width || !height || width > INT32_MAX || height > INT32_MAX ||
        width > SIZE_MAX / sizeof(uint32_t) / height)
        return false;
    std::unique_ptr<Renderer> r(new (std::nothrow) Renderer);
    if (!r)
        return false;
    r->window = window;
    r->source = {width, height, 1};
    if (!r->connect() || !r->create_frame() || !r->commands() || !r->update_size())
        return false;
    renderer_ = std::move(r);
    return true;
}

bool Video::present(const uint32_t* argb) noexcept {
    return renderer_ && argb && renderer_->show(argb);
}
} // namespace corvusretro
