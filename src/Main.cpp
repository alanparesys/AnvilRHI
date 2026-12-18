////
// AnvilRHI
////

#include "../tests/ForwardRenderer/ForwardRenderer.h"

int main()
{
    ForwardRenderer renderer;
    renderer.Init();
    renderer.Run();
    renderer.Shutdown();
    return 0;
}