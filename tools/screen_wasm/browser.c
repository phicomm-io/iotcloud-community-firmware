#include "lvgl.h"
#include "fast_image.h"
#include "screen.h"
#include "responsive_font.h"
#include "wallpaper.h"
#include <math.h>
#include <string.h>

static screen_model model;
static uint16_t custom[WALLPAPER_PIXELS];
static uint8_t font_data[SCREEN_RESOURCE_LIMIT];
static uint8_t upload[SCREEN_RESOURCE_LIMIT];

uint8_t *font_buffer(unsigned size) {
  return size <= sizeof(upload) ? upload : NULL;
}

unsigned set_font(unsigned size) {
  screen_resources font = {.cache = upload, .capacity = sizeof(upload)};
  if (size) {
    if (size > sizeof(upload) || !resources_validate(&font, size)) return 0;
    memcpy(font_data, upload, size);
    font.cache = font_data;
  }
  screen_font_resources = font;
  screen_ui_font_invalidate();
  return font.count;
}

uint16_t *wallpaper_buffer(void) { return custom; }

// The firmware reads the RGB565 rows after two 4 KiB bank headers.
static bool read_row(void *context, uint32_t address, void *data, size_t size) {
  unsigned offset = address - 8192;
  if (offset >= sizeof(custom) || size > sizeof(custom) - offset) return false;
  memcpy(data, (uint8_t *)custom + offset, size);
  return true;
}

void set_wallpaper(unsigned kind) {
  static uint16_t pixels[SCREEN_WIDTH * SCREEN_HEIGHT];
  wallpaper = (screen_wallpaper){.pixels = pixels, .wanted = kind, .read = read_row};
  if (kind == 4) wallpaper.crc = scene_crc32((uint8_t *)custom, sizeof(custom));
  for (unsigned row = 0; kind && !wallpaper.ready && row < WALLPAPER_HEIGHT; row++)
    wallpaper_poll(&wallpaper);
  model.appearance.wallpaper = kind;
  model.appearance.custom_crc = wallpaper.crc;
}

char *sample_text(void) {
  for (unsigned i = 0; i < model.scene.count; i++) {
    scene_item *item = &model.scene.item[i];
    if (item->type == SC_TEXT && item->binding == SC_BIND_EXTERNAL) return item->text;
  }
  return NULL;
}

static uint32_t rgba[SCREEN_WIDTH * SCREEN_HEIGHT];
static const uint32_t now = 119 * 60000;

static void flush(lv_disp_drv_t *driver, const lv_area_t *area, lv_color_t *pixels) {
  for (int y = area->y1; y <= area->y2; y++) {
    for (int x = area->x1; x <= area->x2; x++) {
      uint32_t rgb = lv_color_to32(*pixels++);
      rgba[y * SCREEN_WIDTH + x] = 0xff000000 | ((rgb & 255) << 16) |
                                   (rgb & 0xff00) | ((rgb >> 16) & 255);
    }
  }
  lv_disp_flush_ready(driver);
}

static void init_display(void) {
  static lv_color_t pixels[SCREEN_WIDTH * 32];
  static lv_disp_draw_buf_t buf;
  static lv_disp_drv_t driver;
  lv_init();
  lv_disp_draw_buf_init(&buf, pixels, NULL, SCREEN_WIDTH * 32);
  lv_disp_drv_init(&driver);
  driver.hor_res = SCREEN_WIDTH;
  driver.ver_res = SCREEN_HEIGHT;
  driver.draw_buf = &buf;
  driver.flush_cb = flush;
  driver.draw_ctx_init = screen_draw_ctx_init;
  lv_disp_drv_register(&driver);
}

static void sample_data(bool english) {
  screen_init(&model);
  model.network = model.battery_valid = model.clock_valid = true;
  model.battery_percent = 78;
  model.appearance.language = english;
  for (unsigned k = 0; k < 120; k++) {
    float values[] = {23.6f, 48, 630 + 95 * sinf(k * 0.12f), 12, 375, 0.03f};
    for (unsigned i = 0; i < SCREEN_METRICS; i++)
      screen_sample_set(&model, i, values[i], true, k * 60000);
    screen_record(&model, k * 60000);
  }
  model.weather = (screen_weather){.valid = true, .at = now, .ttl = 900000,
      .fields = 15, .temperature = 18.5, .feels = 17.2, .humidity = 56, .wind = 2.1};
  strcpy(model.weather.location, english ? "Guangzhou" : "广州");
  strcpy(model.weather.text, english ? "Cloudy" : "多云");
  model.reminders[0].id = 1;
  model.reminders[0].unread = true;
  strcpy(model.reminders[0].title, english ? "Open the window" : "打开窗户，通风换气");
  strcpy(model.reminders[0].text, english ? "Air the room for 15 minutes" : "开窗通风 15 分钟");
  strcpy(sample_text(), english ? "TC1 power: 128 W" : "TC1 功率 128 W");
}

uint32_t *render(unsigned page, unsigned theme, unsigned day, unsigned minutes, bool english,
                 unsigned opacity, unsigned dim, unsigned rail) {
  if (!model.scene.pages) {
    init_display();
    sample_data(english);
  }
  model.page = page % model.scene.pages;
  model.local_day = day;
  model.hour = minutes / 60;
  model.minute = minutes % 60;
  model.appearance.theme = theme;
  model.appearance.opacity = opacity;
  model.appearance.dim = dim;
  model.appearance.page_rail = rail;
  screen_ui(&model, now, true);
  lv_refr_now(NULL);
  return rgba;
}
