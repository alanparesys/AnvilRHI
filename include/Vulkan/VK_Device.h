////
// AnvilRHI (Vulkan)
////

#pragma once

#if defined( ANVIL_RHI_VULKAN )

#include "../ARHI_Types.h"
#include <cstdint>

struct VkInstance_T;
struct VkDebugUtilsMessengerEXT_T;
struct VkPhysicalDevice_T;
struct VkDevice_T;
struct VkQueue_T;
struct VkCommandPool_T;

namespace ARHI
{
    class Device
    {
    private:
        bool mIsInitialized = false;
        bool mValidationEnabled = false;

        VkInstance_T *mInstance = nullptr;
        VkDebugUtilsMessengerEXT_T *mDebugMessenger = nullptr;
        VkPhysicalDevice_T *mPhysicalDevice = nullptr;
        VkDevice_T *mLogicalDevice = nullptr;
        VkQueue_T *mGraphicsQueue = nullptr;
        VkCommandPool_T *mCommandPool = nullptr;
        uint32_t mGraphicsQueueFamily = UINT32_MAX;

    public:
        void Create( const DeviceDesc &_desc );
        void Destroy();
        void WaitIdle();

        VkInstance_T *GetInstance() const { return mInstance; }
        VkPhysicalDevice_T *GetPhysicalDevice() const { return mPhysicalDevice; }
        VkDevice_T *GetLogicalDevice() const { return mLogicalDevice; }
        VkQueue_T *GetGraphicsQueue() const { return mGraphicsQueue; }
        VkCommandPool_T *GetCommandPool() const { return mCommandPool; }
        uint32_t GetGraphicsQueueFamily() const { return mGraphicsQueueFamily; }
    };
} // namespace ARHI

#endif