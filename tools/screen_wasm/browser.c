#include "lvgl.h"
#include "fast_image.h"
#include "screen.h"
#include <math.h>
#include <string.h>

static screen_model model;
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
  for (unsigned i = 0; i < model.scene.count; i++) {
    scene_item *item = &model.scene.item[i];
    if (item->type == SC_TEXT && item->binding == SC_BIND_EXTERNAL)
      strcpy(item->text, english ? "TC1 power: 128 W" : "TC1 功率 128 W");
  }
}

uint32_t *render(unsigned page, unsigned theme, unsigned day, unsigned minutes, bool english) {
  if (!model.scene.pages) {
    init_display();
    sample_data(english);
  }
  model.page = page % model.scene.pages;
  model.local_day = day;
  model.hour = minutes / 60;
  model.minute = minutes % 60;
  if (model.appearance.theme != theme) {
    model.appearance.theme = theme;
    model.appearance.revision++;
  }
  screen_ui(&model, now, true);
  lv_refr_now(NULL);
  return rgba;
}
