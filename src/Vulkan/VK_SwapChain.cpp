////
// AnvilRHI (Vulkan)
////

#include "AnvilRHI.h"

#if defined( ANVIL_RHI_VULKAN )

#include "Vulkan/VK_Buffer.h"
#include "Vulkan/VK_Pipeline.h"
#include "Vulkan/VK_SwapChain.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>

namespace ARHI
{
    static VkSurfaceFormatKHR ChooseSurfaceFormat( const std::vector<VkSurfaceFormatKHR> &_availableFormats )
    {
        for ( const auto &format : _availableFormats )
        {
            if ( format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR )
            {
                return format;
            }
        }
        return _availableFormats[0];
    }

    static VkPresentModeKHR ChoosePresentMode( const std::vector<VkPresentModeKHR> &_availableModes, bool _vsync )
    {
        if ( !_vsync )
        {
            for ( const auto &mode : _availableModes )
            {
                if ( mode == VK_PRESENT_MODE_MAILBOX_KHR )
                {
                    return mode;
                }
            }
            for ( const auto &mode : _availableModes )
            {
                if ( mode == VK_PRESENT_MODE_IMMEDIATE_KHR )
                {
                    return mode;
                }
            }
        }
        return VK_PRESENT_MODE_FIFO_KHR;
    }

    static VkFormat FindDepthFormat( VkPhysicalDevice _physicalDevice )
    {
        const std::vector<VkFormat> candidates = {
            VK_FORMAT_D32_SFLOAT,
            VK_FORMAT_D32_SFLOAT_S8_UINT,
            VK_FORMAT_D24_UNORM_S8_UINT
        };

        for ( VkFormat format : candidates )
        {
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties( _physicalDevice, format, &props );
            if ( ( props.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT ) == VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT )
            {
                return format;
            }
        }

        throw std::runtime_error( "Failed to find supported depth format" );
    }

    static uint32_t FindMemoryType( VkPhysicalDevice _physicalDevice, uint32_t _typeFilter, VkMemoryPropertyFlags _properties )
    {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties( _physicalDevice, &memProperties );

        for ( uint32_t i = 0; i < memProperties.memoryTypeCount; ++i )
        {
            if ( ( _typeFilter & ( 1 << i ) ) && ( memProperties.memoryTypes[i].propertyFlags & _properties ) == _properties )
            {
                return i;
            }
        }

        throw std::runtime_error( "Failed to find suitable memory type" );
    }

    void SwapChain::Create( const Device &_device, const SwapChainDesc &_desc )
    {
        mWidth = _desc.Width;
        mHeight = _desc.Height;
        mVsync = _desc.Vsync;

        glfwWindowHint( GLFW_CLIENT_API, GLFW_NO_API );
        glfwWindowHint( GLFW_RESIZABLE, GLFW_FALSE );

        mWindow = glfwCreateWindow( static_cast<int>( mWidth ), static_cast<int>( mHeight ), _desc.WindowTitle, nullptr, nullptr );
        if ( mWindow == nullptr )
        {
            throw std::runtime_error( "Failed to create GLFW window" );
        }

        if ( glfwCreateWindowSurface( _device.GetInstance(), mWindow, nullptr, &mSurface ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create Vulkan window surface" );
        }

        VkPhysicalDevice physicalDevice = _device.GetPhysicalDevice();
        VkDevice logicalDevice = _device.GetLogicalDevice();

        VkBool32 presentSupport = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR( physicalDevice, _device.GetGraphicsQueueFamily(), mSurface, &presentSupport );
        if ( presentSupport == VK_FALSE )
        {
            throw std::runtime_error( "Graphics queue family does not support surface presentation" );
        }

        VkSurfaceCapabilitiesKHR capabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR( physicalDevice, mSurface, &capabilities );

        uint32_t formatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR( physicalDevice, mSurface, &formatCount, nullptr );
        std::vector<VkSurfaceFormatKHR> formats( formatCount );
        vkGetPhysicalDeviceSurfaceFormatsKHR( physicalDevice, mSurface, &formatCount, formats.data() );

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR( physicalDevice, mSurface, &presentModeCount, nullptr );
        std::vector<VkPresentModeKHR> presentModes( presentModeCount );
        vkGetPhysicalDeviceSurfacePresentModesKHR( physicalDevice, mSurface, &presentModeCount, presentModes.data() );

        VkSurfaceFormatKHR surfaceFormat = ChooseSurfaceFormat( formats );
        VkPresentModeKHR presentMode = ChoosePresentMode( presentModes, mVsync );

        VkExtent2D extent = { mWidth, mHeight };
        if ( capabilities.currentExtent.width != UINT32_MAX )
        {
            extent = capabilities.currentExtent;
        }
        else
        {
            extent.width = std::clamp( extent.width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width );
            extent.height = std::clamp( extent.height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height );
        }
        mWidth = extent.width;
        mHeight = extent.height;

        uint32_t imageCount = capabilities.minImageCount + 1;
        if ( capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount )
        {
            imageCount = capabilities.maxImageCount;
        }

        VkSwapchainCreateInfoKHR createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        createInfo.surface = mSurface;
        createInfo.minImageCount = imageCount;
        createInfo.imageFormat = surfaceFormat.format;
        createInfo.imageColorSpace = surfaceFormat.colorSpace;
        createInfo.imageExtent = extent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        createInfo.preTransform = capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = presentMode;
        createInfo.clipped = VK_TRUE;

        if ( vkCreateSwapchainKHR( logicalDevice, &createInfo, nullptr, &mSwapChain ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create swap chain" );
        }

        mImageFormat = static_cast<uint32_t>( surfaceFormat.format );

        vkGetSwapchainImagesKHR( logicalDevice, mSwapChain, &imageCount, nullptr );
        mImages.resize( imageCount );
        vkGetSwapchainImagesKHR( logicalDevice, mSwapChain, &imageCount, mImages.data() );

        mImageViews.resize( mImages.size() );
        for ( size_t i = 0; i < mImages.size(); ++i )
        {
            VkImageViewCreateInfo viewInfo{};
            viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            viewInfo.image = mImages[i];
            viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
            viewInfo.format = surfaceFormat.format;
            viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            viewInfo.subresourceRange.baseMipLevel = 0;
            viewInfo.subresourceRange.levelCount = 1;
            viewInfo.subresourceRange.baseArrayLayer = 0;
            viewInfo.subresourceRange.layerCount = 1;

            if ( vkCreateImageView( logicalDevice, &viewInfo, nullptr, &mImageViews[i] ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create swap chain image view" );
            }
        }

        VkFormat depthFormat = FindDepthFormat( physicalDevice );
        mDepthFormat = static_cast<uint32_t>( depthFormat );

        VkImageCreateInfo depthImageInfo{};
        depthImageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        depthImageInfo.imageType = VK_IMAGE_TYPE_2D;
        depthImageInfo.extent.width = mWidth;
        depthImageInfo.extent.height = mHeight;
        depthImageInfo.extent.depth = 1;
        depthImageInfo.mipLevels = 1;
        depthImageInfo.arrayLayers = 1;
        depthImageInfo.format = depthFormat;
        depthImageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        depthImageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthImageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        depthImageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        depthImageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if ( vkCreateImage( logicalDevice, &depthImageInfo, nullptr, &mDepthImage ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create depth image" );
        }

        VkMemoryRequirements memRequirements;
        vkGetImageMemoryRequirements( logicalDevice, mDepthImage, &memRequirements );

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = FindMemoryType( physicalDevice, memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT );

        if ( vkAllocateMemory( logicalDevice, &allocInfo, nullptr, &mDepthImageMemory ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to allocate depth image memory" );
        }

        vkBindImageMemory( logicalDevice, mDepthImage, mDepthImageMemory, 0 );

        VkImageViewCreateInfo depthViewInfo{};
        depthViewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        depthViewInfo.image = mDepthImage;
        depthViewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        depthViewInfo.format = depthFormat;
        depthViewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        depthViewInfo.subresourceRange.baseMipLevel = 0;
        depthViewInfo.subresourceRange.levelCount = 1;
        depthViewInfo.subresourceRange.baseArrayLayer = 0;
        depthViewInfo.subresourceRange.layerCount = 1;

        if ( vkCreateImageView( logicalDevice, &depthViewInfo, nullptr, &mDepthImageView ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create depth image view" );
        }

        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = surfaceFormat.format;
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentDescription depthAttachment{};
        depthAttachment.format = depthFormat;
        depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkAttachmentReference colorAttachmentRef{};
        colorAttachmentRef.attachment = 0;
        colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkAttachmentReference depthAttachmentRef{};
        depthAttachmentRef.attachment = 1;
        depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colorAttachmentRef;
        subpass.pDepthStencilAttachment = &depthAttachmentRef;

        VkSubpassDependency dependency{};
        dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
        dependency.dstSubpass = 0;
        dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.srcAccessMask = 0;
        dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        const VkAttachmentDescription attachments[2] = { colorAttachment, depthAttachment };

        VkRenderPassCreateInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = 2;
        renderPassInfo.pAttachments = attachments;
        renderPassInfo.subpassCount = 1;
        renderPassInfo.pSubpasses = &subpass;
        renderPassInfo.dependencyCount = 1;
        renderPassInfo.pDependencies = &dependency;

        if ( vkCreateRenderPass( logicalDevice, &renderPassInfo, nullptr, &mRenderPass ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create render pass" );
        }

        mFramebuffers.resize( mImageViews.size() );
        for ( size_t i = 0; i < mImageViews.size(); ++i )
        {
            const VkImageView fbAttachments[2] = { mImageViews[i], mDepthImageView };

            VkFramebufferCreateInfo framebufferInfo{};
            framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            framebufferInfo.renderPass = mRenderPass;
            framebufferInfo.attachmentCount = 2;
            framebufferInfo.pAttachments = fbAttachments;
            framebufferInfo.width = mWidth;
            framebufferInfo.height = mHeight;
            framebufferInfo.layers = 1;

            if ( vkCreateFramebuffer( logicalDevice, &framebufferInfo, nullptr, &mFramebuffers[i] ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create framebuffer" );
            }
        }

        mCommandBuffers.resize( MAX_FRAMES_IN_FLIGHT );
        VkCommandBufferAllocateInfo cmdAllocInfo{};
        cmdAllocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        cmdAllocInfo.commandPool = _device.GetCommandPool();
        cmdAllocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        cmdAllocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

        if ( vkAllocateCommandBuffers( logicalDevice, &cmdAllocInfo, mCommandBuffers.data() ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to allocate command buffers" );
        }

        mImageAvailableSemaphores.resize( MAX_FRAMES_IN_FLIGHT );
        mRenderFinishedSemaphores.resize( mImages.size() );
        mInFlightFences.resize( MAX_FRAMES_IN_FLIGHT );

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        for ( uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i )
        {
            if ( vkCreateSemaphore( logicalDevice, &semaphoreInfo, nullptr, &mImageAvailableSemaphores[i] ) != VK_SUCCESS ||
                 vkCreateFence( logicalDevice, &fenceInfo, nullptr, &mInFlightFences[i] ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create synchronization objects" );
            }
        }

        for ( size_t i = 0; i < mRenderFinishedSemaphores.size(); ++i )
        {
            if ( vkCreateSemaphore( logicalDevice, &semaphoreInfo, nullptr, &mRenderFinishedSemaphores[i] ) != VK_SUCCESS )
            {
                throw std::runtime_error( "Failed to create render finished semaphores" );
            }
        }

        Logger::Info( "SwapChain created (" + std::to_string( mWidth ) + "x" + std::to_string( mHeight ) + ")" );
    }

    void SwapChain::Destroy( const Device &_device )
    {
        VkDevice logicalDevice = _device.GetLogicalDevice();

        for ( size_t i = 0; i < mRenderFinishedSemaphores.size(); ++i )
        {
            if ( mRenderFinishedSemaphores[i] != nullptr )
            {
                vkDestroySemaphore( logicalDevice, mRenderFinishedSemaphores[i], nullptr );
            }
        }
        mRenderFinishedSemaphores.clear();

        for ( uint32_t i = 0; i < mInFlightFences.size(); ++i )
        {
            if ( mInFlightFences[i] != nullptr )
            {
                vkDestroyFence( logicalDevice, mInFlightFences[i], nullptr );
            }
            if ( mImageAvailableSemaphores[i] != nullptr )
            {
                vkDestroySemaphore( logicalDevice, mImageAvailableSemaphores[i], nullptr );
            }
        }
        mInFlightFences.clear();
        mImageAvailableSemaphores.clear();
        mCommandBuffers.clear();

        for ( VkFramebuffer framebuffer : mFramebuffers )
        {
            if ( framebuffer != nullptr )
            {
                vkDestroyFramebuffer( logicalDevice, framebuffer, nullptr );
            }
        }
        mFramebuffers.clear();

        if ( mRenderPass != nullptr )
        {
            vkDestroyRenderPass( logicalDevice, mRenderPass, nullptr );
            mRenderPass = nullptr;
        }

        if ( mDepthImageView != nullptr )
        {
            vkDestroyImageView( logicalDevice, mDepthImageView, nullptr );
            mDepthImageView = nullptr;
        }

        if ( mDepthImage != nullptr )
        {
            vkDestroyImage( logicalDevice, mDepthImage, nullptr );
            mDepthImage = nullptr;
        }

        if ( mDepthImageMemory != nullptr )
        {
            vkFreeMemory( logicalDevice, mDepthImageMemory, nullptr );
            mDepthImageMemory = nullptr;
        }

        for ( VkImageView imageView : mImageViews )
        {
            if ( imageView != nullptr )
            {
                vkDestroyImageView( logicalDevice, imageView, nullptr );
            }
        }
        mImageViews.clear();
        mImages.clear();

        if ( mSwapChain != nullptr )
        {
            vkDestroySwapchainKHR( logicalDevice, mSwapChain, nullptr );
            mSwapChain = nullptr;
        }

        if ( mSurface != nullptr )
        {
            vkDestroySurfaceKHR( _device.GetInstance(), mSurface, nullptr );
            mSurface = nullptr;
        }

        if ( mWindow != nullptr )
        {
            glfwDestroyWindow( mWindow );
            mWindow = nullptr;
        }

        Logger::Info( "SwapChain destroyed" );
    }

    bool SwapChain::BeginFrame( const Device &_device, float _r, float _g, float _b, float _a )
    {
        VkDevice logicalDevice = _device.GetLogicalDevice();

        vkWaitForFences( logicalDevice, 1, &mInFlightFences[mCurrentFrame], VK_TRUE, UINT64_MAX );

        VkResult result = vkAcquireNextImageKHR(
            logicalDevice,
            mSwapChain,
            UINT64_MAX,
            mImageAvailableSemaphores[mCurrentFrame],
            VK_NULL_HANDLE,
            &mCurrentImageIndex );

        if ( result == VK_ERROR_OUT_OF_DATE_KHR )
        {
            return false;
        }
        if ( result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR )
        {
            throw std::runtime_error( "Failed to acquire swap chain image" );
        }

        vkResetFences( logicalDevice, 1, &mInFlightFences[mCurrentFrame] );

        VkCommandBuffer cmd = mCommandBuffers[mCurrentFrame];
        vkResetCommandBuffer( cmd, 0 );

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        if ( vkBeginCommandBuffer( cmd, &beginInfo ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to begin recording command buffer" );
        }

        VkClearValue clearValues[2]{};
        clearValues[0].color = { { _r, _g, _b, _a } };
        clearValues[1].depthStencil = { 1.0f, 0 };

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = mRenderPass;
        renderPassInfo.framebuffer = mFramebuffers[mCurrentImageIndex];
        renderPassInfo.renderArea.offset = { 0, 0 };
        renderPassInfo.renderArea.extent = { mWidth, mHeight };
        renderPassInfo.clearValueCount = 2;
        renderPassInfo.pClearValues = clearValues;

        vkCmdBeginRenderPass( cmd, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE );

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>( mWidth );
        viewport.height = static_cast<float>( mHeight );
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;
        vkCmdSetViewport( cmd, 0, 1, &viewport );

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = { mWidth, mHeight };
        vkCmdSetScissor( cmd, 0, 1, &scissor );

        mFrameStarted = true;
        return true;
    }

    void SwapChain::EndFrame( const Device &_device )
    {
        if ( !mFrameStarted )
        {
            return;
        }

        VkCommandBuffer cmd = mCommandBuffers[mCurrentFrame];
        vkCmdEndRenderPass( cmd );

        if ( vkEndCommandBuffer( cmd ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to record command buffer" );
        }

        const VkSemaphore waitSemaphores[] = { mImageAvailableSemaphores[mCurrentFrame] };
        const VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
        const VkSemaphore signalSemaphores[] = { mRenderFinishedSemaphores[mCurrentImageIndex] };

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;

        if ( vkQueueSubmit( _device.GetGraphicsQueue(), 1, &submitInfo, mInFlightFences[mCurrentFrame] ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to submit draw command buffer" );
        }

        const VkSwapchainKHR swapChains[] = { mSwapChain };

        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapChains;
        presentInfo.pImageIndices = &mCurrentImageIndex;

        VkResult result = vkQueuePresentKHR( _device.GetGraphicsQueue(), &presentInfo );
        if ( result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR && result != VK_ERROR_OUT_OF_DATE_KHR )
        {
            throw std::runtime_error( "Failed to present swap chain image" );
        }

        mCurrentFrame = ( mCurrentFrame + 1 ) % MAX_FRAMES_IN_FLIGHT;
        mFrameStarted = false;
    }

    void SwapChain::BindPipeline( const Pipeline &_pipeline )
    {
        if ( !mFrameStarted )
        {
            return;
        }
        VkCommandBuffer cmd = mCommandBuffers[mCurrentFrame];
        vkCmdBindPipeline( cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline.GetPipeline() );

        VkDescriptorSet descriptorSet = _pipeline.GetDescriptorSet();
        if ( descriptorSet != nullptr )
        {
            vkCmdBindDescriptorSets( cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, _pipeline.GetLayout(), 0, 1, &descriptorSet, 0, nullptr );
        }
    }

    void SwapChain::BindVertexBuffer( const Buffer &_buffer )
    {
        if ( !mFrameStarted )
        {
            return;
        }
        VkBuffer vertexBuffers[] = { _buffer.GetBuffer() };
        VkDeviceSize offsets[] = { 0 };
        vkCmdBindVertexBuffers( mCommandBuffers[mCurrentFrame], 0, 1, vertexBuffers, offsets );
    }

    void SwapChain::BindIndexBuffer( const Buffer &_buffer )
    {
        if ( !mFrameStarted )
        {
            return;
        }
        vkCmdBindIndexBuffer( mCommandBuffers[mCurrentFrame], _buffer.GetBuffer(), 0, VK_INDEX_TYPE_UINT32 );
    }

    void SwapChain::Draw( uint32_t _vertexCount, uint32_t _firstVertex )
    {
        if ( !mFrameStarted )
        {
            return;
        }
        vkCmdDraw( mCommandBuffers[mCurrentFrame], _vertexCount, 1, _firstVertex, 0 );
    }

    void SwapChain::DrawIndexed( uint32_t _indexCount, uint32_t _firstIndex )
    {
        if ( !mFrameStarted )
        {
            return;
        }
        vkCmdDrawIndexed( mCommandBuffers[mCurrentFrame], _indexCount, 1, _firstIndex, 0, 0 );
    }

    bool SwapChain::ShouldClose() const
    {
        return mWindow != nullptr ? glfwWindowShouldClose( mWindow ) : true;
    }

    void SwapChain::PollEvents() const
    {
        glfwPollEvents();
    }
} // namespace ARHI

#endif