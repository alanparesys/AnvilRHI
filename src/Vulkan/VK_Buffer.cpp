////
// AnvilRHI (Vulkan)
////

#include "AnvilRHI.h"

#if defined( ANVIL_RHI_VULKAN )

#include "Vulkan/VK_Buffer.h"
#include <cstring>
#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>

namespace ARHI
{
    static VkBufferUsageFlags ToVkBufferUsage( EBufferType _type )
    {
        switch ( _type )
        {
            case EBufferType::Vertex:
                return VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
            case EBufferType::Index:
                return VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
            case EBufferType::Uniform:
                return VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
            default:
                throw std::runtime_error( "Unsupported buffer type" );
        }
    }

    static uint32_t FindBufferMemoryType( VkPhysicalDevice _physicalDevice, uint32_t _typeFilter, VkMemoryPropertyFlags _properties )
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

        throw std::runtime_error( "Failed to find suitable buffer memory type" );
    }

    void Buffer::Create( const Device &_device, const BufferDesc &_desc )
    {
        mType = _desc.Type;
        mSize = _desc.Size;

        VkDevice logicalDevice = _device.GetLogicalDevice();

        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = static_cast<VkDeviceSize>( mSize );
        bufferInfo.usage = ToVkBufferUsage( mType );
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if ( vkCreateBuffer( logicalDevice, &bufferInfo, nullptr, &mBuffer ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to create Vulkan buffer" );
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements( logicalDevice, mBuffer, &memRequirements );

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = FindBufferMemoryType(
            _device.GetPhysicalDevice(),
            memRequirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT );

        if ( vkAllocateMemory( logicalDevice, &allocInfo, nullptr, &mMemory ) != VK_SUCCESS )
        {
            throw std::runtime_error( "Failed to allocate Vulkan buffer memory" );
        }

        vkBindBufferMemory( logicalDevice, mBuffer, mMemory, 0 );
        Logger::Info( "Buffer created (" + std::to_string( mSize ) + " bytes)" );
    }

    void Buffer::Destroy( const Device &_device )
    {
        VkDevice logicalDevice = _device.GetLogicalDevice();

        if ( mBuffer != nullptr )
        {
            vkDestroyBuffer( logicalDevice, mBuffer, nullptr );
            mBuffer = nullptr;
        }

        if ( mMemory != nullptr )
        {
            vkFreeMemory( logicalDevice, mMemory, nullptr );
            mMemory = nullptr;
        }

        mSize = 0;
    }

    void Buffer::SetData( const Device &_device, const void *_data, size_t _size, size_t _offset )
    {
        if ( _size + _offset > mSize )
        {
            throw std::runtime_error( "Buffer data exceeds allocated size" );
        }

        VkDevice logicalDevice = _device.GetLogicalDevice();
        void *mappedData = nullptr;
        vkMapMemory( logicalDevice, mMemory, static_cast<VkDeviceSize>( _offset ), static_cast<VkDeviceSize>( _size ), 0, &mappedData );
        std::memcpy( mappedData, _data, _size );
        vkUnmapMemory( logicalDevice, mMemory );
    }
} // namespace ARHI

#endif