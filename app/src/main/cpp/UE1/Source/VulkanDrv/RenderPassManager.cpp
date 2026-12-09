
#include "Precomp.h"
#include "RenderPassManager.h"
#include "UVulkanRenderDevice.h"
#include <cstdio>   // [KHG perf] pipeline-cache disk I/O (fopen/fread/fwrite/snprintf)
#if KHG_TARGET_LINUX
#include "KhgPaths.h"
#endif

RenderPassManager::RenderPassManager(UVulkanRenderDevice* renderer) : renderer(renderer)
{
	CreatePipelineCache();          // [KHG perf] must exist before any pipeline is built
	CreateSceneBindlessPipelineLayout();
	CreatePostprocessRenderPass();
	CreatePresentPipelineLayout();
	CreateFXAAPipelineLayout();
	CreateFXAAPipeline();
	CreateScreenshotPipeline();
	CreateBloomPipelineLayout();
	CreateBloomPipeline();
}

RenderPassManager::~RenderPassManager()
{
}

// [KHG perf] Path for the persisted pipeline cache: the engine base dir (writable System/ dir where the
// port keeps Unreal.ini). Not a game asset — a regenerable driver cache.
static void KHG_PipelineCachePath(char* out, size_t outSize)
{
#if KHG_TARGET_LINUX
	snprintf(out, outSize, "%sVulkanPipelineCache.bin", KhgCacheDir());
#else
	snprintf(out, outSize, "%sVulkanPipelineCache.bin", appBaseDir());
#endif
}

void RenderPassManager::CreatePipelineCache()
{
	// Load any previously saved cache blob. The driver validates its embedded vendor/device/driver header
	// and silently ignores the data on a mismatch, so a stale or foreign-device blob is harmless.
	char path[1024];
	KHG_PipelineCachePath(path, sizeof(path));

	std::vector<uint8_t> initial;
	if (FILE* f = fopen(path, "rb"))
	{
		fseek(f, 0, SEEK_END);
		long size = ftell(f);
		fseek(f, 0, SEEK_SET);
		if (size > 0 && size < 64 * 1024 * 1024)
		{
			initial.resize((size_t)size);
			if (fread(initial.data(), 1, (size_t)size, f) != (size_t)size)
				initial.clear();
		}
		fclose(f);
	}

	PipelineCacheBuilder builder;
	builder.DebugName("KHGPipelineCache");
	if (!initial.empty())
		builder.InitialData(initial.data(), initial.size());
	PipelineCache = builder.Create(renderer->Device.get());

	debugf(NAME_Log, "VulkanDrv: pipeline cache %s (%u bytes)", initial.empty() ? "cold" : "loaded", (unsigned)initial.size());
}

void RenderPassManager::SavePipelineCache()
{
	// Persist the current cache blob. Called at the end of each full pipeline-creation pass (init/resize),
	// never per frame, so the on-disk cache always reflects the complete prewarmed set regardless of the
	// order in which scene vs present pipelines were built.
	if (!PipelineCache)
		return;

	std::vector<uint8_t> data = PipelineCache->GetCacheData();
	if (data.empty())
		return;

	char path[1024];
	KHG_PipelineCachePath(path, sizeof(path));
	if (FILE* f = fopen(path, "wb"))
	{
		fwrite(data.data(), 1, data.size(), f);
		fclose(f);
		debugf(NAME_Log, "VulkanDrv: saved pipeline cache (%u bytes)", (unsigned)data.size());
	}
}

void RenderPassManager::CreateSceneBindlessPipelineLayout()
{
	// [KHG compat] This is the scene pipeline layout for BOTH paths. Its single descriptor set (set 0) is the
	// bindless runtime-indexed array on capable GPUs, or the fixed 4-binding compatibility layout otherwise.
	// The push-constant range (ScenePushConstants, vertex stage) is identical either way.
	VulkanDescriptorSetLayout* set0 = renderer->UseBindlessTextures
		? renderer->DescriptorSets->GetTextureBindlessLayout()
		: renderer->DescriptorSets->GetCompatTextureLayout();
	Scene.BindlessPipelineLayout = PipelineLayoutBuilder()
		.AddSetLayout(set0)
		.AddPushConstantRange(VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(ScenePushConstants))
		.DebugName("ScenePipelineLayout")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreatePresentPipelineLayout()
{
	Present.PipelineLayout = PipelineLayoutBuilder()
		.AddSetLayout(renderer->DescriptorSets->GetPresentLayout())
		.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PresentPushConstants))
		.DebugName("PresentPipelineLayout")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreateFXAAPipelineLayout()
{
	FXAA.PipelineLayout = PipelineLayoutBuilder()
		.AddSetLayout(renderer->DescriptorSets->GetPresentLayout())
		.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(FXAAPushConstants))
		.DebugName("FXAAPipelineLayout")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreateFXAAPipeline()
{
#if KHG_FXAA
	FXAA.Pipeline = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Postprocess.FXAA.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.Layout(FXAA.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("FXAAPipeline")
		.Create(renderer->Device.get());
#endif
}

void RenderPassManager::CreateBloomPipelineLayout()
{
	Bloom.PipelineLayout = PipelineLayoutBuilder()
		.AddSetLayout(renderer->DescriptorSets->GetBloomLayout())
		.AddPushConstantRange(VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(BloomPushConstants))
		.DebugName("BloomPipelineLayout")
		.Create(renderer->Device.get());
}

PipelineState* RenderPassManager::GetPipeline(DWORD PolyFlags)
{
	int index;
	if (PolyFlags & PF_Translucent)
	{
		index = 0;
	}
	else if (PolyFlags & PF_Modulated)
	{
		index = 1;
	}
	else if (PolyFlags & PF_Highlighted)
	{
		index = 2;
	}
	else
	{
		index = 3;
	}

	if (PolyFlags & PF_Invisible)
	{
		index |= 4;
	}
	if (PolyFlags & PF_Occlude)
	{
		index |= 8;
	}
	if (PolyFlags & PF_Masked)
	{
		index |= 16;
	}

	return &Scene.Pipeline[index];
}

PipelineState* RenderPassManager::GetEndFlashPipeline()
{
	return &Scene.Pipeline[2];
}

void RenderPassManager::CreatePipelines()
{
	VulkanShader* vertShader = renderer->Shaders->Scene.VertexShader.get();
	VulkanShader* fragShader = renderer->Shaders->Scene.FragmentShader.get();
	VulkanShader* fragShaderAlphaTest = renderer->Shaders->Scene.FragmentShaderAlphaTest.get();
	VulkanPipelineLayout* layout = Scene.BindlessPipelineLayout.get();
	static const char* debugName = "ScenePipeline";

	for (int i = 0; i < 32; i++)
	{
		GraphicsPipelineBuilder builder;
		builder.Cache(PipelineCache.get());   // [KHG perf] driver pipeline cache
		builder.AddVertexShader(vertShader);
		builder.Viewport(0.0f, 0.0f, (float)renderer->Textures->Scene->Width, (float)renderer->Textures->Scene->Height);
		builder.Scissor(0, 0, renderer->Textures->Scene->Width, renderer->Textures->Scene->Height);
		builder.Topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		builder.Cull(VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE);
		builder.AddVertexBufferBinding(0, sizeof(SceneVertex));
		builder.AddVertexAttribute(0, 0, VK_FORMAT_R32_UINT, offsetof(SceneVertex, Flags));
		builder.AddVertexAttribute(1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SceneVertex, Position));
		builder.AddVertexAttribute(2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord));
		builder.AddVertexAttribute(3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord2));
		builder.AddVertexAttribute(4, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord3));
		builder.AddVertexAttribute(5, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord4));
		builder.AddVertexAttribute(6, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(SceneVertex, Color));
		builder.AddVertexAttribute(7, 0, VK_FORMAT_R32G32B32A32_SINT, offsetof(SceneVertex, TextureBinds));
		builder.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);
		builder.Layout(layout);
		builder.RenderPass(Scene.RenderPass.get());

		// Avoid clipping the weapon. The UE1 engine clips the geometry anyway.
		if (renderer->Device.get()->EnabledFeatures.Features.depthClamp)
			builder.DepthClampEnable(true);

		ColorBlendAttachmentBuilder colorblend;
		switch (i & 3)
		{
		case 0: // PF_Translucent
			colorblend.BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR);
			builder.DepthBias(true, -1.0f, 0.0f, -1.0f);
			break;
		case 1: // PF_Modulated
			colorblend.BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_DST_COLOR, VK_BLEND_FACTOR_SRC_COLOR);
			builder.DepthBias(true, -1.0f, 0.0f, -1.0f);
			break;
		case 2: // PF_Highlighted
			colorblend.BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA);
			builder.DepthBias(true, -1.0f, 0.0f, -1.0f);
			break;
		case 3:
			colorblend.BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ZERO); // Hmm, is it faster to keep the blend mode enabled or to toggle it?
			break;
		}

		if (i & 4) // PF_Invisible
		{
			colorblend.ColorWriteMask(0);
		}

		if (i & 8) // PF_Occlude
		{
			builder.DepthStencilEnable(true, true, false);
		}
		else
		{
			builder.DepthStencilEnable(true, false, false);
		}

		if (i & 16) // PF_Masked
			builder.AddFragmentShader(fragShaderAlphaTest);
		else
			builder.AddFragmentShader(fragShader);

		builder.AddColorBlendAttachment(colorblend.Create());
		builder.AddColorBlendAttachment(ColorBlendAttachmentBuilder().Create());

		builder.RasterizationSamples(renderer->Textures->Scene->SceneSamples);
		builder.DebugName(debugName);

		Scene.Pipeline[i].Pipeline = builder.Create(renderer->Device.get());
	}

	// Line pipeline
	for (int i = 0; i < 2; i++)
	{
		GraphicsPipelineBuilder builder;
		builder.Cache(PipelineCache.get());   // [KHG perf] driver pipeline cache
		builder.AddVertexShader(vertShader);
		builder.Viewport(0.0f, 0.0f, (float)renderer->Textures->Scene->Width, (float)renderer->Textures->Scene->Height);
		builder.Scissor(0, 0, renderer->Textures->Scene->Width, renderer->Textures->Scene->Height);
		builder.Topology(VK_PRIMITIVE_TOPOLOGY_LINE_LIST);
		builder.Cull(VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE);
		builder.AddVertexBufferBinding(0, sizeof(SceneVertex));
		builder.AddVertexAttribute(0, 0, VK_FORMAT_R32_UINT, offsetof(SceneVertex, Flags));
		builder.AddVertexAttribute(1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SceneVertex, Position));
		builder.AddVertexAttribute(2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord));
		builder.AddVertexAttribute(3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord2));
		builder.AddVertexAttribute(4, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord3));
		builder.AddVertexAttribute(5, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord4));
		builder.AddVertexAttribute(6, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(SceneVertex, Color));
		builder.AddVertexAttribute(7, 0, VK_FORMAT_R32G32B32A32_SINT, offsetof(SceneVertex, TextureBinds));
		builder.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);
		builder.Layout(layout);
		builder.RenderPass(Scene.RenderPass.get());

		builder.AddColorBlendAttachment(ColorBlendAttachmentBuilder().BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA).Create());
		builder.AddColorBlendAttachment(ColorBlendAttachmentBuilder().Create());

		builder.DepthStencilEnable(true, true, false);
		builder.AddFragmentShader(fragShader);

		builder.RasterizationSamples(renderer->Textures->Scene->SceneSamples);
		builder.DebugName(debugName);

		Scene.LinePipeline[i].Pipeline = builder.Create(renderer->Device.get());

		if (i == 0)
		{
			Scene.LinePipeline[i].MinDepth = 0.0f;
			Scene.LinePipeline[i].MaxDepth = 0.1f;
		}
	}

	// Point pipeline
	for (int i = 0; i < 2; i++)
	{
		GraphicsPipelineBuilder builder;
		builder.Cache(PipelineCache.get());   // [KHG perf] driver pipeline cache
		builder.AddVertexShader(vertShader);
		builder.AddFragmentShader(fragShader);
		builder.Viewport(0.0f, 0.0f, (float)renderer->Textures->Scene->Width, (float)renderer->Textures->Scene->Height);
		builder.Scissor(0, 0, renderer->Textures->Scene->Width, renderer->Textures->Scene->Height);
		builder.Topology(VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
		builder.Cull(VK_CULL_MODE_NONE, VK_FRONT_FACE_CLOCKWISE);
		builder.AddVertexBufferBinding(0, sizeof(SceneVertex));
		builder.AddVertexAttribute(0, 0, VK_FORMAT_R32_UINT, offsetof(SceneVertex, Flags));
		builder.AddVertexAttribute(1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(SceneVertex, Position));
		builder.AddVertexAttribute(2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord));
		builder.AddVertexAttribute(3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord2));
		builder.AddVertexAttribute(4, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord3));
		builder.AddVertexAttribute(5, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(SceneVertex, TexCoord4));
		builder.AddVertexAttribute(6, 0, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(SceneVertex, Color));
		builder.AddVertexAttribute(7, 0, VK_FORMAT_R32G32B32A32_SINT, offsetof(SceneVertex, TextureBinds));
		builder.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT);
		builder.Layout(layout);
		builder.RenderPass(Scene.RenderPass.get());

		builder.AddColorBlendAttachment(ColorBlendAttachmentBuilder().BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA).Create());
		builder.AddColorBlendAttachment(ColorBlendAttachmentBuilder().Create());

		// [KHG] Depth TEST but no WRITE: Draw2DPoint 2D overlays (e.g. the FMV black backdrop at MinDepth=0.0) would otherwise stamp depth 0.0 screen-wide and reject the FMV tile (MinDepth=0.1) via LEQUAL; not writing depth lets the backdrop cover without blocking tiles.
		builder.DepthStencilEnable(true, false, false);
		builder.RasterizationSamples(renderer->Textures->Scene->SceneSamples);
		builder.DebugName(debugName);

		Scene.PointPipeline[i].Pipeline = builder.Create(renderer->Device.get());

		if (i == 0)
		{
			Scene.PointPipeline[i].MinDepth = 0.0f;
			Scene.PointPipeline[i].MaxDepth = 0.1f;
		}
	}

	SavePipelineCache();   // [KHG perf] scene/line/point prewarmed — persist
}

void RenderPassManager::CreateRenderPass()
{
	Scene.RenderPass = RenderPassBuilder()
		.AddAttachment(
			VK_FORMAT_R16G16B16A16_SFLOAT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_CLEAR,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddAttachment(
			VK_FORMAT_R32_UINT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_CLEAR,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddDepthStencilAttachment(
			VK_FORMAT_D32_SFLOAT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_CLEAR,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_ATTACHMENT_LOAD_OP_DONT_CARE,
			VK_ATTACHMENT_STORE_OP_DONT_CARE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
		.AddSubpass()
		.AddSubpassColorAttachmentRef(0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpassColorAttachmentRef(1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpassDepthStencilAttachmentRef(2, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
		.DebugName("SceneRenderPass")
		.Create(renderer->Device.get());

	Scene.RenderPassContinue = RenderPassBuilder()
		.AddAttachment(
			VK_FORMAT_R16G16B16A16_SFLOAT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_LOAD,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddAttachment(
			VK_FORMAT_R32_UINT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_LOAD,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddDepthStencilAttachment(
			VK_FORMAT_D32_SFLOAT,
			renderer->Textures->Scene->SceneSamples,
			VK_ATTACHMENT_LOAD_OP_LOAD,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_ATTACHMENT_LOAD_OP_DONT_CARE,
			VK_ATTACHMENT_STORE_OP_DONT_CARE,
			VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
		.AddSubpass()
		.AddSubpassColorAttachmentRef(0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpassColorAttachmentRef(1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpassDepthStencilAttachmentRef(2, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL)
		.DebugName("SceneRenderPassContinue")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreatePresentRenderPass()
{
	Present.RenderPass = RenderPassBuilder()
		.AddAttachment(
			renderer->Commands->SwapChain->Format().format,
			VK_SAMPLE_COUNT_1_BIT,
			VK_ATTACHMENT_LOAD_OP_CLEAR,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpass()
		.AddSubpassColorAttachmentRef(0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.DebugName("PresentRenderPass")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreatePresentPipeline()
{
	for (int i = 0; i < 16; i++)
	{
		Present.Pipeline[i] = GraphicsPipelineBuilder()
			.Cache(PipelineCache.get())
			.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
			.AddFragmentShader(renderer->Shaders->Postprocess.FragmentPresentShader[i].get())
			.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
			.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
			.Layout(Present.PipelineLayout.get())
			.RenderPass(Present.RenderPass.get())
			.DebugName("PresentPipeline")
			.Create(renderer->Device.get());
	}

	SavePipelineCache();   // [KHG perf] present pipelines prewarmed — persist the complete cache
}

void RenderPassManager::CreateScreenshotPipeline()
{
	for (int i = 0; i < 16; i++)
	{
		Present.ScreenshotPipeline[i] = GraphicsPipelineBuilder()
			.Cache(PipelineCache.get())
			.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
			.AddFragmentShader(renderer->Shaders->Postprocess.FragmentPresentShader[i].get())
			.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
			.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
			.Layout(Present.PipelineLayout.get())
			.RenderPass(Postprocess.RenderPass.get())
			.DebugName("ScreenshotPipeline")
			.Create(renderer->Device.get());
	}
}

void RenderPassManager::CreatePostprocessRenderPass()
{
	Postprocess.RenderPass = RenderPassBuilder()
		.AddAttachment(
			VK_FORMAT_R16G16B16A16_SFLOAT,
			VK_SAMPLE_COUNT_1_BIT,
			VK_ATTACHMENT_LOAD_OP_CLEAR,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_UNDEFINED,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpass()
		.AddSubpassColorAttachmentRef(0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.DebugName("PPRenderPass")
		.Create(renderer->Device.get());

	Postprocess.RenderPassCombine = RenderPassBuilder()
		.AddAttachment(
			VK_FORMAT_R16G16B16A16_SFLOAT,
			VK_SAMPLE_COUNT_1_BIT,
			VK_ATTACHMENT_LOAD_OP_LOAD,
			VK_ATTACHMENT_STORE_OP_STORE,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
			VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.AddSubpass()
		.AddSubpassColorAttachmentRef(0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL)
		.DebugName("PPRenderPassCombine")
		.Create(renderer->Device.get());
}

void RenderPassManager::CreateBloomPipeline()
{
	Bloom.Extract = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Bloom.Extract.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.Layout(Bloom.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("Bloom.Extract")
		.Create(renderer->Device.get());

	Bloom.Combine = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Bloom.Combine.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.AddColorBlendAttachment(ColorBlendAttachmentBuilder().BlendMode(VK_BLEND_OP_ADD, VK_BLEND_FACTOR_ONE, VK_BLEND_FACTOR_ONE).Create())
		.Layout(Bloom.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("Bloom.Combine")
		.Create(renderer->Device.get());

	Bloom.Scale = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Bloom.Combine.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.Layout(Bloom.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("Bloom.Copy")
		.Create(renderer->Device.get());

	Bloom.BlurVertical = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Bloom.BlurVertical.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.Layout(Bloom.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("Bloom.BlurVertical")
		.Create(renderer->Device.get());

	Bloom.BlurHorizontal = GraphicsPipelineBuilder()
		.Cache(PipelineCache.get())
		.AddVertexShader(renderer->Shaders->Postprocess.VertexShader.get())
		.AddFragmentShader(renderer->Shaders->Bloom.BlurHorizontal.get())
		.AddDynamicState(VK_DYNAMIC_STATE_VIEWPORT)
		.AddDynamicState(VK_DYNAMIC_STATE_SCISSOR)
		.Layout(Bloom.PipelineLayout.get())
		.RenderPass(Postprocess.RenderPass.get())
		.DebugName("Bloom.BlurHorizontal")
		.Create(renderer->Device.get());
}
