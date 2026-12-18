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

#pragma once

namespace Saturn {

	//
	// Same as the new vulkan pipeline stage flags.
	//
	// See VkPipelineStageFlagBits2
	//
	enum class PipelineStageFlag : uint64_t
	{
		VertexShader = 0x00000008ULL,
		FragmentShader = 0x00000080ULL,
		ColorAttachmentBit = 0x00000400ULL,
		ComputeShader = 0x00000800ULL,
		EarlyFragmentTests = 0x00000100ULL,
		LateFragmentTests = 0x00000200ULL,

		FragmentColorAttachemntComputeShader = FragmentShader | ColorAttachmentBit | ComputeShader
	};

	// Genuinely hate this so fucking much.
	constexpr PipelineStageFlag operator|( PipelineStageFlag lhs, PipelineStageFlag rhs ) noexcept
	{
		return static_cast< PipelineStageFlag >( static_cast< std::underlying_type_t<PipelineStageFlag> >( lhs ) | static_cast< std::underlying_type_t<PipelineStageFlag> >( rhs ) );
	}

	//
	// Same as the new shader access flags bits.
	//
	enum class ShaderAccessFlags : uint64_t
	{
		ShaderRead = 0x100000000ULL,
		ShaderReadStorage = 0x200000000ULL,
		ShaderWriteStorage = 0x400000000ULL,
		ColorAttachmentWrite = 0x00000100ULL,
		DepthStencilAttachmentWrite = 0x00000400ULL,

		ColorAttachmentWriteStorageWrite = ColorAttachmentWrite | ShaderWriteStorage,
		ShaderReadWriteSampledStorage = ShaderRead | ShaderReadStorage | ShaderWriteStorage,
	};

	// Genuinely hate this so fucking much.
	constexpr ShaderAccessFlags operator|( ShaderAccessFlags lhs, ShaderAccessFlags rhs ) noexcept
	{
		return static_cast< ShaderAccessFlags >( static_cast< std::underlying_type_t<ShaderAccessFlags> >( lhs ) | static_cast< std::underlying_type_t<ShaderAccessFlags> >( rhs ) );
	}

	namespace Auxiliary {

		inline void GlobalMemoryBarrier( VkCommandBuffer cmdBuffer, PipelineStageFlag srcStage, PipelineStageFlag dstStage, 
			ShaderAccessFlags srcAccess, ShaderAccessFlags dstAccess )
		{
			VkMemoryBarrier2 barrier{ VK_STRUCTURE_TYPE_MEMORY_BARRIER_2 };
			barrier.srcStageMask = ( VkPipelineStageFlags2 ) srcStage;
			barrier.srcAccessMask = ( VkAccessFlags2 ) srcAccess;
			barrier.dstStageMask = ( VkPipelineStageFlags2 ) dstStage;
			barrier.dstAccessMask = ( VkAccessFlags2 ) dstAccess;

			VkDependencyInfo dependencyInfo{ VK_STRUCTURE_TYPE_DEPENDENCY_INFO };
			dependencyInfo.memoryBarrierCount = 1;
			dependencyInfo.pMemoryBarriers = &barrier;

			vkCmdPipelineBarrier2( cmdBuffer, &dependencyInfo );
		}

	}
}
