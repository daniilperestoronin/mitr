/**
 * test_font_manager.c - Smoke tests for font manager
 */

#include "font_manager.h"
#include "test_framework.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <stdlib.h>

static const char *TEST_FONTS[] = {
    "/System/Library/Fonts/Menlo.ttc",
    "/System/Library/Fonts/SFNSMono.ttf",
    "/System/Library/Fonts/Monaco.ttf",
    "/System/Library/Fonts/Courier.ttc",
    "/System/Library/Fonts/Supplemental/Courier New.ttf",
    "/System/Library/Fonts/Courier.dfont",
    "/System/Library/Fonts/Monaco.dfont",
    "/Library/Fonts/Courier New.ttf",
    "/System/Library/Fonts/Supplemental/Arial Unicode.ttf",
    "/Library/Fonts/Arial Unicode.ttf",
    "/System/Library/Fonts/Supplemental/AppleGothic.ttf",
    "/System/Library/Fonts/Hiragino Sans GB.ttc",
    "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
    "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
    "/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf",
    nullptr,
};

static const uint32_t FALLBACK_PROBE_CPS[] = {
    0x4E00, /* CJK 一 */
    0x3042, /* Hiragana あ */
    0x0416, /* Cyrillic Ж */
    0x03B1, /* Greek α */
    0x05D0, /* Hebrew א */
    0xFF01, /* fullwidth ! */
};

static bool sdl_video_ready(void) {
  if (setenv("SDL_VIDEODRIVER", "dummy", 1) != 0) {
    return false;
  }
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    SDL_Quit();
    return false;
  }
  return true;
}

static bool font_file_readable(const char *path) {
  FILE *f;

  if (!path) {
    return false;
  }
  f = fopen(path, "r");
  if (!f) {
    return false;
  }
  fclose(f);
  return true;
}

TEST(font_manager_smoke_init_destroy) {
  if (!sdl_video_ready()) {
    TEST_FAIL("SDL dummy video initialization failed");
  }

  SDL_Window *window =
      SDL_CreateWindow("mitr-test", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 320, 240, SDL_WINDOW_HIDDEN);
  if (!window) {
    SDL_Quit();
    TEST_FAIL("SDL window creation failed");
  }

  SDL_Renderer *sdl_renderer =
      SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  if (!sdl_renderer) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL software renderer creation failed");
  }

  FontManager *font_manager =
      font_manager_init(nullptr, nullptr, nullptr, 16, sdl_renderer);
  if (!font_manager) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("Font manager initialization failed; check installed test fonts");
  }

  int width = 0;
  int height = 0;
  font_manager_get_char_size(font_manager, &width, &height);
  ASSERT_TRUE(width > 0);
  ASSERT_TRUE(height > 0);

  SDL_Rect src = {0};
  int glyph_w = 0;
  int glyph_h = 0;
  SDL_Texture *atlas = font_manager_get_glyph(
      font_manager, 'X', COLOR_WHITE, COLOR_BLACK, 0, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  ASSERT_TRUE(glyph_w > 0);
  ASSERT_TRUE(glyph_h > 0);

  atlas = font_manager_get_glyph(font_manager, 'I', COLOR_WHITE, COLOR_BLACK,
                                 ATTR_ITALIC, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  ASSERT_TRUE(glyph_w > 0);
  ASSERT_TRUE(glyph_h > 0);

  atlas =
      font_manager_get_glyph(font_manager, 'B', COLOR_WHITE, COLOR_BLACK,
                             ATTR_BOLD | ATTR_ITALIC, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  ASSERT_TRUE(glyph_w > 0);
  ASSERT_TRUE(glyph_h > 0);

  font_manager_clear_cache(font_manager);
  font_manager_destroy(font_manager);
  font_manager_destroy(nullptr);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

TEST(font_manager_missing_fallback_does_not_crash) {
  SDL_Window *window;
  SDL_Renderer *sdl_renderer;
  FontManager *font_manager;
  SDL_Rect src = {0};
  int glyph_w = 0;
  int glyph_h = 0;
  SDL_Texture *atlas;

  if (!sdl_video_ready()) {
    TEST_FAIL("SDL dummy video initialization failed");
  }

  window =
      SDL_CreateWindow("mitr-test", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 320, 240, SDL_WINDOW_HIDDEN);
  if (!window) {
    SDL_Quit();
    TEST_FAIL("SDL window creation failed");
  }

  sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  if (!sdl_renderer) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL software renderer creation failed");
  }

  font_manager = font_manager_init(
      nullptr, nullptr, "/no/such/mitr-fallback.ttf", 16, sdl_renderer);
  if (!font_manager) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("Font manager initialization failed; check installed test fonts");
  }

  atlas = font_manager_get_glyph(font_manager, 'A', COLOR_WHITE, COLOR_BLACK, 0,
                                 &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  ASSERT_TRUE(glyph_w > 0);

  atlas = font_manager_get_glyph(font_manager, 0x4E00, COLOR_WHITE, COLOR_BLACK,
                                 0, &src, &glyph_w, &glyph_h);
  /* Missing CJK may be '?' / .notdef; must not crash. */
  (void)atlas;

  font_manager_destroy(font_manager);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

TEST(font_manager_fallback_rasterizes_missing_glyph) {
  SDL_Window *window;
  SDL_Renderer *sdl_renderer;
  FontManager *font_manager;
  const char *primary = nullptr;
  const char *fallback = nullptr;
  uint32_t probe = 0;
  SDL_Rect src = {0};
  int glyph_w = 0;
  int glyph_h = 0;
  SDL_Texture *atlas;

  if (!sdl_video_ready()) {
    TEST_FAIL("SDL dummy video initialization failed");
  }

  window =
      SDL_CreateWindow("mitr-test", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 320, 240, SDL_WINDOW_HIDDEN);
  if (!window) {
    SDL_Quit();
    TEST_FAIL("SDL window creation failed");
  }

  sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  if (!sdl_renderer) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL software renderer creation failed");
  }

  if (TTF_Init() < 0) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL_ttf initialization failed");
  }

  for (int i = 0; TEST_FONTS[i] != nullptr && probe == 0; i++) {
    TTF_Font *a;

    if (!font_file_readable(TEST_FONTS[i])) {
      continue;
    }
    a = TTF_OpenFont(TEST_FONTS[i], 16);
    if (!a) {
      continue;
    }
    for (int j = 0; TEST_FONTS[j] != nullptr && probe == 0; j++) {
      TTF_Font *b;

      if (i == j || !font_file_readable(TEST_FONTS[j])) {
        continue;
      }
      b = TTF_OpenFont(TEST_FONTS[j], 16);
      if (!b) {
        continue;
      }
      for (size_t k = 0; k < ARRAY_SIZE(FALLBACK_PROBE_CPS); k++) {
        uint32_t cp = FALLBACK_PROBE_CPS[k];
        if (TTF_GlyphIsProvided32(a, cp) == 0 &&
            TTF_GlyphIsProvided32(b, cp) != 0) {
          primary = TEST_FONTS[i];
          fallback = TEST_FONTS[j];
          probe = cp;
          break;
        }
      }
      TTF_CloseFont(b);
    }
    TTF_CloseFont(a);
  }

  if (probe == 0 || !primary || !fallback) {
    TTF_Quit();
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("No usable primary/fallback font pair; install test fonts");
  }

  TTF_Quit();

  font_manager =
      font_manager_init(nullptr, primary, fallback, 16, sdl_renderer);
  if (!font_manager) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("Font manager initialization failed; check installed test fonts");
  }

  atlas = font_manager_get_glyph(font_manager, probe, COLOR_WHITE, COLOR_BLACK,
                                 0, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  ASSERT_TRUE(glyph_w > 0);
  ASSERT_TRUE(glyph_h > 0);

  font_manager_destroy(font_manager);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}

static void test_utf8(uint32_t cp, char out[5]) {
  if (cp < 0x80u) {
    out[0] = (char)cp;
    out[1] = '\0';
  } else if (cp < 0x800u) {
    out[0] = (char)(0xC0u | (cp >> 6));
    out[1] = (char)(0x80u | (cp & 0x3Fu));
    out[2] = '\0';
  } else if (cp < 0x10000u) {
    out[0] = (char)(0xE0u | (cp >> 12));
    out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
    out[2] = (char)(0x80u | (cp & 0x3Fu));
    out[3] = '\0';
  } else {
    out[0] = (char)(0xF0u | (cp >> 18));
    out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
    out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
    out[3] = (char)(0x80u | (cp & 0x3Fu));
    out[4] = '\0';
  }
}

/* Ink in the middle of the bitmap. Menlo's .notdef box is hollow there;
 * Apple Symbols' U+231A WATCH is not. */
static int surface_center_opaque(SDL_Surface *surface) {
  int x0;
  int x1;
  int y0;
  int y1;
  int count = 0;

  if (!surface || surface->format->BytesPerPixel != 4 || surface->w < 4 ||
      surface->h < 4) {
    return -1;
  }
  x0 = surface->w / 4;
  x1 = surface->w - x0;
  y0 = surface->h / 4;
  y1 = surface->h - y0;
  if (SDL_LockSurface(surface) < 0) {
    return -1;
  }
  for (int y = y0; y < y1; y++) {
    const Uint8 *row =
        (const Uint8 *)surface->pixels + (size_t)y * (size_t)surface->pitch;
    for (int x = x0; x < x1; x++) {
      Uint32 px = *(const Uint32 *)(const void *)(row + (size_t)x * 4u);
      Uint8 r;
      Uint8 g;
      Uint8 b;
      Uint8 a;

      SDL_GetRGBA(px, surface->format, &r, &g, &b, &a);
      if (a > 16) {
        count++;
      }
    }
  }
  SDL_UnlockSurface(surface);
  return count;
}

static int font_center_opaque(const char *path, int size, uint32_t cp) {
  TTF_Font *font;
  SDL_Color fg = {255, 255, 255, 255};
  SDL_Surface *surface;
  char utf8[5];
  int count;

  font = TTF_OpenFont(path, size);
  if (!font) {
    return -1;
  }
  test_utf8(cp, utf8);
  surface = TTF_RenderUTF8_Blended(font, utf8, fg);
  TTF_CloseFont(font);
  if (!surface) {
    return -1;
  }
  count = surface_center_opaque(surface);
  SDL_FreeSurface(surface);
  return count;
}

static int atlas_center_opaque(SDL_Renderer *renderer, SDL_Texture *atlas,
                               SDL_Rect src) {
  SDL_Surface *shot;
  int count;

  if (src.w < 1 || src.h < 1) {
    return -1;
  }
  shot = SDL_CreateRGBSurfaceWithFormat(0, src.w, src.h, 32,
                                        SDL_PIXELFORMAT_ARGB8888);
  if (!shot) {
    return -1;
  }
  if (SDL_SetRenderTarget(renderer, atlas) < 0 ||
      SDL_RenderReadPixels(renderer, &src, SDL_PIXELFORMAT_ARGB8888,
                           shot->pixels, shot->pitch) < 0) {
    SDL_SetRenderTarget(renderer, nullptr);
    SDL_FreeSurface(shot);
    return -1;
  }
  SDL_SetRenderTarget(renderer, nullptr);
  count = surface_center_opaque(shot);
  SDL_FreeSurface(shot);
  return count;
}

/* Compare alpha coverage with a filtered reference, not just its dimensions.
 * Nearest-neighbor reduction can omit entire strokes of a small symbol. */
static bool atlas_matches_filtered_glyph(SDL_Renderer *renderer,
                                         SDL_Texture *atlas, SDL_Rect src,
                                         SDL_Surface *raw) {
  uint32_t actual[64 * 64];
  uint32_t expected[64 * 64];
  if (src.w < 1 || src.h < 1 || src.w > 64 || src.h > 64) {
    return false;
  }
  SDL_Texture *input = SDL_CreateTextureFromSurface(renderer, raw);
  SDL_Texture *target =
      SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                        SDL_TEXTUREACCESS_TARGET, src.w, src.h);
  bool valid = input && target;
  if (valid) {
    valid =
        SDL_SetTextureBlendMode(input, SDL_BLENDMODE_NONE) == 0 &&
        SDL_SetTextureScaleMode(input, SDL_ScaleModeLinear) == 0 &&
        SDL_SetRenderTarget(renderer, target) == 0 &&
        SDL_RenderCopy(renderer, input, nullptr, nullptr) == 0 &&
        SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGBA8888,
                             expected, src.w * (int)sizeof(uint32_t)) == 0 &&
        SDL_SetRenderTarget(renderer, atlas) == 0 &&
        SDL_RenderReadPixels(renderer, &src, SDL_PIXELFORMAT_RGBA8888, actual,
                             src.w * (int)sizeof(uint32_t)) == 0;
  }
  SDL_SetRenderTarget(renderer, nullptr);
  SDL_DestroyTexture(target);
  SDL_DestroyTexture(input);
  if (!valid) {
    return false;
  }
  for (int i = 0; i < src.w * src.h; i++) {
    if (abs((int)(actual[i] & 255u) - (int)(expected[i] & 255u)) > 1) {
      return false;
    }
  }
  return true;
}

/* Compare to the unscaled face, allowing at most one pixel of rounding.
 * Merely fitting inside the cell does not establish that the shape survives. */
static bool fallback_preserves_aspect(SDL_Renderer *renderer, FontManager *fm,
                                      TTF_Font *reference, uint32_t cp,
                                      uint8_t attributes) {
  char utf8[5];
  int style = TTF_STYLE_NORMAL;
  if (attributes & ATTR_BOLD) {
    style |= TTF_STYLE_BOLD;
  }
  if (attributes & ATTR_ITALIC) {
    style |= TTF_STYLE_ITALIC;
  }
  TTF_SetFontStyle(reference, style);
  test_utf8(cp, utf8);
  SDL_Surface *raw =
      TTF_RenderUTF8_Blended(reference, utf8, (SDL_Color){255, 255, 255, 255});
  if (!raw) {
    return false;
  }
  int cw, ch;
  font_manager_get_char_size(fm, &cw, &ch);
  bool valid = true;
  for (int repeat = 0; repeat < 3; repeat++) {
    SDL_Rect src;
    int w, h;
    SDL_Texture *atlas = font_manager_get_glyph(
        fm, cp, COLOR_WHITE, COLOR_BLACK, attributes, &src, &w, &h);
    if (!atlas) {
      valid = false;
      break;
    }
    valid = valid && w > 0 && h > 0 && w <= cw && h <= ch && w <= raw->w &&
            h <= raw->h &&
            abs(w * raw->h - h * raw->w) <= mitr_max(raw->w, raw->h);
    valid = atlas_matches_filtered_glyph(renderer, atlas, src, raw) && valid;
    /* Exercise a cache hit, then regeneration after clearing the atlas. */
    if (repeat == 1) {
      font_manager_clear_cache(fm);
    }
  }
  SDL_FreeSurface(raw);
  return valid;
}

TEST(font_manager_watch_preserves_aspect) {
#if defined(__APPLE__)
  const char *primary = "/System/Library/Fonts/Menlo.ttc";
#else
  const char *primary = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
#endif
  const char *candidates[] = {
      "/System/Library/Fonts/Apple Symbols.ttf",
      "/usr/share/fonts/truetype/noto/NotoSansSymbols2-Regular.ttf",
      "/usr/share/fonts/noto/NotoSansSymbols2-Regular.ttf",
      "/usr/share/fonts/truetype/freefont/FreeSerif.ttf",
  };
  const char *fallback = nullptr;
  for (size_t i = 0; i < ARRAY_SIZE(candidates); i++) {
    if (font_file_readable(candidates[i])) {
      fallback = candidates[i];
      break;
    }
  }
  ASSERT_NOT_NULL(fallback);
  ASSERT_TRUE(sdl_video_ready());
  SDL_Window *window =
      SDL_CreateWindow("aspect-test", 0, 0, 320, 200, SDL_WINDOW_HIDDEN);
  ASSERT_NOT_NULL(window);
  SDL_Renderer *sdl = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  ASSERT_NOT_NULL(sdl);
  bool valid = true;
  const uint8_t styles[] = {ATTR_NONE, ATTR_BOLD, ATTR_ITALIC,
                            ATTR_BOLD | ATTR_ITALIC};
  for (int size = 16; size <= 32; size += 16) {
    FontManager *fm = font_manager_init(nullptr, primary, fallback, size, sdl);
    ASSERT_NOT_NULL(fm);
    TTF_Font *reference = TTF_OpenFont(fallback, size);
    ASSERT_NOT_NULL(reference);
    ASSERT_TRUE(TTF_GlyphIsProvided32(reference, 0x231A) != 0);
    for (size_t i = 0; i < ARRAY_SIZE(styles); i++) {
      valid =
          fallback_preserves_aspect(sdl, fm, reference, 0x231A, styles[i]) &&
          valid;
    }
    TTF_CloseFont(reference);
    font_manager_destroy(fm);
  }
  SDL_DestroyRenderer(sdl);
  SDL_DestroyWindow(window);
  SDL_Quit();
  ASSERT_TRUE(valid);
}

TEST(font_manager_watch_uses_system_fallback) {
  const int size = 32;
  const uint32_t watch = 0x231A;
  const char *primary_path = nullptr;
  SDL_Window *window;
  SDL_Renderer *sdl_renderer;
  FontManager *font_manager;
  SDL_Texture *atlas;
  SDL_Rect src = {0};
  int glyph_w = 0;
  int glyph_h = 0;
  int box_ink;
  int drawn;

  if (!sdl_video_ready()) {
    TEST_FAIL("SDL dummy video initialization failed");
  }
  if (TTF_Init() < 0) {
    SDL_Quit();
    TEST_FAIL("SDL_ttf initialization failed");
  }
  for (size_t i = 0; TEST_FONTS[i] != nullptr; i++) {
    TTF_Font *font;
    if (!font_file_readable(TEST_FONTS[i])) {
      continue;
    }
    font = TTF_OpenFont(TEST_FONTS[i], size);
    if (font && TTF_GlyphIsProvided32(font, watch) == 0) {
      primary_path = TEST_FONTS[i];
      TTF_CloseFont(font);
      break;
    }
    if (font) {
      TTF_CloseFont(font);
    }
  }
  if (!primary_path) {
    TTF_Quit();
    SDL_Quit();
    TEST_FAIL("No primary font without U+231A; install test fonts");
  }
  box_ink = font_center_opaque(primary_path, size, watch);
  TTF_Quit();

  window =
      SDL_CreateWindow("mitr-test", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 320, 240, SDL_WINDOW_HIDDEN);
  if (!window) {
    SDL_Quit();
    TEST_FAIL("SDL window creation failed");
  }
  sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  if (!sdl_renderer) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL software renderer creation failed");
  }
  font_manager =
      font_manager_init("monospace", primary_path, nullptr, size, sdl_renderer);
  if (!font_manager) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("Font manager initialization failed; check installed test fonts");
  }

  atlas = font_manager_get_glyph(font_manager, watch, COLOR_WHITE, COLOR_BLACK,
                                 0, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  drawn = atlas_center_opaque(sdl_renderer, atlas, src);
  ASSERT_TRUE(box_ink >= 0);
  ASSERT_TRUE(drawn > box_ink);

  int cell_w, cell_h;
  font_manager_get_char_size(font_manager, &cell_w, &cell_h);
  bool fits = true;
  const uint8_t styles[] = {ATTR_NONE, ATTR_BOLD, ATTR_ITALIC,
                            ATTR_BOLD | ATTR_ITALIC};
  for (size_t i = 0; i < ARRAY_SIZE(styles); i++) {
    /* Both cache misses and hits must return a complete, fitted symbol. */
    for (int repeat = 0; repeat < 2; repeat++) {
      atlas =
          font_manager_get_glyph(font_manager, watch, COLOR_WHITE, COLOR_BLACK,
                                 styles[i], &src, &glyph_w, &glyph_h);
      ASSERT_NOT_NULL(atlas);
      fits = fits && glyph_w <= cell_w && glyph_h <= cell_h;
    }
  }

  font_manager_destroy(font_manager);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
  ASSERT_TRUE(fits);
}

#if defined(__APPLE__)
TEST(font_manager_watch_uses_symbol_face) {
  static const char menlo_path[] = "/System/Library/Fonts/Menlo.ttc";
  static const char symbols_path[] = "/System/Library/Fonts/Apple Symbols.ttf";
  const int size = 32;
  const uint32_t watch = 0x231A;
  SDL_Window *window;
  SDL_Renderer *sdl_renderer;
  FontManager *font_manager;
  TTF_Font *menlo;
  TTF_Font *symbols;
  SDL_Texture *atlas;
  SDL_Rect src = {0};
  int glyph_w = 0;
  int glyph_h = 0;
  int box_ink;
  int watch_ink;
  int drawn;

  if (!font_file_readable(menlo_path) || !font_file_readable(symbols_path)) {
    TEST_FAIL("The macOS symbol test requires Menlo and Apple Symbols");
  }
  if (!sdl_video_ready()) {
    TEST_FAIL("SDL dummy video initialization failed");
  }
  if (TTF_Init() < 0) {
    SDL_Quit();
    TEST_FAIL("SDL_ttf initialization failed");
  }
  menlo = TTF_OpenFont(menlo_path, size);
  symbols = TTF_OpenFont(symbols_path, size);
  if (!menlo || !symbols || TTF_GlyphIsProvided32(menlo, watch) != 0 ||
      TTF_GlyphIsProvided32(symbols, watch) == 0) {
    if (menlo) {
      TTF_CloseFont(menlo);
    }
    if (symbols) {
      TTF_CloseFont(symbols);
    }
    TTF_Quit();
    SDL_Quit();
    TEST_FAIL("Unexpected Menlo/Apple Symbols coverage for U+231A");
  }
  TTF_CloseFont(menlo);
  TTF_CloseFont(symbols);

  box_ink = font_center_opaque(menlo_path, size, watch);
  watch_ink = font_center_opaque(symbols_path, size, watch);
  TTF_Quit();

  window =
      SDL_CreateWindow("mitr-test", SDL_WINDOWPOS_UNDEFINED,
                       SDL_WINDOWPOS_UNDEFINED, 320, 240, SDL_WINDOW_HIDDEN);
  if (!window) {
    SDL_Quit();
    TEST_FAIL("SDL window creation failed");
  }
  sdl_renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
  if (!sdl_renderer) {
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("SDL software renderer creation failed");
  }

  /* Fallback is Menlo too, so it cannot supply U+231A. */
  font_manager =
      font_manager_init(nullptr, menlo_path, menlo_path, size, sdl_renderer);
  if (!font_manager) {
    SDL_DestroyRenderer(sdl_renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    TEST_FAIL("Font manager initialization failed; check installed test fonts");
  }

  atlas = font_manager_get_glyph(font_manager, watch, COLOR_WHITE, COLOR_BLACK,
                                 0, &src, &glyph_w, &glyph_h);
  ASSERT_NOT_NULL(atlas);
  drawn = atlas_center_opaque(sdl_renderer, atlas, src);
  ASSERT_TRUE(box_ink >= 0);
  ASSERT_TRUE(watch_ink > box_ink);
  ASSERT_TRUE(drawn > box_ink);

  font_manager_destroy(font_manager);
  SDL_DestroyRenderer(sdl_renderer);
  SDL_DestroyWindow(window);
  SDL_Quit();
}
#endif

void run_font_manager_tests(void) {
  printf("\n" TERM_COLOR_YELLOW
         "=== Font Manager Smoke Tests ===" TERM_COLOR_RESET "\n");
  RUN_TEST(font_manager_smoke_init_destroy);
  RUN_TEST(font_manager_missing_fallback_does_not_crash);
  RUN_TEST(font_manager_fallback_rasterizes_missing_glyph);
  RUN_TEST(font_manager_watch_uses_system_fallback);
  RUN_TEST(font_manager_watch_preserves_aspect);
#if defined(__APPLE__)
  RUN_TEST(font_manager_watch_uses_symbol_face);
#endif
}
