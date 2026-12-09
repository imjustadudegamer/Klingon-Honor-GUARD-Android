#pragma once

#include "SceneTextures.h"

struct FTextureInfo;
class UVulkanRenderDevice;
class CachedTexture;

class TextureManager
{
public:
	TextureManager(UVulkanRenderDevice* renderer);
	~TextureManager();

	void UpdateTextureRect(FTextureInfo* info, int x, int y, int w, int h);
	CachedTexture* GetTexture(FTextureInfo* info, bool masked);

	void ClearCache();
	void ClearAllBindlessIndexes();

	std::unique_ptr<VulkanImage> NullTexture;
	std::unique_ptr<VulkanImageView> NullTextureView;

	std::unique_ptr<VulkanImage> DitherImage;
	std::unique_ptr<VulkanImageView> DitherImageView;

	std::unique_ptr<SceneTextures> Scene;

	int GetTexturesInCache() { return TextureCache[0].size() + TextureCache[1].size(); }

private:
	void CreateNullTexture();
	void CreateDitherTexture();

	UVulkanRenderDevice* renderer = nullptr;
	std::unordered_map<QWORD, std::unique_ptr<CachedTexture>> TextureCache[2];

	// Direct-mapped front cache over the hash: a repeated surface texture hits
	// this slot instead of an unordered_map probe. It only caches the owning
	// map's stable CachedTexture pointer; the map remains the owner and is
	// cleared together with these slots.
	enum { DirectCacheSize = 2048 };
	struct FDirectEntry
	{
		QWORD			Id = 0;
		CachedTexture*	Tex = nullptr;
	};
	FDirectEntry Direct[2][DirectCacheSize];
};
