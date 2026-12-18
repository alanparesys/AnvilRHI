# AnvilRHI

*Alan Paresys — GP2*

## Project Architecture

```text
AnvilRHI/
├── include/
│   ├── AnvilRHI.h
│   ├── ARHI_Types.h
│   └── Vulkan/
├── src/
│   ├── Main.cpp
│   └── Vulkan/
├── tests/
│   └── ForwardRenderer/
├── libs/
│   ├── GLFW/
│   └── GLM/
└── assets/
    └── shaders/
```

## How It Works

- **Init:** `Device::Create()` initializes GLFW, the Vulkan instance (with validation layers if enabled), a discrete GPU, the graphics queue, and the command pool. `SwapChain::Create()` creates the window, surface, swapchain images, depth buffer, render pass, framebuffers, and sync objects.
- **Resources:** `Buffer` and `Pipeline` are configured with plain `*Desc` structs (`BufferDesc`, `PipelineDesc`). `Buffer` handles vertex, 32-bit index, and uniform buffers via `SetData()`, while `Pipeline` loads compiled SPIR-V shaders and maps `VertexLayout`.
- **Render loop:** `BeginFrame()` waits on the frame fence (`MAX_FRAMES_IN_FLIGHT = 2`), acquires an image, and begins the render pass. `ForwardRenderer` binds the pipeline, UBO, vertex/index buffers, calls `DrawIndexed()`, and `EndFrame()` submits and presents.
- **Logging & cleanup:** `ARHI::Logger` prints `Info`/`Warn`/`Error` messages (toggled via `DeviceDesc::EnableLogging`) and receives Vulkan debug callbacks. On exit, `Device::WaitIdle()` runs and resources are destroyed in reverse order.

## Why Static RHI ?

I went with a static RHI instead of virtual interfaces. The backend is chosen at compile time using `ANVIL_RHI_VULKAN` or `ANVIL_RHI_OPENGL` macros, which avoids vtable overhead and heap allocations—every RHI object just lives on the stack with `Create()` and `Destroy()` calls. The only trade-off is having to recompile to switch APIs, which isn't an issue here.

## Class Diagram

```mermaid
classDiagram
    class DeviceDesc {
        +const char* ApplicationName
        +bool EnableValidation
    }

    class SwapChainDesc {
        +const char* WindowTitle
        +uint32_t Width
        +uint32_t Height
        +bool Vsync
    }

    class BufferDesc {
        +EBufferType Type
        +size_t Size
    }

    class PipelineDesc {
        +const char* VertexShaderPath
        +const char* FragmentShaderPath
        +VertexLayout Layout
        +ECullMode CullMode
        +bool EnableDepthTest
        +bool EnableDepthWrite
        +bool UseUniformBuffer
    }

    class Device {
        -VkInstance mInstance
        -VkDebugUtilsMessengerEXT mDebugMessenger
        -VkPhysicalDevice mPhysicalDevice
        -VkDevice mLogicalDevice
        -VkQueue mGraphicsQueue
        -VkCommandPool mCommandPool
        +Create(DeviceDesc)
        +Destroy()
        +WaitIdle()
    }

    class SwapChain {
        -GLFWwindow* mWindow
        -VkSurfaceKHR mSurface
        -VkSwapchainKHR mSwapChain
        -VkRenderPass mRenderPass
        -vector~VkFramebuffer~ mFramebuffers
        -vector~VkCommandBuffer~ mCommandBuffers
        +Create(Device, SwapChainDesc)
        +Destroy(Device)
        +BeginFrame(Device, r, g, b, a) bool
        +EndFrame(Device)
        +BindPipeline(Pipeline)
        +BindVertexBuffer(Buffer)
        +BindIndexBuffer(Buffer)
        +Draw(vertexCount, firstVertex)
        +DrawIndexed(indexCount, firstIndex)
        +ShouldClose() bool
        +PollEvents()
    }

    class Buffer {
        -VkBuffer mBuffer
        -VkDeviceMemory mMemory
        -EBufferType mType
        -size_t mSize
        +Create(Device, BufferDesc)
        +Destroy(Device)
        +SetData(Device, data, size, offset)
    }

    class Pipeline {
        -VkDescriptorSetLayout mDescriptorSetLayout
        -VkDescriptorPool mDescriptorPool
        -VkDescriptorSet mDescriptorSet
        -VkPipelineLayout mPipelineLayout
        -VkPipeline mGraphicsPipeline
        +Create(Device, SwapChain, PipelineDesc)
        +Destroy(Device)
        +BindUniformBuffer(Device, Buffer, binding)
    }

    class ForwardRenderer {
        -Device mDevice
        -SwapChain mSwapChain
        -Buffer mVertexBuffer
        -Buffer mIndexBuffer
        -Buffer mUniformBuffer
        -Pipeline mPipeline
        +Init()
        +Run()
        +Shutdown()
    }

    Device ..> DeviceDesc
    SwapChain ..> SwapChainDesc
    SwapChain --> Device
    Buffer ..> BufferDesc
    Buffer --> Device
    Pipeline ..> PipelineDesc
    Pipeline --> Device
    Pipeline --> SwapChain : RenderPass
    Pipeline --> Buffer : UBO
    ForwardRenderer *-- Device
    ForwardRenderer *-- SwapChain
    ForwardRenderer *-- Buffer
    ForwardRenderer *-- Pipeline
```

## Build & Run

1. Compile the shaders in `assets/shaders/`:
```bat
glslc triangle.vert -o triangle.vert.spv
glslc triangle.frag -o triangle.frag.spv
```
2. Open `AnvilRHI.slnx` in Visual Studio 2026 (`Debug | x64` or `Release | x64`) and run.
