////
// AnvilRHI (Vulkan)
////

#include "AnvilRHI.h"

#if defined( ANVIL_RHI_VULKAN )

#include "Vulkan/VK_Device.h"
#include <GLFW/glfw3.h>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace ARHI
{
    static VKAPI_ATTR VkBool32 VKAPI_CALL DebugCallback(
        VkDebugUtilsMessageSeverityFlagBitsEXT _severity,
        VkDebugUtilsMessageTypeFlagsEXT _type,
        const VkDebugUtilsMessengerCallbackDataEXT *_callbackData,
        void *_userData )
    {
        if ( _severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT )
        {
            Logger::Error( _callbackData->pMessage );
        }
        else if ( _severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT )
        {
            Logger::Warn( _callbackData->pMessage );
        }
        else
        {
            Logger::Info( _callbackData->pMessage );
        }
        return VK_FALSE;
    }

    static bool CheckValidationLayerSupport( const std::vector<const char *> &_layers )
    {
        uint32_t layerCount = 0;
        vkEnumerateInstanceLayerProperties( &layerCount, nullptr );
        std::vector<VkLayerProperties> availableLayers( layerCount );
        vkEnumerateInstanceLayerProperties( &layerCount, availableLayers.data() );

        for ( const char *layerName : _layers )
        {
            bool found = false;
            for ( const auto &layerProps : availableLayers )
            {
                if ( std::strcmp( layerName, layerProps.layerName ) == 0 )
                {
                    found = true;
                    break;
                }
            }
            if ( !found )
            {
                return false;
            }
        }
        return true;
    }

    void Device::Create( const DeviceDesc &_desc )
    {
        Logger::Enabled = _desc.EnableLogging;

        if ( !glfwInit() )
        {
            throw std::runtime_error( "Failed to initialize GLFW" );
        }

        const std::vector<const char *> validationLayers = { "VK_LAYER_KHRONOS_validation" };
        mValidationEnabled = _desc.EnableValidation && CheckValidationLayerSupport( validationLayers );

        VkApplicationInfo appInfo{};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = _desc.ApplicationName;
        appInfo.applicationVersion = VK_MAKE_VERSION( 1, 0, 0 );
        appInfo.pEngineName = "AnvilRHI";
        appInfo.engineVersion = VK_MAKE_VERSION( 1, 0, 0 );
        appInfo.apiVersion = VK_API_VERSION_1_3;

        uint32_t glfwExtensionCount = 0;
        const char **glfwExtensions = glfwGetRequiredInstanceExtensions( &glfwExtensionCount );
        std::vector<const char *> extensions( glfwExtensions, glfwExtensions + glfwExtensionCount );
        if ( mValidationEnabled )
        {
            extensions.push_back( VK_EXT_DEBUG_UTILS_EXTENSION_NAME );
        }

        VkInstanceCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<uint32_t>( extensions.size() );
        createInfo.ppEnabledExtensionNames = extensions.data();

        VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
        if ( mValidationEnabled )
        {
            createInfo.enabledLayerCount = static_cast<uint32_t>( validationLayers.size() );
            createInfo.ppEnabledLayerNames = validationLayers.data();

            debugCreateInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
            debugCreateInfo.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
            debugCreateInfo.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
            debugCreateInfo.pfnUserCallback = DebugCallback;
            createInfo.pNext = &debugCreateInfo;
        }

        if ( vkCreateInstance( &createInfo, nullptr, &mInstance ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create Vulkan instance" );
        }

        if ( mValidationEnabled )
        {
            auto func = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>( vkGetInstanceProcAddr( mInstance, "vkCreateDebugUtilsMessengerEXT" ) );
            if ( func != nullptr )
            {
                func( mInstance, &debugCreateInfo, nullptr, &mDebugMessenger );
            }
        }

        uint32_t deviceCount = 0;
        vkEnumeratePhysicalDevices( mInstance, &deviceCount, nullptr );
        if ( deviceCount == 0 )
        {
            throw std::runtime_error( "Failed to find GPUs with Vulkan support" );
        }

        std::vector<VkPhysicalDevice> devices( deviceCount );
        vkEnumeratePhysicalDevices( mInstance, &deviceCount, devices.data() );

        std::string selectedGpuName;
        for ( VkPhysicalDevice device : devices )
        {
            VkPhysicalDeviceProperties props;
            vkGetPhysicalDeviceProperties( device, &props );

            uint32_t queueFamilyCount = 0;
            vkGetPhysicalDeviceQueueFamilyProperties( device, &queueFamilyCount, nullptr );
            std::vector<VkQueueFamilyProperties> queueFamilies( queueFamilyCount );
            vkGetPhysicalDeviceQueueFamilyProperties( device, &queueFamilyCount, queueFamilies.data() );

            for ( uint32_t i = 0; i < queueFamilyCount; ++i )
            {
                if ( queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT )
                {
                    mPhysicalDevice = device;
                    mGraphicsQueueFamily = i;
                    selectedGpuName = props.deviceName;
                    if ( props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU )
                    {
                        break;
                    }
                }
            }
            if ( mPhysicalDevice != nullptr && props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU )
            {
                break;
            }
        }

        if ( mPhysicalDevice == nullptr )
        {
            throw std::runtime_error( "Failed to find a suitable GPU" );
        }

        float queuePriority = 1.0f;
        VkDeviceQueueCreateInfo queueCreateInfo{};
        queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queueCreateInfo.queueFamilyIndex = mGraphicsQueueFamily;
        queueCreateInfo.queueCount = 1;
        queueCreateInfo.pQueuePriorities = &queuePriority;

        const std::vector<const char *> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

        VkDeviceCreateInfo deviceCreateInfo{};
        deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        deviceCreateInfo.queueCreateInfoCount = 1;
        deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
        deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>( deviceExtensions.size() );
        deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions.data();

        if ( vkCreateDevice( mPhysicalDevice, &deviceCreateInfo, nullptr, &mLogicalDevice ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create logical device" );
        }

        vkGetDeviceQueue( mLogicalDevice, mGraphicsQueueFamily, 0, &mGraphicsQueue );

        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        poolInfo.queueFamilyIndex = mGraphicsQueueFamily;

        if ( vkCreateCommandPool( mLogicalDevice, &poolInfo, nullptr, &mCommandPool ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create command pool" );
        }

        mIsInitialized = true;
        Logger::Info( "Vulkan Device created (" + selectedGpuName + ")" );
    }

    void Device::Destroy()
    {
        if ( !mIsInitialized )
        {
            return;
        }

        WaitIdle();

        if ( mCommandPool != nullptr )
        {
            vkDestroyCommandPool( mLogicalDevice, mCommandPool, nullptr );
            mCommandPool = nullptr;
        }

        if ( mLogicalDevice != nullptr )
        {
            vkDestroyDevice( mLogicalDevice, nullptr );
            mLogicalDevice = nullptr;
        }

        if ( mDebugMessenger != nullptr )
        {
            auto func = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>( vkGetInstanceProcAddr( mInstance, "vkDestroyDebugUtilsMessengerEXT" ) );
            if ( func != nullptr )
            {
                func( mInstance, mDebugMessenger, nullptr );
            }
            mDebugMessenger = nullptr;
        }

        if ( mInstance != nullptr )
        {
            vkDestroyInstance( mInstance, nullptr );
            mInstance = nullptr;
        }

        glfwTerminate();
        mIsInitialized = false;
        Logger::Info( "Vulkan Device destroyed" );
    }

    void Device::WaitIdle()
    {
        if ( mLogicalDevice != nullptr )
        {
            vkDeviceWaitIdle( mLogicalDevice );
        }
    }
} // namespace ARHI

#endif