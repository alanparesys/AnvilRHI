////
// AnvilRHI (Vulkan)
////

#pragma once

#if defined( ANVIL_RHI_VULKAN )

#include "../ARHI_Types.h"
#include "VK_Device.h"
#include <cstddef>

struct VkBuffer_T;
struct VkDeviceMemory_T;

namespace ARHI
{
    class Buffer
    {
    private:
        VkBuffer_T *mBuffer = nullptr;
        VkDeviceMemory_T *mMemory = nullptr;
        EBufferType mType = EBufferType::Vertex;
        size_t mSize = 0;

    public:
        void Create( const Device &_device, const BufferDesc &_desc );
        void Destroy( const Device &_device );

        void SetData( const Device &_device, const void *_data, size_t _size, size_t _offset = 0 );

        VkBuffer_T *GetBuffer() const { return mBuffer; }
        EBufferType GetType() const { return mType; }
        size_t GetSize() const { return mSize; }
    };
} // namespace ARHI

#endif