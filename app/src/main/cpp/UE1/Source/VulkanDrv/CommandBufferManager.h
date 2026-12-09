#pragma once

#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <exception>
#include <mutex>
#include <thread>

#if defined(__linux__) || defined(__ANDROID__)
#include <pthread.h>
#endif

// 1 = the frame-end queue submit + present run on a dedicated submit thread;
// 0 = submit/present on the caller. With the full render thread enabled the
// render thread is already the caller, so a second submit thread would only add
// wakes; the backend thread remains an A/B build for KHG_RENDER_THREAD=0.
#ifndef KHG_VK_SUBMIT_THREAD
#if KHG_RENDER_THREAD
#define KHG_VK_SUBMIT_THREAD 0
#else
#define KHG_VK_SUBMIT_THREAD 1
#endif
#endif

class UVulkanRenderDevice;

class CommandBufferManager
{
public:
	CommandBufferManager(UVulkanRenderDevice* renderer);
	~CommandBufferManager();

	void BeginFrame();
	void WaitForTransfer();
	void SubmitCommands(bool present, int presentWidth, int presentHeight, bool presentFullscreen);
	VulkanCommandBuffer* GetTransferCommands();
	VulkanCommandBuffer* GetDrawCommands();
	void DeleteFrameObjects();

	// Stop and join the submit thread; idempotent. Safe while the device is
	// still alive (ShutdownVulkan calls it before vkDeviceWaitIdle).
	void Shutdown();

	// Wait until every queued submit/present has been issued. Used only before
	// swapchain recreation and synchronous flushes, never per frame.
	void WaitForSubmissions();

	struct DeleteList
	{
		// These lists are cleared and refilled every frame; reserve a small
		// steady-state capacity once instead of faulting pages on first use.
		DeleteList()
		{
			images.reserve( 16 );
			imageViews.reserve( 16 );
			buffers.reserve( 16 );
			descriptors.reserve( 16 );
		}
		std::vector<std::unique_ptr<VulkanImage>> images;
		std::vector<std::unique_ptr<VulkanImageView>> imageViews;
		std::vector<std::unique_ptr<VulkanBuffer>> buffers;
		std::vector<std::unique_ptr<VulkanDescriptorSet>> descriptors;

		// Reuse the per-frame delete list storage instead of allocating a new
		// one every frame; the lists are empty at BeginFrame because the GPU is
		// done with that frame index.
		void clear()
		{
			images.clear();
			imageViews.clear();
			buffers.clear();
			descriptors.clear();
		}
	};
	std::array<std::unique_ptr<DeleteList>, MAX_FRAMES_IN_FLIGHT> FrameDeleteLists;
	DeleteList* GetCurrentDeleteList() { return FrameDeleteLists[CurrentFrameIndex].get(); }

	std::shared_ptr<VulkanSwapChain> SwapChain;
	int PresentImageIndex = -1;
	BITFIELD UsingVsync = 0;
	BITFIELD UsingHdr = 0;

private:
	UVulkanRenderDevice* renderer = nullptr;

	std::array<std::unique_ptr<VulkanSemaphore>, MAX_FRAMES_IN_FLIGHT> ImageAvailableSemaphores;
	std::array<std::unique_ptr<VulkanSemaphore>, MAX_FRAMES_IN_FLIGHT> RenderFinishedSemaphores;
	std::array<std::unique_ptr<VulkanSemaphore>, MAX_FRAMES_IN_FLIGHT> DrawFinishedSemaphores;
	std::array<std::unique_ptr<VulkanSemaphore>, MAX_FRAMES_IN_FLIGHT> TransferSemaphores;
	std::array<std::unique_ptr<VulkanFence>, MAX_FRAMES_IN_FLIGHT> RenderFinishedFences;
	std::unique_ptr<VulkanCommandPool> CommandPool;
	std::array<std::unique_ptr<VulkanCommandBuffer>, MAX_FRAMES_IN_FLIGHT> DrawCommandsArray;
	std::array<std::unique_ptr<VulkanCommandBuffer>, MAX_FRAMES_IN_FLIGHT> TransferCommandsArray;

	bool FrameBegun = false;
	bool IsFirstFrame = true;
	std::array<bool, MAX_FRAMES_IN_FLIGHT> DrawCommandsBegun = {};
	std::array<bool, MAX_FRAMES_IN_FLIGHT> TransferCommandsBegun = {};

	// vkAcquireNextImageKHR and vkQueuePresentKHR are both host-accesses to the
	// same swapchain and must be externally synchronized. In steady state the
	// present for the previous frame is long finished when the next acquire
	// runs, so this is uncontended; it only serializes a genuinely overlapped
	// present/acquire. Present even when the submit thread is compiled out.
	std::mutex						SwapchainMutex;

#if KHG_VK_SUBMIT_THREAD
	struct FAsyncSubmit
	{
		VulkanDevice*		Device = nullptr;
		VulkanCommandBuffer* DrawCommands = nullptr;
		VulkanCommandBuffer* TransferCommands = nullptr;
		VulkanSemaphore*	ImageAvailable = nullptr;
		VulkanSemaphore*	RenderFinished = nullptr;
		VulkanSemaphore*	TransferSemaphore = nullptr;
		VulkanSemaphore*	DrawFinished = nullptr;
		VulkanSemaphore*	DrawFinishedPrev = nullptr;
		VulkanFence*		RenderFinishedFence = nullptr;
		VulkanSwapChain*	SwapChain = nullptr;
		int					PresentImageIndex = -1;
		int					FrameIndex = 0;
		bool				DidTransfer = false;
		bool				WaitPrevDraw = false;
		bool				TransferWaitPrev = false;
		bool				WaitTransfer = false;
		bool				WaitImage = false;
		bool				SignalRenderFinished = false;
		bool				Present = false;
	};

	void SubmitThreadMain();
	void EnqueueSubmit( const FAsyncSubmit& Req );
	void WaitPresentPending( int FrameIndex );
	void DrainSubmissions();

	bool							SubmitThreadEnabled = false;
#if defined(__linux__) || defined(__ANDROID__)
	pthread_t						SubmitThread = 0;
	bool							SubmitThreadValid = false;
	static void*					SubmitThreadEntry( void* Arg );
#else
	std::thread						SubmitThread;
#endif
	std::mutex						SubmitMutex;
	std::condition_variable			SubmitCv;
	std::condition_variable			SubmitDoneCv;
	// Fixed ring: no per-frame deque node allocation. The per-frame present
	// handshake keeps at most MAX_FRAMES_IN_FLIGHT entries live.
	static const int				SubmitQueueCapacity = 8;
	std::array<FAsyncSubmit, SubmitQueueCapacity> SubmitQueue;
	int								SubmitHead = 0;
	int								SubmitCount = 0;
	int								SubmitsInFlight = 0;
	bool							SubmitStop = false;
	std::exception_ptr				SubmitError;
	std::array<std::atomic<bool>, MAX_FRAMES_IN_FLIGHT> PresentPending = {};
#endif
};
