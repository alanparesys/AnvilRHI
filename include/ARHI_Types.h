////
// AnvilRHI
////

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace ARHI
{
    enum class EBufferType
    {
        Vertex,
        Index,
        Uniform
    };

    enum class EVertexFormat
    {
        Float2,
        Float3,
        Float4
    };

    enum class ECullMode
    {
        None,
        Front,
        Back
    };

    struct VertexAttribute
    {
        uint32_t Location = 0;
        EVertexFormat Format = EVertexFormat::Float3;
        uint32_t Offset = 0;
    };

    struct VertexLayout
    {
        uint32_t Stride = 0;
        std::vector<VertexAttribute> Attributes;
    };

    struct DeviceDesc
    {
        const char *ApplicationName = "AnvilRHI";
        bool EnableValidation = true;
        bool EnableLogging = true;
    };

    struct SwapChainDesc
    {
        const char *WindowTitle = "AnvilRHI";
        uint32_t Width = 1280;
        uint32_t Height = 720;
        bool Vsync = true;
    };

    struct BufferDesc
    {
        EBufferType Type = EBufferType::Vertex;
        size_t Size = 0;
    };

    struct PipelineDesc
    {
        const char *VertexShaderPath = nullptr;
        const char *FragmentShaderPath = nullptr;
        VertexLayout Layout{};
        ECullMode CullMode = ECullMode::None;
        bool EnableDepthTest = true;
        bool EnableDepthWrite = true;
        bool UseUniformBuffer = false;
    };
} // namespace ARHI