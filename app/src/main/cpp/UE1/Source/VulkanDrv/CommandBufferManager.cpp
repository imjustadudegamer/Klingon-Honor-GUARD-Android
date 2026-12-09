
#include "Precomp.h"
#include "UnJobs.h"
#include "CommandBufferManager.h"
#include "UVulkanRenderDevice.h"

// 1 = clear and reuse each frame's DeleteList storage; 0 = the original
// per-frame std::make_unique replacement (fallback).
#ifndef KHG_VK_REUSE_DELETELISTS
#define KHG_VK_REUSE_DELETELISTS 1
#endif

CommandBufferManager::CommandBufferManager(UVulkanRenderDevice* renderer) : renderer(renderer)
{
	SwapChain = VulkanSwapChainBuilder()
		.Create(renderer->Device.get());

	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
		ImageAvailableSemaphores[i] = SemaphoreBuilder()
			.DebugName("ImageAvailableSemaphore")
			.Create(renderer->Device.get());

		RenderFinishedSemaphores[i] = SemaphoreBuilder()
			.DebugName("RenderFinishedSemaphore")
			.Create(renderer->Device.get());

		DrawFinishedSemaphores[i] = SemaphoreBuilder()
			.DebugName("DrawFinishedSemaphores")
			.Create(renderer->Device.get());

		TransferSemaphores[i] = SemaphoreBuilder()
			.DebugName("TransferSemaphore")
			.Create(renderer->Device.get());

		RenderFinishedFences[i] = FenceBuilder()
			.DebugName("RenderFinishedFence")
			.Flags(VK_FENCE_CREATE_SIGNALED_BIT)
			.Create(renderer->Device.get());

		FrameDeleteLists[i] = std::make_unique<DeleteList>();
	}

	// [KHG/Adreno] Per-frame buffers are re-recorded via begin() (implicit reset), needing the pool's RESET_COMMAND_BUFFER_BIT (set by ZVulkan's VulkanCommandPool ctor) or Adreno faults.
	CommandPool = CommandPoolBuilder()
		.QueueFamily(renderer->Device.get()->GraphicsFamily)
		.DebugName("CommandPool")
		.Create(renderer->Device.get());

#if KHG_VK_SUBMIT_THREAD
	SubmitThreadEnabled = true;
	for( int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++ )
		PresentPending[i].store( false, std::memory_order_relaxed );
	if( SubmitThreadEnabled )
	{
#if defined(__linux__) || defined(__ANDROID__)
		pthread_attr_t Attr;
		pthread_attr_init( &Attr );
		pthread_attr_setstacksize( &Attr, 512 * 1024 );
		int Rc = pthread_create( &SubmitThread, &Attr, &CommandBufferManager::SubmitThreadEntry, this );
		pthread_attr_destroy( &Attr );
		if( Rc == 0 )
		{
			SubmitThreadValid = true;
			pthread_setname_np( SubmitThread, "KHGSubmit" );
		}
		else
		{
			SubmitThreadEnabled = false;
		}
#else
		try
		{
			SubmitThread = std::thread( &CommandBufferManager::SubmitThreadMain, this );
		}
		catch( ... )
		{
			SubmitThreadEnabled = false;
		}
#endif
	}
#endif
}

CommandBufferManager::~CommandBufferManager()
{
	Shutdown();
	DeleteFrameObjects();
}

void CommandBufferManager::Shutdown()
{
#if KHG_VK_SUBMIT_THREAD
	{
		std::lock_guard<std::mutex> Lock( SubmitMutex );
		SubmitStop = true;
	}
	SubmitCv.notify_all();
#if defined(__linux__) || defined(__ANDROID__)
	if( SubmitThreadValid )
	{
		pthread_join( SubmitThread, nullptr );
		SubmitThreadValid = false;
	}
#else
	if( SubmitThread.joinable() )
		SubmitThread.join();
#endif
	SubmitThreadEnabled = false;
	SubmitHead = 0;
	SubmitCount = 0;
	SubmitsInFlight = 0;
	for( int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++ )
		PresentPending[i].store( false, std::memory_order_release );
#endif
}

void CommandBufferManager::WaitForSubmissions()
{
#if KHG_VK_SUBMIT_THREAD
	DrainSubmissions();
#endif
}

#if KHG_VK_SUBMIT_THREAD
#if defined(__linux__) || defined(__ANDROID__)
void* CommandBufferManager::SubmitThreadEntry( void* Arg )
{
	((CommandBufferManager*)Arg)->SubmitThreadMain();
	return nullptr;
}
#endif

void CommandBufferManager::SubmitThreadMain()
{
	for( ;; )
	{
		FAsyncSubmit Req;
		{
			std::unique_lock<std::mutex> Lock( SubmitMutex );
			SubmitCv.wait( Lock, [&] { return SubmitStop || SubmitCount > 0; } );
			if( SubmitCount == 0 )
			{
				if( SubmitStop )
					return;
				continue;
			}
			Req = SubmitQueue[SubmitHead];
			SubmitHead = ( SubmitHead + 1 ) % SubmitQueueCapacity;
			SubmitCount--;
		}

		try
		{
			// Transfer first: it may signal TransferSemaphore that the draw
			// submit waits on, and it may wait the previous draw-finished
			// signal. All queue access is on this one thread.
			if( Req.TransferCommands )
			{
				QueueSubmit Transfer;
				Transfer.AddCommandBuffer( Req.TransferCommands );
				Transfer.AddSignal( Req.TransferSemaphore );
				if( Req.TransferWaitPrev )
					Transfer.AddWait( VK_PIPELINE_STAGE_TRANSFER_BIT, Req.DrawFinishedPrev );
				Transfer.Execute( Req.Device, Req.Device->GraphicsQueue );
			}

			QueueSubmit Submit;
			if( Req.DrawCommands )
				Submit.AddCommandBuffer( Req.DrawCommands );
			if( Req.WaitTransfer )
				Submit.AddWait( VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, Req.TransferSemaphore );
			if( Req.WaitPrevDraw )
				Submit.AddWait( VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, Req.DrawFinishedPrev );
			if( Req.WaitImage )
				Submit.AddWait( VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, Req.ImageAvailable );
			if( Req.SignalRenderFinished )
				Submit.AddSignal( Req.RenderFinished );
			Submit.AddSignal( Req.DrawFinished );
			Submit.Execute( Req.Device, Req.Device->GraphicsQueue, Req.RenderFinishedFence );

			if( Req.Present && Req.SwapChain && Req.PresentImageIndex != -1 )
			{
				std::lock_guard<std::mutex> Lock( SwapchainMutex );
				const unsigned long long PresentStart = KhgMonoUsec();
				Req.SwapChain->QueuePresent( Req.PresentImageIndex, Req.RenderFinished );
				KhgPublishPresentBlockUsec( 0, KhgMonoUsec() - PresentStart );
			}
		}
		catch( ... )
		{
			std::lock_guard<std::mutex> Lock( SubmitMutex );
			if( !SubmitError )
				SubmitError = std::current_exception();
		}

		PresentPending[Req.FrameIndex].store( false, std::memory_order_release );
		{
			std::lock_guard<std::mutex> Lock( SubmitMutex );
			SubmitsInFlight--;
		}
		SubmitDoneCv.notify_all();
	}
}

void CommandBufferManager::EnqueueSubmit( const FAsyncSubmit& Req )
{
	{
		std::unique_lock<std::mutex> Lock( SubmitMutex );
		if( SubmitError )
			std::rethrow_exception( SubmitError );
		SubmitDoneCv.wait( Lock, [&] { return SubmitCount < SubmitQueueCapacity || SubmitError; } );
		if( SubmitError )
			std::rethrow_exception( SubmitError );
		PresentPending[Req.FrameIndex].store( true, std::memory_order_release );
		SubmitQueue[( SubmitHead + SubmitCount ) % SubmitQueueCapacity] = Req;
		SubmitCount++;
		SubmitsInFlight++;
	}
	SubmitCv.notify_one();
}

void CommandBufferManager::WaitPresentPending( int FrameIndex )
{
	std::unique_lock<std::mutex> Lock( SubmitMutex );
	if( SubmitError )
		std::rethrow_exception( SubmitError );
	SubmitDoneCv.wait( Lock, [&] { return !PresentPending[FrameIndex].load( std::memory_order_acquire ); } );
	if( SubmitError )
		std::rethrow_exception( SubmitError );
}

void CommandBufferManager::DrainSubmissions()
{
	std::unique_lock<std::mutex> Lock( SubmitMutex );
	SubmitDoneCv.wait( Lock, [&] { return ( SubmitCount == 0 && SubmitsInFlight == 0 ) || SubmitError; } );
	if( SubmitError )
		std::rethrow_exception( SubmitError );
}
#endif

void CommandBufferManager::BeginFrame()
{
#if KHG_VK_SUBMIT_THREAD
	// The submit thread may still be recording/presenting the previous use of
	// this frame index. Wait for that handoff (CPU-only) before resetting the
	// fence and reusing its command buffers.
	WaitPresentPending( CurrentFrameIndex );
#endif
	VkFence currentFence = RenderFinishedFences[CurrentFrameIndex]->fence;
	vkWaitForFences(renderer->Device.get()->device, 1, &currentFence, VK_TRUE, std::numeric_limits<uint64_t>::max());
	vkResetFences(renderer->Device.get()->device, 1, &currentFence);

	// Safely clear old Vulkan objects now that the GPU is 100% done with this frame index
#if KHG_VK_REUSE_DELETELISTS
	FrameDeleteLists[CurrentFrameIndex]->clear();
#else
	FrameDeleteLists[CurrentFrameIndex] = std::make_unique<DeleteList>();
#endif

	// Reset per-frame CPU write positions now that this frame index is safe to reuse
	renderer->Buffers->UploadBufferPositions[CurrentFrameIndex] = 0;

}

void CommandBufferManager::WaitForTransfer()
{
#if KHG_VK_SUBMIT_THREAD
	// This path submits synchronously on the same queue; let the submit
	// thread finish its outstanding frame first.
	DrainSubmissions();
#endif
	renderer->Uploads->SubmitUploads();

	auto& TransferCommands = TransferCommandsArray[CurrentFrameIndex];
	auto& RenderFinishedFence = RenderFinishedFences[CurrentFrameIndex];

	if (TransferCommands)
	{
		TransferCommands->end();

		QueueSubmit()
			.AddCommandBuffer(TransferCommands.get())
			.Execute(renderer->Device.get(), renderer->Device.get()->GraphicsQueue, RenderFinishedFence.get());
		vkWaitForFences(renderer->Device.get()->device, 1, &RenderFinishedFence->fence, VK_TRUE, std::numeric_limits<uint64_t>::max());
		vkResetFences(renderer->Device.get()->device, 1, &RenderFinishedFence->fence);

		TransferCommands->begin();
	}
}

void CommandBufferManager::SubmitCommands(bool present, int presentWidth, int presentHeight, bool presentFullscreen)
{
#if KHG_VK_SUBMIT_THREAD
	// A synchronous flush reuses the current command buffer; drain first.
	if( !present )
		DrainSubmissions();
#endif
	renderer->Uploads->SubmitUploads();

	auto& ImageAvailableSemaphore = ImageAvailableSemaphores[CurrentFrameIndex];
	auto& RenderFinishedSemaphore = RenderFinishedSemaphores[CurrentFrameIndex];
	auto& TransferSemaphore = TransferSemaphores[CurrentFrameIndex];
	auto& RenderFinishedFence = RenderFinishedFences[CurrentFrameIndex];
	auto& DrawCommands = DrawCommandsArray[CurrentFrameIndex];
	auto& TransferCommands = TransferCommandsArray[CurrentFrameIndex];

	// [KHG] The two phases the compositor can hold this thread in. Reported to
	// the engine pacer (KhgPublishPresentBlockUsec) so a display-paced frame is
	// not also paced by an engine-side sleep.
	unsigned long long AcquireBlockUsec = 0;
	unsigned long long PresentBlockUsec = 0;


	if (present)
	{
		if (SwapChain->Lost() || SwapChain->Width() != presentWidth || SwapChain->Height() != presentHeight || UsingVsync != renderer->UseVSync || UsingHdr != renderer->Hdr)
		{
#if KHG_VK_SUBMIT_THREAD
			// Destroying the swapchain while the submit thread may still be
			// presenting is a use-after-free; idle the queue once per resize.
			DrainSubmissions();
#endif
			UsingVsync = renderer->UseVSync;
			UsingHdr = renderer->Hdr;
			renderer->Framebuffers->DestroySwapChainFramebuffers();
			SwapChain->Create(presentWidth, presentHeight, renderer->UseVSync ? 2 : 3, renderer->UseVSync, renderer->Hdr, renderer->VkExclusiveFullscreen && presentFullscreen);
			renderer->Framebuffers->CreateSwapChainFramebuffers();
			KhgSetPresentUsesFIFO( SwapChain->PresentMode() == VK_PRESENT_MODE_FIFO_KHR || SwapChain->PresentMode() == VK_PRESENT_MODE_FIFO_RELAXED_KHR );
		}

		PresentImageIndex = -1;
		{
			// External sync with the submit thread's QueuePresent (same swapchain).
			std::lock_guard<std::mutex> Lock( SwapchainMutex );
			const unsigned long long AcquireStart = KhgMonoUsec();
			PresentImageIndex = SwapChain->AcquireImage(ImageAvailableSemaphore.get());
			// Published so the engine pacer can see the compositor already held
			// this frame and stand its own wait down instead of double-waiting.
			AcquireBlockUsec = KhgMonoUsec() - AcquireStart;
			KhgPublishPresentBlockUsec( AcquireBlockUsec, PresentBlockUsec );
		}
		const bool validPresentImage =
			PresentImageIndex >= 0 &&
			PresentImageIndex < SwapChain->ImageCount() &&
			SwapChain->GetImage(PresentImageIndex) != nullptr &&
			SwapChain->GetImageView(PresentImageIndex) != nullptr;
		if (validPresentImage)
		{
			renderer->DrawPresentTexture(presentWidth, presentHeight);
		}
		else
		{
			PresentImageIndex = -1;
		}
	}

	// [KHG/Adreno] DrawFinishedSemaphores is signalled every frame but upstream only waits it from the next frame's transfer submit, which is skipped on idle frames — leaving the binary semaphore double-signalled (Adreno-fatal). Fix: wait DrawFinishedSemaphores[PrevFrame] exactly once per frame, via the transfer submit if present else the main submit.
	const uint32_t PrevFrame = (CurrentFrameIndex + MAX_FRAMES_IN_FLIGHT - 1) % MAX_FRAMES_IN_FLIGHT;
	bool prevDrawWaited = false;

	// [KHG/Adreno] TransferCommandsArray[idx] is a persistent unique_ptr (not reset after submit), so on an upload-free frame it stays non-null without being begin()'d. Guarding end()+submit on the pointer (upstream) calls vkEndCommandBuffer on a non-recording buffer (Adreno-fatal); gate on whether a transfer was actually recorded this frame.
	const bool didTransfer = TransferCommands && TransferCommandsBegun[CurrentFrameIndex];

#if KHG_VK_SUBMIT_THREAD
	const bool UseAsyncSubmit = SubmitThreadEnabled && present;
#else
	const bool UseAsyncSubmit = false;
#endif

	if (didTransfer)
	{
		TransferCommands->end();

		if (!UseAsyncSubmit)
		{
			auto SubmitTransfer = QueueSubmit();
			SubmitTransfer.AddCommandBuffer(TransferCommands.get());
			SubmitTransfer.AddSignal(TransferSemaphore.get());

			if (!IsFirstFrame)
			{
				SubmitTransfer.AddWait(VK_PIPELINE_STAGE_TRANSFER_BIT, DrawFinishedSemaphores[PrevFrame].get());
				prevDrawWaited = true;
			}

			SubmitTransfer.Execute(renderer->Device.get(), renderer->Device.get()->GraphicsQueue);
		}
	}


	if (DrawCommands)
		DrawCommands->end();

#if KHG_VK_SUBMIT_THREAD
	if (UseAsyncSubmit)
	{
		// Hand the recorded draw/transfer buffers to the submit thread. The
		// main thread has already acquired the image and recorded the present
		// blit, so this thread only touches queue state.
		WaitPresentPending(CurrentFrameIndex);

		FAsyncSubmit Req;
		Req.Device               = renderer->Device.get();
		Req.DrawCommands         = DrawCommands ? DrawCommands.get() : nullptr;
		Req.TransferCommands     = didTransfer ? TransferCommands.get() : nullptr;
		Req.ImageAvailable       = ImageAvailableSemaphore.get();
		Req.RenderFinished       = RenderFinishedSemaphore.get();
		Req.TransferSemaphore    = TransferSemaphore.get();
		Req.DrawFinished         = DrawFinishedSemaphores[CurrentFrameIndex].get();
		Req.DrawFinishedPrev     = DrawFinishedSemaphores[PrevFrame].get();
		Req.RenderFinishedFence  = RenderFinishedFence.get();
		Req.SwapChain            = SwapChain.get();
		Req.PresentImageIndex    = PresentImageIndex;
		Req.FrameIndex           = CurrentFrameIndex;
		Req.DidTransfer          = didTransfer;
		Req.TransferWaitPrev     = didTransfer && !IsFirstFrame;
		Req.WaitTransfer         = didTransfer;
		Req.WaitPrevDraw         = !IsFirstFrame && !didTransfer;
		Req.WaitImage            = present && PresentImageIndex != -1;
		Req.SignalRenderFinished = present && PresentImageIndex != -1;
		Req.Present              = present && PresentImageIndex != -1;
		EnqueueSubmit(Req);
	}
	else
#endif
	{
		QueueSubmit submit;
		if (DrawCommands)
		{
			submit.AddCommandBuffer(DrawCommands.get());
		}
		if (didTransfer)
		{
			submit.AddWait(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, TransferSemaphore.get());
		}
		if (!IsFirstFrame && !prevDrawWaited)
		{
			// No transfer this frame consumed the previous frame's draw-finished signal — consume it here so
			// the binary semaphore is paired 1:1 (signalled once, waited once) and never double-signalled.
			submit.AddWait(VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, DrawFinishedSemaphores[PrevFrame].get());
		}
		if (present && PresentImageIndex != -1)
		{
			submit.AddWait(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, ImageAvailableSemaphore.get());
			submit.AddSignal(RenderFinishedSemaphore.get());
		}
		submit.AddSignal(DrawFinishedSemaphores[CurrentFrameIndex].get());
		submit.Execute(renderer->Device.get(), renderer->Device.get()->GraphicsQueue, RenderFinishedFence.get());

		if (present && PresentImageIndex != -1)
		{
			const unsigned long long PresentStart = KhgMonoUsec();
			SwapChain->QueuePresent(PresentImageIndex, RenderFinishedSemaphore.get());
			PresentBlockUsec = KhgMonoUsec() - PresentStart;
			KhgPublishPresentBlockUsec( AcquireBlockUsec, PresentBlockUsec );
		}
	}

	FrameBegun = false;
	IsFirstFrame = false;

	// Advance frame index. NO vkWaitForFences here!
	CurrentFrameIndex = (CurrentFrameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
}

VulkanCommandBuffer* CommandBufferManager::GetTransferCommands()
{
	if (!FrameBegun)
	{
		BeginFrame();
		DrawCommandsBegun[CurrentFrameIndex] = false;
		TransferCommandsBegun[CurrentFrameIndex] = false;
		FrameBegun = true;
	}

	auto& TransferCommands = TransferCommandsArray[CurrentFrameIndex];
	if (!TransferCommands)
		TransferCommands = CommandPool->createBuffer();

	if (!TransferCommandsBegun[CurrentFrameIndex])
	{
		TransferCommands->begin();
		TransferCommandsBegun[CurrentFrameIndex] = true;
	}
	return TransferCommands.get();
}

VulkanCommandBuffer* CommandBufferManager::GetDrawCommands()
{
	if (!FrameBegun)
	{
		BeginFrame();
		DrawCommandsBegun[CurrentFrameIndex] = false;
		TransferCommandsBegun[CurrentFrameIndex] = false;
		FrameBegun = true;
	}

	auto& DrawCommands = DrawCommandsArray[CurrentFrameIndex];
	if (!DrawCommands)
		DrawCommands = CommandPool->createBuffer();

	if (!DrawCommandsBegun[CurrentFrameIndex])
	{
		DrawCommands->begin();
		DrawCommandsBegun[CurrentFrameIndex] = true;
	}
	return DrawCommands.get();
}

void CommandBufferManager::DeleteFrameObjects()
{
	for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
	{
#if KHG_VK_REUSE_DELETELISTS
		FrameDeleteLists[i]->clear();
#else
		FrameDeleteLists[i] = std::make_unique<DeleteList>();
#endif
	}
}
