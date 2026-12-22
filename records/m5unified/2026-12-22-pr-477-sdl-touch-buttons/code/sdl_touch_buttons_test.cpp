#include <SDL.h>
#include <M5Unified.h>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <unistd.h>
#include <atomic>

static SDL_Window* g_win = nullptr;
static int g_w = 0, g_h = 0, g_ww = 0, g_wh = 0, g_offx = 0, g_offy = 0;
static int g_btnH = 0;

static void report(const char* name) {
  printf("OBS %-26s board=%d panel=%dx%d win=%dx%d btnH=%d A=%d B=%d C=%d PWR=%d",
         name, (int)M5.getBoard(), g_w, g_h, g_ww, g_wh, g_btnH,
         (int)M5.BtnA.isPressed(), (int)M5.BtnB.isPressed(),
         (int)M5.BtnC.isPressed(), (int)M5.BtnPWR.isPressed());
  int n = M5.Touch.getCount();
  if (n > 0) {
    auto raw = M5.Touch.getTouchPointRaw(0);
    auto& det = M5.Touch.getDetail(0);
    printf(" raw=(%d,%d) det=(%d,%d) tstate=0x%x n=%d",
           (int)raw.x, (int)raw.y, (int)det.x, (int)det.y, (unsigned)det.state, n);
  }
  printf("\n");
  fflush(stdout);
}

static void settle(const char* name) {
  SDL_Delay(60);
  for (int i = 0; i < 5; ++i) {
    M5.update();
    SDL_Delay(20);
  }
  report(name);
}

static void warp_panel(int px, int py) {
  SDL_WarpMouseInWindow(g_win, px + g_offx, py + g_offy);
  SDL_Delay(20);
}
static void warp_window(int wx, int wy) {
  SDL_WarpMouseInWindow(g_win, wx, wy);
  SDL_Delay(20);
}
static void mouse_btn(bool down) {
  SDL_Event e{};
  e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
  e.button.windowID = SDL_GetWindowID(g_win);
  e.button.button = SDL_BUTTON_LEFT;
  e.button.state = down ? SDL_PRESSED : SDL_RELEASED;
  e.button.clicks = 1;
  SDL_PushEvent(&e);
}
static void mouse_move(int wx, int wy) {
  SDL_Event e{};
  e.type = SDL_MOUSEMOTION;
  e.motion.windowID = SDL_GetWindowID(g_win);
  e.motion.x = wx; e.motion.y = wy;
  e.motion.xrel = 0; e.motion.yrel = 0;
  SDL_PushEvent(&e);
}
static void key_btn(SDL_Keycode k, bool down) {
  SDL_Event e{};
  e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
  e.key.windowID = SDL_GetWindowID(g_win);
  e.key.keysym.sym = k;
  e.key.state = down ? SDL_PRESSED : SDL_RELEASED;
  e.key.repeat = 0;
  SDL_PushEvent(&e);
}

static void press_panel(int px, int py) { warp_panel(px, py); mouse_btn(true); }
static void release_mouse() { mouse_btn(false); }

static void run_suite() {
  auto cfg = M5.config();
  cfg.clear_display = false;
  M5.begin(cfg);

  // Wait for the SDL window created by Panel_sdl::loop().
  for (int i = 0; i < 500 && !g_win; ++i) {
    g_win = SDL_GetKeyboardFocus();
    if (!g_win) g_win = SDL_GetMouseFocus();
    if (!g_win) SDL_Delay(10);
  }
  if (!g_win) {
    printf("FATAL no SDL window\n"); fflush(stdout);
    return;
  }
  g_w = M5.Display.width(); g_h = M5.Display.height();
  SDL_GetWindowSize(g_win, &g_ww, &g_wh);
  g_offx = (g_ww - g_w) / 2;
  g_offy = (g_wh - g_h) / 2;

  uint8_t ratio = (M5.getBoard() == m5gfx::board_t::board_M5CoreP4X) ? 32 : 64;
  M5.setTouchButtonHeightByRatio(ratio);
  g_btnH = M5.getTouchButtonHeight();

  const int y = g_h - 15;
  const int yAbove = 40;
  const int xA = g_w / 6;
  const int xB = g_w / 2;
  const int xC = g_w * 5 / 6;
  printf("INFO board=%d panel=%dx%d win=%dx%d off=%d,%d ratio=%u btnH=%d "
         "xA=%d xB=%d xC=%d y=%d tb_y=%d\n",
         (int)M5.getBoard(), g_w, g_h, g_ww, g_wh, g_offx, g_offy,
         (unsigned)ratio, g_btnH, xA, xB, xC, y, g_h - g_btnH);
  fflush(stdout);

  // Let steady-state update run once.
  settle("initial");

  // --- Keyboard ---------------------------------------------------------
  key_btn(SDLK_LEFT, true);  settle("key_A_down");
  key_btn(SDLK_LEFT, false); settle("key_A_up");
  key_btn(SDLK_UP, true);    settle("key_PWR_down");
  key_btn(SDLK_UP, false);   settle("key_PWR_up");

  // --- Touch buttons alone ---------------------------------------------
  press_panel(xA, y); settle("touch_A_down"); release_mouse(); settle("touch_A_up");
  press_panel(xB, y); settle("touch_B_down"); release_mouse(); settle("touch_B_up");
  press_panel(xC, y); settle("touch_C_down"); release_mouse(); settle("touch_C_up");
  press_panel(xB, yAbove); settle("touch_above_down"); release_mouse(); settle("touch_above_up");

  // --- Touch button + keyboard -----------------------------------------
  press_panel(xB, y); settle("combo_B_down");
  key_btn(SDLK_LEFT, true); settle("combo_B_plus_keyA");
  key_btn(SDLK_LEFT, false); settle("combo_B_after_keyA_up");
  release_mouse(); settle("combo_B_release");

  press_panel(xC, y); settle("combo2_C_down");
  key_btn(SDLK_UP, true); settle("combo2_C_plus_keyPWR");
  key_btn(SDLK_UP, false); settle("combo2_after_keyPWR_up");
  release_mouse(); settle("combo2_release");

  // --- Moving touch within the same button ------------------------------
  press_panel(xC, y); settle("move_within_start");
  warp_panel(xC + 10, y); mouse_move(xC + 10 + g_offx, y + g_offy); settle("move_within_C");
  release_mouse(); settle("move_within_release");

  // --- Moving touch from C to A -----------------------------------------
  press_panel(xC, y); settle("move_C_to_A_start");
  warp_panel(xA, y); mouse_move(xA + g_offx, y + g_offy); settle("move_C_to_A");
  release_mouse(); settle("move_C_to_A_release");

  // --- Keyboard A held + touch drag from above into B -------------------
  key_btn(SDLK_LEFT, true); settle("drag_keyA_down");
  press_panel(xB, yAbove); settle("drag_from_above_down");
  warp_panel(xB, y); mouse_move(xB + g_offx, y + g_offy); settle("drag_into_B");
  release_mouse(); settle("drag_release");
  key_btn(SDLK_LEFT, false); settle("drag_keyA_up");

  // --- Out-of-panel frame clicks (only when SDL frame image is active) --
  if (g_offx > 0 || g_offy > 0) {
    // Window coordinates in the frame area to the right of the panel.
    // y_window corresponds to panel y (= g_h-15), which is inside the button strip.
    int yw = y + g_offy;
    warp_window(g_offx + g_w, yw); mouse_btn(true); settle("frame_right_edge_click");
    release_mouse(); settle("frame_right_edge_up");
    warp_window(g_offx + g_w + 20, yw); mouse_btn(true); settle("frame_right_out_click");
    release_mouse(); settle("frame_right_out_up");
    warp_window(g_offx - 20, yw); mouse_btn(true); settle("frame_left_out_click");
    release_mouse(); settle("frame_left_out_up");
    // Sanity: the same panel button area still works.
    warp_window(xB + g_offx, yw); mouse_btn(true); settle("frame_panel_B_down");
    release_mouse(); settle("frame_panel_B_up");
  }
  printf("NOTE multi-finger / multi-touch: NOT RUN (SDL backend exposes a single mouse touch point)\n");
  fflush(stdout);
  // SDL dummy-driver teardown can block on close; all output is already flushed.
  _exit(0);
}

int main(int, char**) {
  if (lgfx::Panel_sdl::setup()) return 1;
  std::atomic<bool> done{false};
  std::thread th([&done] {
    run_suite();
    done.store(true);
    for (int i = 0; i < 3; ++i) {
      SDL_Event e{}; e.type = SDL_QUIT; SDL_PushEvent(&e);
      SDL_Delay(20);
    }
  });
  int idle = 0;
  while (lgfx::Panel_sdl::loop() == 0) {
    if (done.load() && ++idle > 300) { break; }
  }
  th.join();
  return lgfx::Panel_sdl::close();
}
