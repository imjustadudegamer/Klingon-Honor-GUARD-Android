#pragma once

class CachedTexture
{
public:
	CachedTexture()
	{
		// A texture usually queues one full upload plus a handful of rect
		// updates; reserve so the first upload does not grow twice.
		pendingUploads[0].reserve( 4 );
		pendingUploads[1].reserve( 4 );
	}
	std::unique_ptr<VulkanImage> image;
	std::unique_ptr<VulkanImageView> imageView;
	VkImageLayout imageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	VkFormat imageFormat = VK_FORMAT_UNDEFINED;   // [KHG] tracked so realtime slots recreate on size/format change

	int BindlessIndex[4] = { -1, -1, -1, -1 };
	int RealtimeChangeCount = 0;

	std::vector<VkBufferImageCopy> pendingUploads[2];
	bool inPendingUploads = false;
};
