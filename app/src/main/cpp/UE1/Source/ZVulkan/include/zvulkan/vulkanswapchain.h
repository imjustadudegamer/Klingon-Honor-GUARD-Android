#pragma once

#include "vulkandevice.h"
#include "vulkanobjects.h"
#include <atomic>

class VulkanSemaphore;
class VulkanFence;

class VulkanSurfaceCapabilities
{
public:
	VkSurfaceCapabilitiesKHR Capabilites = { };
#ifdef WIN32
	VkSurfaceCapabilitiesFullScreenExclusiveEXT FullScreenExclusive = { VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_FULL_SCREEN_EXCLUSIVE_EXT };
#else
	struct { void* pNext = nullptr; VkBool32 fullScreenExclusiveSupported = 0; } FullScreenExclusive;
#endif
	std::vector<VkPresentModeKHR> PresentModes;
	std::vector<VkSurfaceFormatKHR> Formats;
};

class VulkanSwapChain
{
public:
	VulkanSwapChain(VulkanDevice* device);
	~VulkanSwapChain();

	void Create(int width, int height, int imageCount, bool vsync, bool hdr, bool exclusivefullscreen);
	// Tear the current swapchain (and its image views/images) down without creating a new one.
	// Needed when the surface itself is being replaced: an oldSwapchain built on a previous
	// VkSurface cannot transfer the native window, and passing it makes vkCreateSwapchainKHR
	// fail with VK_ERROR_NATIVE_WINDOW_IN_USE_KHR (the Android suspend/resume crash).
	void Destroy();
	bool Lost() const { return lost.load( std::memory_order_acquire ); }

	int Width() const { return actualExtent.width; }
	int Height() const { return actualExtent.height; }
	VkSurfaceFormatKHR Format() const { return format; }
	VkPresentModeKHR PresentMode() const { return presentMode; }
	// Advisory only: the Android WSI surface query routinely omits IMMEDIATE
	// while vkCreateSwapchainKHR still honours it (the compositor does the
	// pacing). The production path never gates on this; see ForcedImmediate.
	bool ImmediateSupported() const { return immediateSupported; }
	// True when IMMEDIATE was requested regardless of the surface query (the
	// only Android non-vsync path) and the driver accepted it.
	bool ForcedImmediate() const { return forcedImmediate; }
	// VkResult of the last vkCreateSwapchainKHR (VK_SUCCESS = 0).
	int CreateResult() const { return createResult; }

	int ImageCount() const { return (int)images.size(); }
	VulkanImage* GetImage(int index) { return (index >= 0 && index < (int)images.size()) ? images[index].get() : nullptr; }
	VulkanImageView* GetImageView(int index) { return (index >= 0 && index < (int)views.size()) ? views[index].get() : nullptr; }

	int AcquireImage(VulkanSemaphore* semaphore = nullptr, VulkanFence* fence = nullptr);
	void QueuePresent(int imageIndex, VulkanSemaphore* semaphore = nullptr);

private:
	void SelectFormat(const VulkanSurfaceCapabilities& caps, bool hdr);

	bool CreateSwapchain(int width, int height, int imageCount, bool vsync, bool hdr, bool exclusivefullscreen);

	VulkanSurfaceCapabilities GetSurfaceCapabilities(bool exclusivefullscreen);

	VulkanDevice* device = nullptr;
	// Present runs on the submit thread, so this flag is cross-thread.
	std::atomic<bool> lost { true };

	VkExtent2D actualExtent = {};
	VkSwapchainKHR swapchain = VK_NULL_HANDLE;
	VkSurfaceFormatKHR format = {};
	VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
	bool immediateSupported = false;
	bool forcedImmediate = false;
	int createResult = (int)VK_SUCCESS;
	std::vector<std::unique_ptr<VulkanImage>> images;
	std::vector<std::unique_ptr<VulkanImageView>> views;

	VulkanSwapChain(const VulkanSwapChain&) = delete;
	VulkanSwapChain& operator=(const VulkanSwapChain&) = delete;
};
