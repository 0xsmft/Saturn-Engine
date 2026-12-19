/********************************************************************************************
*                                                                                           *
*                                                                                           *
*                                                                                           *
* MIT License                                                                               *
*                                                                                           *
* Copyright (c) 2020 - 2026 0xsmft https://0xsmft.dev                                       *
*                                                                                           *
* Permission is hereby granted, free of charge, to any person obtaining a copy              *
* of this software and associated documentation files (the "Software"), to deal             *
* in the Software without restriction, including without limitation the rights              *
* to use, copy, modify, merge, publish, distribute, sublicense, and/or sell                 *
* copies of the Software, and to permit persons to whom the Software is                     *
* furnished to do so, subject to the following conditions:                                  *
*                                                                                           *
* The above copyright notice and this permission notice shall be included in all            *
* copies or substantial portions of the Software.                                           *
*                                                                                           *
* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR                *
* IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,                  *
* FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE               *
* AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER                    *
* LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,             *
* OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE             *
* SOFTWARE.                                                                                 *
*********************************************************************************************
*/

#include "sppch.h"
#include "Layer.h"

#include "Saturn/Core/App.h"
#include "Saturn/Core/EngineSettings.h"

#include "Saturn/ImGui/Styles.h"
#include "Saturn/Vulkan/VulkanContext.h"
#include "Saturn/Vulkan/Renderer.h"
#include "Saturn/Vulkan/VulkanDebug.h"

#if !defined(SAT_DIST)

#include <imgui.h>
#include <imgui_internal.h>
#include <backends/imgui_impl_vulkan.h>
#include <backends/imgui_impl_ruby.h>

#include "ImGuizmo/ImGuizmo.h"
#endif

#include <Saturn/Core/Ruby/RubyWindow.h>

#if !defined(SAT_DIST)
#include "Saturn/ImGui/EmbededFonts/NotoSansAll.embed"
#include "Saturn/ImGui/EmbededFonts/NotoSansMono.embed"
#include "Saturn/ImGui/EmbededFonts/Atkinson.embed"
#endif

namespace Saturn {
	
	//////////////////////////////////////////////////////////////////////////

	ImGuiLayer::ImGuiLayer()
	{
	}

	ImGuiLayer::~ImGuiLayer()
	{
	}

	void ImGuiLayer::LoadFonts()
	{
#if !defined(SAT_DIST)
		ImGuiIO& rIO = ImGui::GetIO();
		switch( EngineSettings::Get().GetEditorFont() )
		{
			default:
			case EditorFont::NotoSans:
			{
				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GNotoSansRegularEmbedded, sizeof( GNotoSansRegularEmbedded ), 18.0f, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );
				rIO.FontDefault = rIO.Fonts->Fonts.back();

				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GNotoSansBoldEmbedded, sizeof( GNotoSansBoldEmbedded ), 18.0f, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );

				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GNotoSansItalicEmbedded, sizeof( GNotoSansItalicEmbedded ), 18.0f, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );
			} break;

			case EditorFont::Atkinson:
			{
				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GAtkinsonHyperlegibleNextRegularEmbedded, sizeof( GAtkinsonHyperlegibleNextRegularEmbedded ), 20.0f );
				rIO.FontDefault = rIO.Fonts->Fonts.back();

				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GAtkinsonHyperlegibleNextBoldEmbedded, sizeof( GAtkinsonHyperlegibleNextBoldEmbedded ), 20.0f );

				rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GAtkinsonHyperlegibleNextItalicEmbedded, sizeof( GAtkinsonHyperlegibleNextItalicEmbedded ), 20.0f );
			} break;

			case EditorFont::MapleFont:
			{
				rIO.Fonts->AddFontFromFileTTF( "content/Fonts/MAPLE/MAPLEMONO-NF-CN-REGULAR.TTF", 18.0F, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );
				rIO.Fonts->AddFontFromFileTTF( "content/Fonts/MAPLE/MAPLEMONO-NF-CN-BOLD.TTF", 18.0F, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );
				rIO.Fonts->AddFontFromFileTTF( "content/Fonts/MAPLE/MAPLEMONO-NF-CN-ITALIC.TTF", 18.0F, nullptr, rIO.Fonts->GetGlyphRangesCyrillic() );
			} break;
		}

		rIO.Fonts->AddFontFromMemoryTTF( ( void* ) GNotoSansMonoRegularEmbedded, sizeof( GNotoSansMonoRegularEmbedded ), 18.0f );
#endif
	}

	void ImGuiLayer::OnAttach( void )
	{
#if !defined(SAT_DIST)
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();

		ImGuiIO& rIO = ImGui::GetIO();

		rIO.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
		rIO.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
		rIO.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

		// When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
		{
			ImGuiStyle& rStyle = ImGui::GetStyle();
			rStyle.WindowRounding = 0.0f;
			rStyle.Colors[ ImGuiCol_WindowBg ].w = 1.0f;
		}

		Styles::Dark();

		ImGui_ImplRuby_InitForVulkan( Application::Get()->GetWindow() );

		// Create ImGui Descriptor Pool
		{
			std::vector< VkDescriptorPoolSize > PoolSizes;

			PoolSizes.push_back( { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000u } );
			PoolSizes.push_back( { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000u } );
			PoolSizes.push_back( { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000u } );
			PoolSizes.push_back( { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000u } );
			PoolSizes.push_back( { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000u } );

			VkDescriptorPoolCreateInfo PoolCreateInfo = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
			PoolCreateInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
			PoolCreateInfo.maxSets = 1000u;
			PoolCreateInfo.poolSizeCount = ( uint32_t ) PoolSizes.size();
			PoolCreateInfo.pPoolSizes = PoolSizes.data();

			VK_CHECK( vkCreateDescriptorPool( VulkanContext::Get()->GetDevice(), &PoolCreateInfo, nullptr, &m_DescriptorPool ) );

			SetDebugUtilsObjectName( "ImGuiDescriptorPool", ( uint64_t ) m_DescriptorPool, VK_OBJECT_TYPE_DESCRIPTOR_POOL );
		}
		
		ImGui_ImplVulkan_InitInfo ImGuiInitInfo = {};
		ImGuiInitInfo.Instance = VulkanContext::Get()->GetInstance();
		ImGuiInitInfo.PhysicalDevice = VulkanContext::Get()->GetPhysicalDevice();
		ImGuiInitInfo.Device = VulkanContext::Get()->GetDevice();
		ImGuiInitInfo.Queue = VulkanContext::Get()->GetGraphicsQueue();
		ImGuiInitInfo.DescriptorPool = m_DescriptorPool;
		ImGuiInitInfo.MinImageCount = 2u;
		ImGuiInitInfo.ImageCount = MAX_FRAMES_IN_FLIGHT;
		ImGuiInitInfo.MSAASamples = VulkanContext::Get()->GetMaxUsableMSAASamples();

		ImGuiInitInfo.CheckVkResultFn = _VkCheckResult;
		ImGuiInitInfo.CheckVkResultFn = []( VkResult Result )
		{
			if( Result == VK_SUBOPTIMAL_KHR )
				return;

			_VkCheckResult( Result );
		};

		ImGui_ImplVulkan_Init( &ImGuiInitInfo, VulkanContext::Get()->GetDefaultVulkanPass() );

		for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
		{
			m_CommandBuffers[ i ] = VulkanContext::Get()->CreateSubCommandBuffer();

			SetDebugUtilsObjectName( "ImGuiCmdBuffer", ( uint64_t ) m_CommandBuffers[ i ], VK_OBJECT_TYPE_COMMAND_BUFFER );
		}
#endif
	}

	void ImGuiLayer::OnDetach( void )
	{
#if !defined(SAT_DIST)
		ImGui_ImplVulkan_Shutdown();
		ImGui_ImplRuby_Shutdown();

		/*
		vkFreeCommandBuffers(
			VulkanContext::Get()->GetDevice(),
			VulkanContext::Get()->GetCommandPool(),
			m_CommandBuffers.size(), m_CommandBuffers.data() );
		*/

		vkDestroyDescriptorPool( VulkanContext::Get()->GetDevice(), m_DescriptorPool, nullptr );
		vkDestroyDescriptorSetLayout( VulkanContext::Get()->GetDevice(), m_DescriptorLayout, nullptr );

		m_DescriptorPool = nullptr;
		m_DescriptorLayout = nullptr;
#endif
	}

	void ImGuiLayer::Begin()
	{
#if !defined(SAT_DIST)
		ImGui_ImplVulkan_NewFrame();
		ImGui_ImplRuby_NewFrame();

		ImGui::NewFrame();
		ImGuizmo::BeginFrame();

		const VkCommandBuffer currentImGuiCmdBuffer = m_CommandBuffers[ Renderer::Get()->GetCurrentFrame() ];

		vkResetCommandBuffer( currentImGuiCmdBuffer, 0 );
#endif
	}

	void ImGuiLayer::End( VkCommandBuffer CommandBuffer )
	{
#if !defined(SAT_DIST)
		Swapchain& rSwapchain = VulkanContext::Get()->GetSwapchain();

		ImGui::Render();

		const VkExtent2D SwapchainExtent = rSwapchain.GetExtent();
		uint32_t WindowWidth = SwapchainExtent.width;
		uint32_t WindowHeight = SwapchainExtent.height;

		std::vector<VkClearValue> ClearColor;
		ClearColor.reserve( 2 );

		ClearColor.push_back( { .color = { { 0.1f, 0.1f, 0.1f, 1.0f } } } );
		ClearColor.push_back( { .depthStencil = { 1.0f, 0u } } );

		VkRenderPassBeginInfo RenderPassBeginInfo = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
		RenderPassBeginInfo.renderPass = VulkanContext::Get()->GetDefaultVulkanPass();
		RenderPassBeginInfo.framebuffer = rSwapchain.GetFramebuffers()[ Renderer::Get()->GetImageIndex() ];
		RenderPassBeginInfo.renderArea.offset = { 0, 0 };
		RenderPassBeginInfo.renderArea.extent = { WindowWidth, WindowHeight };
		RenderPassBeginInfo.clearValueCount = ( uint32_t ) ClearColor.size();
		RenderPassBeginInfo.pClearValues = ClearColor.data();

		// Begin swap chain pass
		CmdBeginDebugLabel( CommandBuffer, "Swap chain pass" );
		vkCmdBeginRenderPass( CommandBuffer, &RenderPassBeginInfo, VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS );

		VkCommandBufferInheritanceInfo inheritanceInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO };
		inheritanceInfo.renderPass = VulkanContext::Get()->GetDefaultVulkanPass();
		inheritanceInfo.framebuffer = RenderPassBeginInfo.framebuffer;

		VkCommandBufferBeginInfo cmdBufInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		cmdBufInfo.flags = VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
		cmdBufInfo.pInheritanceInfo = &inheritanceInfo;

		const VkCommandBuffer currentImGuiCmdBuffer = m_CommandBuffers[ Renderer::Get()->GetCurrentFrame() ];

		VK_CHECK( vkBeginCommandBuffer( currentImGuiCmdBuffer, &cmdBufInfo ) );

		VkViewport Viewport = {};
		Viewport.x = 0.0f;
		Viewport.y = 0.0f;
		Viewport.width = ( float ) WindowWidth;
		Viewport.height = ( float ) WindowHeight;
		Viewport.minDepth = 0.0f;
		Viewport.maxDepth = 1.0f;

		VkRect2D Scissor = { { 0, 0 }, { WindowWidth, WindowHeight } };

		vkCmdSetViewport( currentImGuiCmdBuffer, 0u, 1u, &Viewport );
		vkCmdSetScissor( currentImGuiCmdBuffer, 0u, 1u, &Scissor );

		ImGui_ImplVulkan_RenderDrawData( ImGui::GetDrawData(), currentImGuiCmdBuffer );

		VK_CHECK( vkEndCommandBuffer( currentImGuiCmdBuffer ) );

		vkCmdExecuteCommands( CommandBuffer, 1, &currentImGuiCmdBuffer );

		vkCmdEndRenderPass( CommandBuffer );
		CmdEndDebugLabel( CommandBuffer );

//		VK_CHECK( vkEndCommandBuffer( CommandBuffer ) );

		VulkanContext::Get()->LockQueue();
		ImGui::UpdatePlatformWindows();
		ImGui::RenderPlatformWindowsDefault();
		VulkanContext::Get()->UnlockQueue();
#endif
	}
}
