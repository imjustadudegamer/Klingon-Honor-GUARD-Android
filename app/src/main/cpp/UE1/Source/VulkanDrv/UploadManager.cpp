
#include "Precomp.h"
#include "UploadManager.h"
#include "UVulkanRenderDevice.h"
#include "CachedTexture.h"
#include "UnJobs.h"

UploadManager::UploadManager(UVulkanRenderDevice* renderer) : renderer(renderer)
{
	// Steady-state maps queue a few dozen new textures per map load; reserve so
	// the vector never reallocates during the first seconds of a level.
	PendingUploads.reserve(256);
}

UploadManager::~UploadManager()
{
}

void UploadManager::ClearCache()
{
	PendingUploads.clear();
}

bool UploadManager::SupportsTextureFormat(ETextureFormat Format) const
{
	return TextureUploader::GetUploader(Format);
}

void UploadManager::UploadTexture(CachedTexture* tex, const FTextureInfo& Info, bool masked)
{
	int width = Info.USize;
	int height = Info.VSize;
	int mipcount = Info.NumMips;

	TextureUploader* uploader = TextureUploader::GetUploader(Info.Format);

	// [KHG] FMV frames wrap 8-bit BGRA video as TEXF_RGB32, which the lightmap <<1 uploader corrupts (bright pixels wrap dark => black FMV). Route the two fixed FMV cache slots through a direct non-doubling BGRA uploader; lightmaps/other RGB32 keep the <<1.
	if (Info.Format == TEXF_RGB32 &&
		(Info.CacheID == (QWORD)0x4B4847464D560001ULL || Info.CacheID == (QWORD)0x4B4847464D560002ULL))
	{
		// [KHG] 219 has no TEXF_BGRA8 enum, so hold a direct VK_FORMAT_B8G8R8A8_UNORM uploader: plain memcpy of the BGRA bytes, no swap, no <<1.
		static TextureUploader_Simple FMVDirectUploader(VK_FORMAT_B8G8R8A8_UNORM, 4);
		uploader = &FMVDirectUploader;
	}

	if ((uint32_t)Info.USize > renderer->Device.get()->PhysicalDevice.Properties.Properties.limits.maxImageDimension2D ||
		(uint32_t)Info.VSize > renderer->Device.get()->PhysicalDevice.Properties.Properties.limits.maxImageDimension2D ||
		!uploader)
	{
		width = 1;
		height = 1;
		mipcount = 1;
		uploader = nullptr;
	}

	VkFormat format = uploader ? uploader->GetVkFormat() : VK_FORMAT_R8G8B8A8_UNORM;

	// [KHG] Realtime slots (FMV, ScriptedTextures) reuse one CacheID across clips of different sizes, but the image was created once at the first size -> larger frames copied into a too-small image (garbled FMV). Recreate on size/format change: defer-delete the old image/view (may be in-flight) and invalidate the bindless slots.
	if (tex->image && (tex->image->width != width || tex->image->height != height || tex->imageFormat != format))
	{
		renderer->Commands->GetCurrentDeleteList()->imageViews.push_back(std::move(tex->imageView));
		renderer->Commands->GetCurrentDeleteList()->images.push_back(std::move(tex->image));
		for (int& bi : tex->BindlessIndex)
			bi = -1;
		// [KHG compat] The non-bindless texture cache is keyed by image-VIEW pointer; the old view is now
		// on the delete list. Drop the compat cache so no entry (or a later pointer-reused address) resolves
		// to a set referencing the freed view. No-op in bindless mode. See DescriptorSetManager::ClearCompatCache.
		if (renderer->DescriptorSets)
			renderer->DescriptorSets->ClearCompatCache();
		tex->imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	}

	if (!tex->image)
	{
		tex->image = ImageBuilder()
			.Format(format)
			.Size(width, height, mipcount)
			.Usage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
			.DebugName("CachedTexture.Image")
			.Create(renderer->Device.get());

		tex->imageView = ImageViewBuilder()
			.Image(tex->image.get(), format)
			.DebugName("CachedTexture.ImageView")
			.Create(renderer->Device.get());

		tex->imageFormat = format;
	}

	tex->pendingUploads[0].clear();
	tex->pendingUploads[1].clear();

	if (uploader)
		UploadData(tex, Info, masked, uploader);
	else
		UploadWhite(tex);
}

void UploadManager::UploadTextureRect(CachedTexture* tex, const FTextureInfo& Info, int x, int y, int w, int h)
{
	TextureUploader* uploader = TextureUploader::GetUploader(Info.Format);
	if (!uploader || Info.NumMips < 1 || x < 0 || y < 0 || w <= 0 || h <= 0 || x + w > Info.Mips[0]->USize || y + h > Info.Mips[0]->VSize || !Info.Mips[0]->DataPtr)
		return;

	size_t pixelsSize = uploader->GetUploadSize(x, y, w, h);
	pixelsSize = (pixelsSize + 15) / 16 * 16; // memory alignment

	WaitIfUploadBufferIsFull(pixelsSize);

	uint8_t* data = renderer->Buffers->UploadDataArray[CurrentFrameIndex];
	size_t& UploadBufferPos = renderer->Buffers->UploadBufferPositions[CurrentFrameIndex];
	uint8_t* Ptr = data + UploadBufferPos;
	uploader->UploadRect(Ptr, Info.Mips[0], x, y, w, h, Info.Palette, false);

	VkBufferImageCopy region = {};
	region.bufferOffset = (VkDeviceSize)(Ptr - data);
	region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	region.imageSubresource.mipLevel = 0;
	region.imageSubresource.layerCount = 1;
	region.imageOffset = { (int32_t)x, (int32_t)y, 0 };
	region.imageExtent = { (uint32_t)w, (uint32_t)h, 1 };

	AddPendingUpload(tex, region, true);

	UploadBufferPos += pixelsSize;
}

void UploadManager::UploadData(CachedTexture* tex, const FTextureInfo& Info, bool masked, TextureUploader* uploader)
{
	size_t pixelsSize = 0;
	for (INT level = 0; level < Info.NumMips; level++)
	{
		FMipmapBase* Mip = Info.Mips[level];
		if (Mip->DataPtr)
		{
			INT mipsize = uploader->GetUploadSize(0, 0, Mip->USize, Mip->VSize);
			mipsize = (mipsize + 15) / 16 * 16; // memory alignment
			pixelsSize += mipsize;
		}
	}

	WaitIfUploadBufferIsFull(pixelsSize);

	size_t& UploadBufferPos = renderer->Buffers->UploadBufferPositions[CurrentFrameIndex];
	uint8_t* UploadData = renderer->Buffers->UploadDataArray[CurrentFrameIndex];
	for (INT level = 0; level < Info.NumMips; level++)
	{
		FMipmapBase* Mip = Info.Mips[level];
		if (Mip->DataPtr)
		{
			uint32_t mipwidth = Mip->USize;
			uint32_t mipheight = Mip->VSize;

			VkBufferImageCopy region = {};
			region.bufferOffset = UploadBufferPos;
			region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
			region.imageSubresource.mipLevel = level;
			region.imageSubresource.layerCount = 1;
			region.imageOffset = { 0, 0, 0 };
			region.imageExtent = { mipwidth, mipheight, 1 };
			AddPendingUpload(tex, region, false);

			uploader->UploadRect(UploadData + UploadBufferPos, Mip, 0, 0, Mip->USize, Mip->VSize, Info.Palette, masked);

			// [KHG] Light and fog maps only have UClamp x VClamp texels of real data: FLightManager
			// allocates USize*VClamp DWORDs (UnLight.cpp:1832) while the texture page is USize x VSize, so
			// the padding is uninitialised FMemCache memory (it is not zeroed) and UploadRect copies it as
			// if it were texels. Bilinear sampling touches that padding along every surface edge, and it
			// dominates long thin trim facets -- door frames/bevels -- which is exactly where the recycled
			// lightmap colours showed up as coloured banding/patterning. Replicate the last valid column
			// and row into the padding so it is deterministic. Upload-side, so bindless and compat share it.
			if (level == 0 && !masked && Info.Format == TEXF_RGB32 &&
				Info.UClamp > 0 && Info.VClamp > 0 &&
				(Info.UClamp < (INT)mipwidth || Info.VClamp < (INT)mipheight))
			{
				uint32_t ValidU = (uint32_t)Info.UClamp < mipwidth ? (uint32_t)Info.UClamp : mipwidth;
				uint32_t ValidV = (uint32_t)Info.VClamp < mipheight ? (uint32_t)Info.VClamp : mipheight;
				uint32_t* Pixels = (uint32_t*)(UploadData + UploadBufferPos);
				for (uint32_t y = 0; y < mipheight; y++)
				{
					uint32_t* Row = Pixels + (size_t)y * mipwidth;
					const uint32_t* Src = Pixels + (size_t)(y < ValidV ? y : ValidV - 1) * mipwidth;
					for (uint32_t x = ValidU; x < mipwidth; x++)
						Row[x] = Src[ValidU - 1];
				}
			}

			INT mipsize = uploader->GetUploadSize(0, 0, Mip->USize, Mip->VSize);
			mipsize = (mipsize + 15) / 16 * 16; // memory alignment
			UploadBufferPos += mipsize;
		}
	}
}

void UploadManager::UploadWhite(CachedTexture* tex)
{
	WaitIfUploadBufferIsFull(16);

	size_t& UploadBufferPos = renderer->Buffers->UploadBufferPositions[CurrentFrameIndex];
	auto data = (uint32_t*)(renderer->Buffers->UploadDataArray[CurrentFrameIndex] + UploadBufferPos);
	data[0] = 0xffffffff;

	VkBufferImageCopy region = {};
	region.bufferOffset = UploadBufferPos;
	region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
	region.imageSubresource.layerCount = 1;
	region.imageExtent = { 1, 1, 1 };
	AddPendingUpload(tex, region, false);

	UploadBufferPos += 16; // 16-byte aligned
}

void UploadManager::WaitIfUploadBufferIsFull(int bytes)
{
	size_t UploadBufferPos = renderer->Buffers->UploadBufferPositions[CurrentFrameIndex];
	if (UploadBufferPos + (size_t)bytes > (size_t)BufferManager::UploadBufferSize)
	{
		renderer->Commands->WaitForTransfer();
	}
}

void UploadManager::AddPendingUpload(CachedTexture* tex, const VkBufferImageCopy& region, bool isPartial)
{
	if (!tex->inPendingUploads)
	{
		PendingUploads.push_back(tex);
		tex->inPendingUploads = true;
	}

	tex->pendingUploads[isPartial].push_back(region);
}

void UploadManager::SubmitUploads()
{
	if (PendingUploads.empty())
		return;

	auto cmdbuffer = renderer->Commands->GetTransferCommands();

	// Transition images to transfer
	PipelineBarrier beforeBarrier;
	for (CachedTexture* tex : PendingUploads)
	{
		beforeBarrier.AddImage(
			tex->image->image,
			tex->imageLayout,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_TRANSFER_WRITE_BIT,
			VK_ACCESS_TRANSFER_WRITE_BIT,
			VK_IMAGE_ASPECT_COLOR_BIT,
			0, tex->image->mipLevels);

		tex->imageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
	}
	beforeBarrier.Execute(cmdbuffer, VK_PIPELINE_STAGE_TRANSFER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);

	// Do full texture uploads, then partial
	for (int i = 0; i < 2; i++)
	{
		// Copy from buffer to images
		VkBuffer buffer = renderer->Buffers->UploadBuffers[CurrentFrameIndex]->buffer;
		for (CachedTexture* tex : PendingUploads)
		{
			if (!tex->pendingUploads[i].empty())
			{
				if (i == 0)
					renderer->Stats.Uploads++;
				else
					renderer->Stats.RectUploads++;

				cmdbuffer->copyBufferToImage(buffer, tex->image->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, tex->pendingUploads[i].size(), tex->pendingUploads[i].data());
			}
		}
	}

	// Transition images to texture sampling
	PipelineBarrier afterBarrier;
	for (CachedTexture* tex : PendingUploads)
	{
		afterBarrier.AddImage(
			tex->image->image,
			tex->imageLayout,
			VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
			VK_ACCESS_TRANSFER_WRITE_BIT,
			VK_ACCESS_SHADER_READ_BIT,
			VK_IMAGE_ASPECT_COLOR_BIT,
			0, tex->image->mipLevels);

		tex->imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
	}
	afterBarrier.Execute(cmdbuffer, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);

	// Remove textures from pending uploads
	for (CachedTexture* tex : PendingUploads)
	{
		tex->pendingUploads[0].clear();
		tex->pendingUploads[1].clear();
		tex->inPendingUploads = false;
	}
	PendingUploads.clear();
	renderer->Buffers->UploadBufferPositions[CurrentFrameIndex] = 0;
}
