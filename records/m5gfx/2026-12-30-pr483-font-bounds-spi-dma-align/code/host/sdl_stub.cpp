// Minimal SDL timing stubs for the headless host ASan test.  The test only
// instantiates LGFX_Sprite and Panel_FrameBufferBase; Panel_sdl is not used.
// Linking the real sdl2-compat dylib under ASan on macOS hangs in its library
// initializer, so only the timing calls needed by sdl/common.inl are provided.
#include <SDL2/SDL_stdinc.h>
#include <cstdint>

extern "C" {
Uint32 SDL_GetTicks(void) { return 0; }
Uint64 SDL_GetPerformanceCounter(void) { static Uint64 v = 0; return ++v; }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000000ULL; }
void SDL_Delay(Uint32) {}
}
