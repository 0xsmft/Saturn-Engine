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
#include "Renderer.h"

#include "VulkanDebug.h"
#include "DescriptorSet.h"
#include "Shader.h"
#include "Framebuffer.h"
#include "PipelineCache.h"

#include "Saturn/Core/Profiler.h"

namespace Saturn {

	//////////////////////////////////////////////////////////////////////////

	Renderer::Renderer()
	{
		SingletonStorage::AddSingleton<Renderer>( this );
	}

	Renderer::~Renderer()
	{
		SingletonStorage::RemoveSingleton<Renderer>( this );
	}

	void Renderer::Init()
	{
		// Create Sync objects.
		VkSemaphoreCreateInfo SemaphoreCreateInfo = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
		VkFenceCreateInfo     FenceCreateInfo = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
		FenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		m_FlightFences.resize( MAX_FRAMES_IN_FLIGHT );
		m_AcquireSemaphores.resize( MAX_FRAMES_IN_FLIGHT );

		m_SubmitSemaphores.resize( VulkanContext::Get()->GetSwapchain().GetImageCount() );

		for( auto i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
		{
			VK_CHECK( vkCreateFence( VulkanContext::Get()->GetDevice(), &FenceCreateInfo, nullptr, &m_FlightFences[ i ] ) );
		
			VK_CHECK( vkCreateSemaphore( VulkanContext::Get()->GetDevice(), &SemaphoreCreateInfo, nullptr, &m_AcquireSemaphores[ i ] ) );

			SetDebugUtilsObjectName( std::format( "Flight Fence {}", i ),
				( uint64_t ) m_FlightFences[ i ], VK_OBJECT_TYPE_FENCE );

			SetDebugUtilsObjectName( std::format( "Acquire Semaphore {}", i ),
				( uint64_t ) m_AcquireSemaphores[ i ], VK_OBJECT_TYPE_SEMAPHORE );
		}

		for( size_t i = 0; i < m_SubmitSemaphores.size(); ++i )
		{
			VK_CHECK( vkCreateSemaphore( VulkanContext::Get()->GetDevice(), &SemaphoreCreateInfo, nullptr, &m_SubmitSemaphores[ i ] ) );

			SetDebugUtilsObjectName( std::format( "Submit Semaphore {}", i ),
				( uint64_t ) m_SubmitSemaphores[ i ], VK_OBJECT_TYPE_SEMAPHORE );
		}

		uint32_t* pData = new uint32_t[ 1u * 1u ];
		std::memset( pData, 0, sizeof( uint32_t ) * 1u * 1u );

		// It's really a white texture...
		for( uint32_t i = 0; i < 1 * 1; ++i )
		{
			// Data format is 0xAARRGGBB aka BGRA, vulkan texture format will be RGBA
			pData[ i ] |= 0xFFFFFFFFu;
		}

		m_PinkTexture = Ref< Texture2D >::Create( ImageFormat::RGBA8, 1u, 1u, pData );
		m_PinkTexture->SetIsRendererTexture( true );

		m_PinkTextureCube = Ref< TextureCube >::Create( ImageFormat::BGRA8, 1u, 1u, pData );
		m_PinkTextureCube->SetIsRendererTexture( true );

		m_PinkTextureSourceAsset = Ref<TextureSourceAsset>::Create();
		m_PinkTextureSourceAsset->m_Texture = m_PinkTexture;

		delete[] pData;

		std::vector<VkDescriptorPoolSize> PoolSizes;
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_SAMPLER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000u );
		PoolSizes.emplace_back( VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000u );

		for( size_t i = 0llu; i < ( size_t )MAX_FRAMES_IN_FLIGHT; ++i )
		{
			m_RendererDescriptorPools[ i ] = Ref<DescriptorPool>::Create( PoolSizes, 100000u );

			m_CommandBuffers[ i ] = AllocateCommandBuffer( VK_COMMAND_BUFFER_LEVEL_PRIMARY );
		}
	}

	void Renderer::Terminate()
	{
		for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
		{
			vkDestroySemaphore( VulkanContext::Get()->GetDevice(), m_AcquireSemaphores[ i ], nullptr );
		
			m_RendererDescriptorSets[ i ] = nullptr;
			m_RendererDescriptorPools[ i ] = nullptr;
		}

		for( size_t i = 0; i < m_SubmitSemaphores.size(); ++i )
		{
			vkDestroySemaphore( VulkanContext::Get()->GetDevice(), m_SubmitSemaphores[ i ], nullptr );
		}

		for( size_t i = 0; i < m_FlightFences.size(); ++i )
		{
			vkDestroyFence( VulkanContext::Get()->GetDevice(), m_FlightFences[ i ], nullptr );
		}

#if !defined(SAT_DIST)
		m_ShaderReloadedCB.clear();
#endif

		m_FlightFences.clear();
		m_SubmitSemaphores.clear();
		m_AcquireSemaphores.clear();

		m_PinkTextureSourceAsset = nullptr;

		m_PinkTextureCube->SetForceTerminate( true );
		m_PinkTextureCube = nullptr;

		m_PinkTexture->SetForceTerminate( true );
		m_PinkTexture = nullptr;
	}

	void Renderer::SubmitFullscreenQuad(
		VkCommandBuffer CommandBuffer,
		Ref<Saturn::Pipeline> Pipeline,
		Ref<Material> material,
		Ref<IndexBuffer> IndexBuffer, Ref<VertexBuffer> VertexBuffer )
	{
		SAT_PF_EVENT();

		Pipeline->Bind( CommandBuffer );

		material->Bind( CommandBuffer, Pipeline->GetPipelineLayout(), {} );

		VertexBuffer->Bind( CommandBuffer );
		IndexBuffer->Bind( CommandBuffer );

		IndexBuffer->Draw( CommandBuffer );
	}

	void Renderer::SubmitFullscreenQuad2( VkCommandBuffer CommandBuffer, Ref<Saturn::Pipeline> Pipeline, Ref<Material> material )
	{
		Pipeline->Bind( CommandBuffer );
		material->Bind( CommandBuffer, Pipeline->GetPipelineLayout(), {} );

		vkCmdDraw( CommandBuffer, 3, 1, 0, 0 );
	}

	void Renderer::SubmitFullscreenQuadPushConst(
		VkCommandBuffer CommandBuffer, 
		Ref<Saturn::Pipeline> Pipeline, 
		Ref<Material> material, 
		Ref<IndexBuffer> IndexBuffer, 
		Ref<VertexBuffer> VertexBuffer, 
		Buffer PushConstData )
	{
		SAT_PF_EVENT();

		Pipeline->Bind( CommandBuffer );

		SAT_CORE_ASSERT( PushConstData.Data );

		vkCmdPushConstants( CommandBuffer, Pipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, ( uint32_t ) PushConstData.Size, PushConstData.Data );

		material->Bind( CommandBuffer, Pipeline->GetPipelineLayout(), {} );

		VertexBuffer->Bind( CommandBuffer );
		IndexBuffer->Bind( CommandBuffer );

		IndexBuffer->Draw( CommandBuffer );
	}

	void Renderer::BeginRenderPass( VkCommandBuffer CommandBuffer, Pass& rPass )
	{
	}

	void Renderer::EndRenderPass( VkCommandBuffer CommandBuffer )
	{
		vkCmdEndRenderPass( CommandBuffer );
	}

	void Renderer::RenderMeshWithoutMaterial(
		VkCommandBuffer CommandBuffer,
		Ref<Saturn::Pipeline> Pipeline,
		Ref<StaticMesh> mesh,
		Ref<Material> material,
		Ref<UniformBufferSet> ubSet,
		Ref<StorageBufferSet> sbSet,
		uint32_t count,
		Ref<VertexBuffer> transformVB, uint32_t TransformOffset,
		uint32_t SubmeshIndex,
		Buffer additionalData )
	{
		SAT_PF_EVENT();

		Buffer PushConstant;
		PushConstant.Allocate( additionalData.Size );
		if( additionalData.Size > 0 )
			PushConstant.Write( additionalData.Data, additionalData.Size, 0 );

		{
			mesh->GetVertexBuffer()->Bind( CommandBuffer );

			VkDeviceSize offset[ 1 ] = { TransformOffset };
			transformVB->Bind( CommandBuffer, 1, offset );

			mesh->GetIndexBuffer()->Bind( CommandBuffer );

			Pipeline->Bind( CommandBuffer );

			if( PushConstant.Size > 0 )
			{
				vkCmdPushConstants( CommandBuffer, Pipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, ( uint32_t ) PushConstant.Size, PushConstant.Data );
			}

			std::vector<std::vector<VkWriteDescriptorSet>> externalWds;
			if( ubSet )
			{
				externalWds = GetUniformBufferWriteDescriptors( ubSet, material );
				if( sbSet )
				{
					const auto& StorageWriteDescriptors = GetStorageBufferWriteDescriptors( sbSet, material );

					for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT && StorageWriteDescriptors.size(); ++i )
					{
						// Add StorageWriteDescriptors onto wds
						externalWds[ i ].reserve( externalWds[ i ].size() + StorageWriteDescriptors[ i ].size() );
						externalWds[ i ].insert( externalWds[ i ].end(), StorageWriteDescriptors[ i ].begin(), StorageWriteDescriptors[ i ].end() );
					}
				}
			}

			material->Bind( CommandBuffer, Pipeline->GetPipelineLayout(), externalWds );

			auto& rSubmesh = mesh->Submeshes()[ SubmeshIndex ];
			vkCmdDrawIndexed( CommandBuffer, rSubmesh.IndexCount, count, rSubmesh.BaseIndex, rSubmesh.BaseVertex, 0 );
		}

		PushConstant.Free();
	}

	void Renderer::RenderDynamicMeshWithoutMaterial(
		VkCommandBuffer CommandBuffer,
		Ref<Saturn::Pipeline> Pipeline,
		Ref<SkeletalMesh> mesh,
		Ref<Material> material,
		Ref<UniformBufferSet> ubSet,
		Ref<StorageBufferSet> sbSet,
		uint32_t count,
		Ref<VertexBuffer> transformVB, uint32_t TransformOffset,
		uint32_t SubmeshIndex,
		uint32_t boneOffset, Ref<Material> set2Material, Buffer additionalData )
	{
		SAT_PF_EVENT();

		Buffer PushConstant;
		PushConstant.Allocate( additionalData.Size + sizeof( uint32_t ) );
		if( additionalData.Size > 0 )
			PushConstant.Write( additionalData.Data, additionalData.Size, 0 );

		PushConstant.Write( &boneOffset, sizeof( uint32_t ), ( uint32_t ) additionalData.Size );

		{
			mesh->GetVertexBuffer()->Bind( CommandBuffer );

			VkDeviceSize offset[ 1 ] = { TransformOffset };
			transformVB->Bind( CommandBuffer, 1, offset );

			mesh->GetBoneVertexBuffer()->Bind( CommandBuffer, 2 );

			mesh->GetIndexBuffer()->Bind( CommandBuffer );

			Pipeline->Bind( CommandBuffer );

			if( PushConstant.Size > 0 )
			{
				vkCmdPushConstants( CommandBuffer, Pipeline->GetPipelineLayout(), VK_SHADER_STAGE_VERTEX_BIT, 0, ( uint32_t ) PushConstant.Size, PushConstant.Data );
			}

			std::vector<std::vector<VkWriteDescriptorSet>> externalWds;
			if( ubSet )
			{
				externalWds = GetUniformBufferWriteDescriptors( ubSet, material );
				if( sbSet )
				{
					const auto& StorageWriteDescriptors = GetStorageBufferWriteDescriptors( sbSet, material );

					for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT && StorageWriteDescriptors.size(); ++i )
					{
						// Add StorageWriteDescriptors onto wds
						externalWds[ i ].reserve( externalWds[ i ].size() + StorageWriteDescriptors[ i ].size() );
						externalWds[ i ].insert( externalWds[ i ].end(), StorageWriteDescriptors[ i ].begin(), StorageWriteDescriptors[ i ].end() );
					}
				}
			}

			material->Update( externalWds );

			// Descriptor set 0, for material texture data.
			// Descriptor set 1, for environment data.
			std::array<VkDescriptorSet, 2> DescriptorSets = {
				material->GetDescriptorSet( m_FrameInFlightIndex ),
				set2Material->GetDescriptorSet( m_FrameInFlightIndex )
			};

			vkCmdBindDescriptorSets( CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
				Pipeline->GetPipelineLayout(), 0, ( uint32_t ) DescriptorSets.size(), DescriptorSets.data(), 0, nullptr );

			auto& rSubmesh = mesh->Submeshes()[ SubmeshIndex ];
			vkCmdDrawIndexed( CommandBuffer, rSubmesh.IndexCount, count, rSubmesh.BaseIndex, rSubmesh.BaseVertex, 0 );
		}

		PushConstant.Free();
	}

	const std::vector<std::vector<VkWriteDescriptorSet>>& Renderer::GetStorageBufferWriteDescriptors( Ref<StorageBufferSet>& rStorageBufferSet, Ref<Material>& rMaterial )
	{
		SAT_PF_EVENT();

		Ref<Shader> shader = rMaterial->GetShader();
		auto shaderHash = shader->GetShaderHash();

		if( m_StorageBufferSets.find( rStorageBufferSet.Get() ) != m_StorageBufferSets.end() )
		{
			const auto& shaderMap = m_StorageBufferSets[ rStorageBufferSet.Get() ];

			if( shaderMap.find( shaderHash ) != shaderMap.end() )
			{
				const auto& wd = shaderMap.at( shaderHash );
				return wd;
			}
		}

		// Does not exist, add and create.
		auto* pDescriptorSet = shader->GetShaderDescriptorSetTemplates( 0 );

		for( auto&& [binding, sb] : pDescriptorSet->StorageBuffers )
		{
			auto& wd = m_StorageBufferSets[ rStorageBufferSet.Get() ][ shaderHash ];
			wd.resize( MAX_FRAMES_IN_FLIGHT );

			for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
			{
				Ref<StorageBuffer> ub = rStorageBufferSet->Get( 0u, binding, ( uint32_t ) i );

				VkWriteDescriptorSet wds = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
				wds.descriptorCount = 1;
				wds.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
				wds.pBufferInfo = &ub->GetBufferInfo();
				wds.dstBinding = ub->GetBinding();
				// We don't know the descriptor set yet so we don't set it. It will be updated when we bind the material.

				wd[ i ].push_back( wds );
			}
		}

		return m_StorageBufferSets[ rStorageBufferSet.Get() ][ shaderHash ];
	}

	const std::vector<std::vector<VkWriteDescriptorSet>>& Renderer::GetUniformBufferWriteDescriptors( Ref<UniformBufferSet>& rUniformBufferSet, Ref<Material>& rMaterial )
	{
		Ref<Shader> shader = rMaterial->GetShader();
		auto shaderHash = shader->GetShaderHash();

		if( m_UniformBufferSets.find( rUniformBufferSet.Get() ) != m_UniformBufferSets.end() )
		{
			const auto& shaderMap = m_UniformBufferSets[ rUniformBufferSet.Get() ];

			if( shaderMap.find( shaderHash ) != shaderMap.end() )
			{
				const auto& wd = shaderMap.at( shaderHash );
				return wd;
			}
		}

		// Does not exist, add and create.
		auto* pDescriptorSet = shader->GetShaderDescriptorSetTemplates( 0 );

		for( auto&& [binding, sb] : pDescriptorSet->UniformBuffers )
		{
			auto& wd = m_UniformBufferSets[ rUniformBufferSet.Get() ][ shaderHash ];
			wd.resize( MAX_FRAMES_IN_FLIGHT );

			for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
			{
				Ref<UniformBuffer> ub = rUniformBufferSet->Get( 0u, binding, ( uint32_t ) i );

				VkWriteDescriptorSet wds = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
				wds.descriptorCount = 1;
				wds.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
				wds.pBufferInfo = &ub->GetBufferInfo();
				wds.dstBinding = ub->GetBinding();
				// We don't know the descriptor set yet so we don't set it. It will be updated when we bind the material.

				wd[ i ].push_back( wds );
			}
		}

		return m_UniformBufferSets[ rUniformBufferSet.Get() ][ shaderHash ];
	}

	void Renderer::SubmitMesh(
		VkCommandBuffer CommandBuffer, 
		Ref< Saturn::Pipeline > Pipeline, 
		Ref< StaticMesh > mesh,
		Ref<StorageBufferSet>& rStorageBufferSet, 
		Ref<UniformBufferSet> uniformBufferSet, 
		Ref< MaterialRegistry > materialRegistry,
		uint32_t SubmeshIndex, 
		uint32_t instanceCount,
		Ref<VertexBuffer> transformData, 
		uint32_t transformOffset,
		Ref<PipelineCache> pipelineCache )
	{
		SAT_PF_EVENT();

		Submesh& rSubmesh = mesh->Submeshes()[ SubmeshIndex ];
		SAT_CORE_ASSERT( rSubmesh.MaterialIndex < materialRegistry->GetMaterialAssets().size(), "MaterialIndex is too big for the number of MaterialAssets!" );
		auto& rMaterialAsset = materialRegistry->GetMaterialAssets()[ rSubmesh.MaterialIndex ];
		Ref<Material> mat = rMaterialAsset->GetMaterial();

		VkDeviceSize transformOffsets[ 1 ] = { transformOffset };

		mesh->GetVertexBuffer()->Bind( CommandBuffer );
		transformData->Bind( CommandBuffer, 1, transformOffsets );

		mesh->GetIndexBuffer()->Bind( CommandBuffer );
		auto pipeline = pipelineCache->GetPipeline( mat->GetShader()->GetShaderHash() );
		pipeline = Pipeline;
		SAT_CORE_ASSERT( pipeline, "Pipeline not found in PipelineCache!" );
		pipeline->Bind( CommandBuffer );

		{
			auto wds = GetUniformBufferWriteDescriptors( uniformBufferSet, mat );
			if( rStorageBufferSet )
			{
				const auto& StorageWriteDescriptors = GetStorageBufferWriteDescriptors( rStorageBufferSet, mat );

				for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
				{
					// Add StorageWriteDescriptors onto wds
					wds[ i ].reserve( wds[ i ].size() + StorageWriteDescriptors[ i ].size() );
					wds[ i ].insert( wds[ i ].end(), StorageWriteDescriptors[ i ].begin(), StorageWriteDescriptors[ i ].end() );
				}
			}

			rMaterialAsset->RT_Update( wds );

			VkDescriptorSet Set = rMaterialAsset->GetMaterial()->GetDescriptorSet( m_FrameInFlightIndex );

			vkCmdPushConstants( CommandBuffer, pipeline->GetPipelineLayout(), VK_SHADER_STAGE_FRAGMENT_BIT, 0, ( uint32_t ) rMaterialAsset->GetPushConstantData().Size, rMaterialAsset->GetPushConstantData().Data );

			// Descriptor set 0, for material texture data.
			// Descriptor set 1, for environment data.
			std::array<VkDescriptorSet, 2> DescriptorSets = {
				Set,
				m_RendererDescriptorSets[ m_FrameInFlightIndex ]
			};

			vkCmdBindDescriptorSets( CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
				pipeline->GetPipelineLayout(), 0, ( uint32_t ) DescriptorSets.size(), DescriptorSets.data(), 0, nullptr );

			vkCmdDrawIndexed( CommandBuffer, rSubmesh.IndexCount, instanceCount, rSubmesh.BaseIndex, rSubmesh.BaseVertex, 0 );
		}
	}

	void Renderer::SubmitDynamicMesh( VkCommandBuffer CommandBuffer, Ref<Saturn::Pipeline> Pipeline, Ref<SkeletalMesh> mesh, Ref<StorageBufferSet>& rStorageBufferSet, Ref<UniformBufferSet> rUniformBufferSet, Ref< MaterialRegistry > materialRegistry, uint32_t SubmeshIndex, uint32_t count, Ref<VertexBuffer> transformData, uint32_t transformOffset, uint32_t boneOffset, Ref<Material> dynamicMeshMaterial )
	{
		SAT_PF_EVENT();

		VkDeviceSize transformOffsets[ 1 ] = { transformOffset };

		// 0 - Mesh Vertex Data
		mesh->GetVertexBuffer()->Bind( CommandBuffer );
		// 1 - Transform Instance data
		transformData->Bind( CommandBuffer, 1, transformOffsets );
		// 2 - Mesh Bone Data
		mesh->GetBoneVertexBuffer()->Bind( CommandBuffer, 2 );

		mesh->GetIndexBuffer()->Bind( CommandBuffer );
		Pipeline->Bind( CommandBuffer );

		{
			Submesh& rSubmesh = mesh->Submeshes()[ SubmeshIndex ];
			auto& rMaterialAsset = materialRegistry->GetMaterialAssets()[ rSubmesh.MaterialIndex ];
			Ref<Material> mat = rMaterialAsset->GetMaterial();

			auto wds = GetUniformBufferWriteDescriptors( rUniformBufferSet, mat );
			if( rStorageBufferSet )
			{
				const auto& StorageWriteDescriptors = GetStorageBufferWriteDescriptors( rStorageBufferSet, mat );

				for( size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
				{
					// Add StorageWriteDescriptors onto wds
					wds[ i ].reserve( wds[ i ].size() + StorageWriteDescriptors[ i ].size() );
					wds[ i ].insert( wds[ i ].end(), StorageWriteDescriptors[ i ].begin(), StorageWriteDescriptors[ i ].end() );
				}
			}

			rMaterialAsset->RT_Update( wds );

			// Bone index vertex push const
			vkCmdPushConstants( 
				CommandBuffer, 
				Pipeline->GetPipelineLayout(), 
				VK_SHADER_STAGE_VERTEX_BIT, 
				0, 
				sizeof( uint32_t ), 
				&boneOffset 
			);

			// Material data push const, fragment
			vkCmdPushConstants(
				CommandBuffer,
				Pipeline->GetPipelineLayout(),
				VK_SHADER_STAGE_FRAGMENT_BIT,
				16, // This offset is really really retarded... In the shader the offset of the first element is 16, when I remove the offset Vulkan complains saying that it overlaps, but when I set it to 16 it works... WTF
				( uint32_t ) rMaterialAsset->GetPushConstantData().Size,
				rMaterialAsset->GetPushConstantData().Data 
			);

			VkDescriptorSet Set = rMaterialAsset->GetMaterial()->GetDescriptorSet( m_FrameInFlightIndex );

			// Descriptor set 0, for material texture data.
			// Descriptor set 1, for environment data.
			// Descriptor set 2, bone vertex buffer data.
			std::array<VkDescriptorSet, 3> DescriptorSets = {
				Set,
				m_RendererDescriptorSets[ m_FrameInFlightIndex ],
				dynamicMeshMaterial->GetDescriptorSet( m_FrameInFlightIndex )
			};

			vkCmdBindDescriptorSets( CommandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
				Pipeline->GetPipelineLayout(), 0, ( uint32_t ) DescriptorSets.size(), DescriptorSets.data(), 0, nullptr );

			vkCmdDrawIndexed( CommandBuffer, rSubmesh.IndexCount, count, rSubmesh.BaseIndex, rSubmesh.BaseVertex, 0 );
		}
	}

	void Renderer::SetSceneEnvironment( 
		Ref<Image2D> ShadowMap, 
		const EnvironmentMap& rEnvironment, 
		Ref<Texture2D> BRDF, 
		Ref<Image2D> CloudShadowMap, 
		Ref<Image2D> AmbientOcclusion )
	{
		SAT_PF_EVENT();

		Ref<Shader> shader = ShaderLibrary::Get().Find( "shader_new" );

		m_RendererDescriptorSets[ m_FrameInFlightIndex ] = shader->AllocateDescriptorSet( 1, true );

		shader->WriteDescriptor( "u_ShadowMap", ShadowMap->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
		shader->WriteDescriptor( "u_BRDFLUTTexture", BRDF->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
		shader->WriteDescriptor( "u_CloudShadowMap", CloudShadowMap->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );

		shader->WriteDescriptor( "u_AOTexture", 
			AmbientOcclusion ? AmbientOcclusion->GetDescriptorInfo() : m_PinkTexture->GetDescriptorInfo(), 
			m_RendererDescriptorSets[ m_FrameInFlightIndex ] );

		if( rEnvironment.RadianceMap && rEnvironment.IrradianceMap )
		{
			shader->WriteDescriptor( "u_EnvRadianceTex", rEnvironment.RadianceMap->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
			shader->WriteDescriptor( "u_EnvIrradianceTex", rEnvironment.IrradianceMap->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
		}
		else
		{
			shader->WriteDescriptor( "u_EnvRadianceTex", m_PinkTextureCube->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
			shader->WriteDescriptor( "u_EnvIrradianceTex", m_PinkTextureCube->GetDescriptorInfo(), m_RendererDescriptorSets[ m_FrameInFlightIndex ] );
		}
	}

	VkCommandBuffer Renderer::AllocateCommandBuffer( VkCommandPool CommandPool )
	{
		VkCommandBufferAllocateInfo AllocateInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
		AllocateInfo.commandPool = VulkanContext::Get()->GetCommandPool();
		AllocateInfo.commandBufferCount = 1;
		AllocateInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

		VkCommandBuffer CommandBuffer;
		VK_CHECK( vkAllocateCommandBuffers( VulkanContext::Get()->GetDevice(), &AllocateInfo, &CommandBuffer ) );

		VkCommandBufferBeginInfo CommandPoolBeginInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		CommandPoolBeginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

		VK_CHECK( vkBeginCommandBuffer( CommandBuffer, &CommandPoolBeginInfo ) );

		return CommandBuffer;
	}

	VkCommandBuffer Renderer::AllocateCommandBuffer( VkCommandBufferLevel CmdLevel )
	{
		VkCommandBufferAllocateInfo AllocateInfo = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
		AllocateInfo.commandPool = VulkanContext::Get()->GetCommandPool();
		AllocateInfo.commandBufferCount = 1;
		AllocateInfo.level = CmdLevel;

		VkCommandBuffer CommandBuffer;
		VK_CHECK( vkAllocateCommandBuffers( VulkanContext::Get()->GetDevice(), &AllocateInfo, &CommandBuffer ) );

		return CommandBuffer;
	}

	void Renderer::BeginFrame()
	{
		SAT_PF_EVENT();

		const VkDevice LogicalDevice = VulkanContext::Get()->GetDevice();

		m_BeginFrameTimer.Reset();

#if !defined(SAT_DIST)
		if( m_PendingShaderReloads.size() )
		{
			for( const std::string& rName : m_PendingShaderReloads )
			{
				for( auto& rFunction : m_ShaderReloadedCB )
					rFunction( rName );
			}

			m_PendingShaderReloads.clear();
		}
#endif

		// ^^^ cleanup from last frame
		// Actual Begin frame vvvv

		// Wait for last frame.
		VK_CHECK( vkWaitForFences( LogicalDevice, 1, &m_FlightFences[ m_FrameInFlightIndex ], VK_TRUE, UINT32_MAX ) );

		VK_CHECK( vkResetDescriptorPool( LogicalDevice, m_RendererDescriptorPools[ m_FrameInFlightIndex ]->GetVulkanPool(), 0 ) );

		VK_CHECK( vkResetCommandBuffer( m_CommandBuffers[ m_FrameInFlightIndex ], 0u ) );

		VulkanContext::Get()->CleanupResources( Passkey<Renderer>() );

		// Acquire next image.
		uint32_t ImageIndex = UINT32_MAX;
		VulkanContext::Get()->GetSwapchain().AcquireNextImage( UINT32_MAX, m_AcquireSemaphores[ m_FrameInFlightIndex ], VK_NULL_HANDLE, &ImageIndex );

		m_ImageIndex = ImageIndex;

		SAT_CORE_ASSERT( ImageIndex != UINT32_MAX );

		m_BeginFrameTime = m_BeginFrameTimer.ElapsedMilliseconds();

		// Start the command buffer
		VkCommandBufferBeginInfo cmdBufferBeginInfo{ VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
		VK_CHECK( vkBeginCommandBuffer( m_CommandBuffers[ m_FrameInFlightIndex ], &cmdBufferBeginInfo ) );
	}

	void Renderer::EndFrame()
	{
		SAT_PF_EVENT();

		m_EndFrameTimer.Reset();

		const VkDevice LogicalDevice = VulkanContext::Get()->GetDevice();

		VK_CHECK( vkEndCommandBuffer( m_CommandBuffers[ m_FrameInFlightIndex ] ) );

		// Rendering Queue
		const VkPipelineStageFlags WaitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

		VkSubmitInfo SubmitInfo = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
		SubmitInfo.commandBufferCount = 1;
		SubmitInfo.pCommandBuffers = &m_CommandBuffers[ m_FrameInFlightIndex ];
		SubmitInfo.pWaitDstStageMask = &WaitStage;

		// SIGNAL the SubmitSemaphore
		SubmitInfo.pSignalSemaphores = &m_SubmitSemaphores[ m_ImageIndex ];
		SubmitInfo.signalSemaphoreCount = 1;

		// WAIT for AcquireSemaphore
		SubmitInfo.pWaitSemaphores = &m_AcquireSemaphores[ m_FrameInFlightIndex ];
		SubmitInfo.waitSemaphoreCount = 1;

		VK_CHECK( vkResetFences( LogicalDevice, 1, &m_FlightFences[ m_FrameInFlightIndex ] ) );

		// Use current fence to be signaled.
		VK_CHECK( vkQueueSubmit( VulkanContext::Get()->GetGraphicsQueue(), 1, &SubmitInfo, m_FlightFences[ m_FrameInFlightIndex ] ) );

		// Present info.
		VkPresentInfoKHR PresentInfo = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
		PresentInfo.pSwapchains = &VulkanContext::Get()->GetSwapchain().GetSwapchain();
		PresentInfo.swapchainCount = 1;
		PresentInfo.pImageIndices = &m_ImageIndex;

		// WAIT for SubmitSemaphore
		PresentInfo.pWaitSemaphores = &m_SubmitSemaphores[ m_ImageIndex ];
		PresentInfo.waitSemaphoreCount = 1;

		{
			SAT_PF_EVENT_N( "Saturn::Renderer::QueuePresent" );

			m_QueuePresentTimer.Reset();

			VulkanContext::Get()->LockQueue();
			VkResult Result = vkQueuePresentKHR( VulkanContext::Get()->GetGraphicsQueue(), &PresentInfo );
			VulkanContext::Get()->UnlockQueue();

			if( Result == VK_ERROR_OUT_OF_DATE_KHR )
			{
				SAT_CORE_INFO( "Result was VK_ERROR_OUT_OF_DATE_KHR, Swapchain will be re-created!" );

				VulkanContext::Get()->GetSwapchain().Recreate();

				PresentInfo.pSwapchains = &VulkanContext::Get()->GetSwapchain().GetSwapchain();

				VulkanContext::Get()->LockQueue();
				VK_CHECK( vkQueuePresentKHR( VulkanContext::Get()->GetGraphicsQueue(), &PresentInfo ) );
				VulkanContext::Get()->UnlockQueue();
			}

			m_QueuePresentTime = m_QueuePresentTimer.ElapsedMilliseconds();
		}

		m_EndFrameTime = ( m_EndFrameTimer.ElapsedMilliseconds() + m_QueuePresentTime );

		// Clear storage buffer sets. Reallocated next frame.
		// Not ideal but for now we will do this as in the LightCulling pass we resize the buffer every frame meaning we have to update our cache.
		m_StorageBufferSets.clear();
		m_UniformBufferSets.clear();

		// Move on to the next frame in flight index.
		m_FrameInFlightIndex = ( m_FrameInFlightIndex + 1 ) % MAX_FRAMES_IN_FLIGHT;
	}

	std::pair< Ref<VertexBuffer>, Ref<IndexBuffer> > Renderer::CreateFullscreenQuad()
	{
		Ref<VertexBuffer> vertex = nullptr;
		Ref<IndexBuffer> index = nullptr;

		struct QuadVertex
		{
			glm::vec3 Position;
			glm::vec2 TexCoord;
		};

		constexpr float kXCoord = -1;
		constexpr float kYCoord = -1;

		constexpr float kWidth = 2, kHeight = 2;

		QuadVertex* pTemporaryData = new QuadVertex[ 4 ];

		pTemporaryData[ 0 ].Position = glm::vec3( kXCoord, kYCoord, 0.0f );
		pTemporaryData[ 0 ].TexCoord = glm::vec2( 0, 0 );

		pTemporaryData[ 1 ].Position = glm::vec3( kXCoord + kWidth, kYCoord, 0.0f );
		pTemporaryData[ 1 ].TexCoord = glm::vec2( 1, 0 );

		pTemporaryData[ 2 ].Position = glm::vec3( kXCoord + kWidth, kYCoord + kHeight, 0.0f );
		pTemporaryData[ 2 ].TexCoord = glm::vec2( 1, 1 );

		pTemporaryData[ 3 ].Position = glm::vec3( kXCoord, kYCoord + kHeight, 0.0f );
		pTemporaryData[ 3 ].TexCoord = glm::vec2( 0, 1 );

		vertex = Ref<VertexBuffer>::Create( pTemporaryData, 4 * sizeof( QuadVertex ) );

		uint32_t indices[ 6 ] = { 0, 1, 2,
								  2, 3, 0, };

		index = Ref<IndexBuffer>::Create( indices, 6 * sizeof( uint32_t ) );

		delete[] pTemporaryData;

		return { vertex, index };
	}

#if !defined(SAT_DIST)
	void Renderer::AddShaderReloadCB( const std::function<void( const std::string& )>& rFunc )
	{
		m_ShaderReloadedCB.push_back( rFunc );
	}

	void Renderer::OnShaderReloaded( const std::string& rName )
	{
		m_PendingShaderReloads.push_back( rName );
	}

	void Renderer::AddShaderReference( UUID Hash )
	{
		m_ShaderReferences[ Hash ] = { .Hash = Hash };
	}

	void Renderer::RemoveShaderReference( UUID Hash )
	{
		m_ShaderReferences.erase( Hash );
	}

	void Renderer::ClearShaderReferences()
	{
		m_ShaderReferences.clear();
	}

	void Renderer::RemovePipelineReferenceFromShaderRef( UUID Hash, Pipeline* pPipeline )
	{
		const auto itr = m_ShaderReferences.find( Hash );
		if( itr != m_ShaderReferences.end() )
		{
			auto& rPipelines = itr->second.Pipelines;

			const auto pipelineItr = std::find( rPipelines.begin(), rPipelines.end(), pPipeline );
			if( pipelineItr != rPipelines.end() )
			{
				rPipelines.erase( pipelineItr );
			}
		}
	}

	void Renderer::RemoveMaterialReferenceFromShaderRef( UUID Hash, Material* pMaterial )
	{
		const auto itr = m_ShaderReferences.find( Hash );
		if( itr != m_ShaderReferences.end() )
		{
			auto& rMaterials = itr->second.Materials;

			const auto materialItr = std::find( rMaterials.begin(), rMaterials.end(), pMaterial );
			if( materialItr != rMaterials.end() )
			{
				rMaterials.erase( materialItr );
			}
		}
	}

	ShaderReference& Renderer::FindOrCreateShaderReference( UUID Hash )
	{
		return m_ShaderReferences[ Hash ];
	}
#endif

}
