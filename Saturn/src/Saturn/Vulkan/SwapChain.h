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

#include "VulkanError.h"

#include <vulkan.h>

namespace Saturn {

	class Image2D;

	class Swapchain : public RefTarget
	{
		SAT_DISABLE_COPY( Swapchain );
	public:
		Swapchain();
		virtual ~Swapchain();

		void Create();
		void CreateFramebuffers();
		void Recreate();
		void Terminate();

		bool AcquireNextImage( uint32_t Timeout, VkSemaphore Semaphore, VkFence Fence, uint32_t* pImageIndex );

		VkSwapchainKHR& GetSwapchain() { return m_Swapchain; }
		std::vector< VkFramebuffer >& GetFramebuffers() { return m_Framebuffers; }

		size_t GetImageCount() const { return m_Images.size(); }

		// Size of the swapchain images in pixels. 
		// On macOS Retina displays this is larger than,
		// the window size (as that is in points).
		VkExtent2D GetExtent() const { return m_Extent; }

	private:
		void CreateImageViews();

	private:
		VkSwapchainKHR m_Swapchain = VK_NULL_HANDLE;
		VkSemaphore m_PresentSemaphore = VK_NULL_HANDLE;
		VkExtent2D m_Extent{};

		std::vector< VkFence > m_Fences;
		std::vector< VkImage > m_Images;
		std::vector< VkImageView > m_ImageViews;
		std::vector< VkFramebuffer > m_Framebuffers;
	};
}
