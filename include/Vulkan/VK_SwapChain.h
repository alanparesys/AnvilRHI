////
// AnvilRHI (Vulkan)
////

#pragma once

#if defined( ANVIL_RHI_VULKAN )

#include "../ARHI_Types.h"
#include "VK_Device.h"
#include <cstdint>
#include <vector>

struct GLFWwindow;
struct VkSurfaceKHR_T;
struct VkSwapchainKHR_T;
struct VkImage_T;
struct VkImageView_T;
struct VkDeviceMemory_T;
struct VkRenderPass_T;
struct VkFramebuffer_T;
struct VkCommandBuffer_T;
struct VkSemaphore_T;
struct VkFence_T;

namespace ARHI
{
    class Buffer;
    class Pipeline;

    class SwapChain
    {
    private:
        static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

        GLFWwindow *mWindow = nullptr;
        VkSurfaceKHR_T *mSurface = nullptr;
        VkSwapchainKHR_T *mSwapChain = nullptr;

        std::vector<VkImage_T *> mImages;
        std::vector<VkImageView_T *> mImageViews;
        std::vector<VkFramebuffer_T *> mFramebuffers;

        VkImage_T *mDepthImage = nullptr;
        VkDeviceMemory_T *mDepthImageMemory = nullptr;
        VkImageView_T *mDepthImageView = nullptr;
        VkRenderPass_T *mRenderPass = nullptr;

        std::vector<VkCommandBuffer_T *> mCommandBuffers;
        std::vector<VkSemaphore_T *> mImageAvailableSemaphores;
        std::vector<VkSemaphore_T *> mRenderFinishedSemaphores;
        std::vector<VkFence_T *> mInFlightFences;

        uint32_t mCurrentFrame = 0;
        uint32_t mCurrentImageIndex = 0;
        bool mFrameStarted = false;

        uint32_t mImageFormat = 0;
        uint32_t mDepthFormat = 0;
        uint32_t mWidth = 0;
        uint32_t mHeight = 0;
        bool mVsync = true;

    public:
        void Create( const Device &_device, const SwapChainDesc &_desc );
        void Destroy( const Device &_device );

        bool BeginFrame( const Device &_device, float _r = 0.08f, float _g = 0.08f, float _b = 0.1f, float _a = 1.0f );
        void EndFrame( const Device &_device );

        void BindPipeline( const Pipeline &_pipeline );
        void BindVertexBuffer( const Buffer &_buffer );
        void BindIndexBuffer( const Buffer &_buffer );
        void Draw( uint32_t _vertexCount, uint32_t _firstVertex = 0 );
        void DrawIndexed( uint32_t _indexCount, uint32_t _firstIndex = 0 );

        bool ShouldClose() const;
        void PollEvents() const;

        uint32_t GetWidth() const { return mWidth; }
        uint32_t GetHeight() const { return mHeight; }
        uint32_t GetCurrentFrame() const { return mCurrentFrame; }
        void *GetNativeWindow() const { return mWindow; }
        VkRenderPass_T *GetRenderPass() const { return mRenderPass; }
        VkCommandBuffer_T *GetCurrentCommandBuffer() const { return mCommandBuffers[mCurrentFrame]; }
    };
} // namespace ARHI

#endif