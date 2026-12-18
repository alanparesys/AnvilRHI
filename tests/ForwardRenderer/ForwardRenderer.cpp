////
// AnvilRHI
////

#include "ForwardRenderer.h"
#include <cstddef>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

struct Vertex
{
    float Position[3];
    float Color[3];
};

struct UniformData
{
    glm::mat4 MVP;
};

void ForwardRenderer::Init()
{
    ARHI::DeviceDesc deviceDesc{};
    deviceDesc.ApplicationName = "AnvilRHI - ForwardRenderer";
    deviceDesc.EnableValidation = true;
    mDevice.Create( deviceDesc );

    ARHI::SwapChainDesc swapChainDesc{};
    swapChainDesc.WindowTitle = "AnvilRHI - ForwardRenderer";
    swapChainDesc.Width = 1280;
    swapChainDesc.Height = 720;
    mSwapChain.Create( mDevice, swapChainDesc );

    const Vertex vertices[4] = {
        { { -0.5f, -0.5f, 0.0f }, { 1.0f, 0.0f, 0.0f } },
        { { 0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
        { { 0.5f, 0.5f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
        { { -0.5f, 0.5f, 0.0f }, { 1.0f, 1.0f, 0.0f } }
    };

    const uint32_t indices[6] = { 0, 1, 2, 2, 3, 0 };

    ARHI::BufferDesc vertexBufferDesc{};
    vertexBufferDesc.Type = ARHI::EBufferType::Vertex;
    vertexBufferDesc.Size = sizeof( vertices );
    mVertexBuffer.Create( mDevice, vertexBufferDesc );
    mVertexBuffer.SetData( mDevice, vertices, sizeof( vertices ) );

    ARHI::BufferDesc indexBufferDesc{};
    indexBufferDesc.Type = ARHI::EBufferType::Index;
    indexBufferDesc.Size = sizeof( indices );
    mIndexBuffer.Create( mDevice, indexBufferDesc );
    mIndexBuffer.SetData( mDevice, indices, sizeof( indices ) );

    ARHI::BufferDesc uniformBufferDesc{};
    uniformBufferDesc.Type = ARHI::EBufferType::Uniform;
    uniformBufferDesc.Size = sizeof( UniformData );
    mUniformBuffer.Create( mDevice, uniformBufferDesc );

    ARHI::PipelineDesc pipelineDesc{};
    pipelineDesc.VertexShaderPath = "assets/shaders/triangle.vert.spv";
    pipelineDesc.FragmentShaderPath = "assets/shaders/triangle.frag.spv";
    pipelineDesc.UseUniformBuffer = true;
    pipelineDesc.Layout.Stride = sizeof( Vertex );
    pipelineDesc.Layout.Attributes = {
        { 0, ARHI::EVertexFormat::Float3, static_cast<uint32_t>( offsetof( Vertex, Position ) ) },
        { 1, ARHI::EVertexFormat::Float3, static_cast<uint32_t>( offsetof( Vertex, Color ) ) }
    };

    mPipeline.Create( mDevice, mSwapChain, pipelineDesc );
    mPipeline.BindUniformBuffer( mDevice, mUniformBuffer, 0 );
}

void ForwardRenderer::Run()
{
    while ( !mSwapChain.ShouldClose() )
    {
        mSwapChain.PollEvents();

        mAngle += 0.01f;
        float aspect = static_cast<float>( mSwapChain.GetWidth() ) / static_cast<float>( mSwapChain.GetHeight() );

        glm::mat4 model = glm::rotate( glm::mat4( 1.0f ), mAngle, glm::vec3( 0.0f, 0.0f, 1.0f ) );
        glm::mat4 view = glm::lookAt( glm::vec3( 0.0f, 0.0f, 2.0f ), glm::vec3( 0.0f, 0.0f, 0.0f ), glm::vec3( 0.0f, 1.0f, 0.0f ) );
        glm::mat4 proj = glm::perspective( glm::radians( 45.0f ), aspect, 0.1f, 100.0f );
        proj[1][1] *= -1.0f;

        UniformData ubo{};
        ubo.MVP = proj * view * model;
        mUniformBuffer.SetData( mDevice, &ubo, sizeof( ubo ) );

        if ( mSwapChain.BeginFrame( mDevice, 0.08f, 0.08f, 0.1f, 1.0f ) )
        {
            mSwapChain.BindPipeline( mPipeline );
            mSwapChain.BindVertexBuffer( mVertexBuffer );
            mSwapChain.BindIndexBuffer( mIndexBuffer );
            mSwapChain.DrawIndexed( 6 );
            mSwapChain.EndFrame( mDevice );
        }
    }
}

void ForwardRenderer::Shutdown()
{
    mDevice.WaitIdle();
    mPipeline.Destroy( mDevice );
    mUniformBuffer.Destroy( mDevice );
    mIndexBuffer.Destroy( mDevice );
    mVertexBuffer.Destroy( mDevice );
    mSwapChain.Destroy( mDevice );
    mDevice.Destroy();
}