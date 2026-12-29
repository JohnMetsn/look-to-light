// The smallest watchface that lights up when you look at it.
#include <pebble.h>
#include "look_watch.h"

static Window *s_win;
static TextLayer *s_time;

static void accel_handler(AccelData *d, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    if (look_shaken(&d[i])) continue;
    switch (look_feed(d[i].x, d[i].y, d[i].z)) {
      case LOOK_STARTED: look_light(); break;  // and start your animation here
      case LOOK_ENDED: break;                  // and stop it here: nobody is looking any more
      default: break;
    }
  }
  look_pace();
}

static void tick(struct tm *t, TimeUnits changed) {
  static char text[8];
  strftime(text, sizeof text, clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  text_layer_set_text(s_time, text);
}

int main(void) {
  s_win = window_create();
  window_stack_push(s_win, false);
  Layer *root = window_get_root_layer(s_win);
  GRect b = layer_get_bounds(root);
  s_time = text_layer_create(GRect(0, b.size.h / 2 - 30, b.size.w, 50));
  text_layer_set_font(s_time, fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD));
  text_layer_set_text_alignment(s_time, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(s_time));
  time_t now = time(NULL);
  tick(localtime(&now), MINUTE_UNIT);
  tick_timer_service_subscribe(MINUTE_UNIT, tick);
  look_subscribe(accel_handler);
  app_event_loop();
  accel_data_service_unsubscribe();
  tick_timer_service_unsubscribe();
  text_layer_destroy(s_time);
  window_destroy(s_win);
}
