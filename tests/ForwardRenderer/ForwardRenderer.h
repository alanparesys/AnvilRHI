////
// AnvilRHI
////

#pragma once

#include "AnvilRHI.h"

class ForwardRenderer
{
private:
    ARHI::Device mDevice;
    ARHI::SwapChain mSwapChain;
    ARHI::Buffer mVertexBuffer;
    ARHI::Buffer mIndexBuffer;
    ARHI::Buffer mUniformBuffer;
    ARHI::Pipeline mPipeline;
    float mAngle = 0.0f;

public:
    void Init();
    void Run();
    void Shutdown();
};