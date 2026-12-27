// Look Lab: a measuring tool. It asks for looks at the watch in several poses and records the
// motion sensor with a mark for every look, so that the wrist-raise detector of the watchfaces can be tuned on real data.
// The recording stays in memory; the end screen sends it to the log (see README.md).
#include <pebble.h>

#if defined(FAST)
#define MAX_SAMPLES 1200
#define DIV 10
#else
#define MAX_SAMPLES 5200  // 8.6 minutes at 10 Hz, enough even without a single tap
#define DIV 1
#endif

typedef struct { const char *title, *how; uint8_t looks; uint8_t secs; } Pose;  // looks 0: do not look, for secs
static const Pose POSES[] = {
  {"Standing", "Arm hanging down", 8, 0},
  {"At a desk", "Hand on the desk", 8, 0},
  {"Walking", "Walk normally", 6, 0},
  {"Leaning back", "Sofa, or lying down", 6, 0},
  {"Typing", "Type. Don't look.", 0, 30},
  {"Just walking", "Walk. Don't look.", 0, 30},
};
#define POSE_COUNT ((int)ARRAY_LENGTH(POSES))
enum { READY, REST, LOOK, QUIET, DONE };
// what each sample was taken in: pose * 8 + state, plus 64 when the watch was vibrating, plus 128 for the first sample
// after the tap by which the wearer says "now I see the display well"
typedef struct { int16_t x, y, z; uint8_t mark; } __attribute__((packed)) Sample;

static Sample *s_data;
static int s_count, s_sent = -1;
static int s_state = READY, s_pose, s_left;
static bool s_tapped, s_mark_tap;
static Window *s_win;
static TextLayer *s_top, *s_big, *s_low;
static char s_top_text[24], s_big_text[24], s_low_text[64];
static AppTimer *s_timer;

static void show(void) {
  const Pose *p = &POSES[s_pose];
  GColor back = GColorBlack;
  snprintf(s_top_text, sizeof s_top_text, "%d of %d", s_pose + 1, POSE_COUNT);
  switch (s_state) {
    case READY:
      snprintf(s_big_text, sizeof s_big_text, "%s", p->title);
      snprintf(s_low_text, sizeof s_low_text, "%s\nSELECT = start", p->how);
      break;
    case REST:
      snprintf(s_big_text, sizeof s_big_text, "Arm away");
      snprintf(s_low_text, sizeof s_low_text, "%s\n%d to go", p->how, s_left);
      break;
    case LOOK:
      back = GColorIslamicGreen;
      snprintf(s_big_text, sizeof s_big_text, "Look!");
      snprintf(s_low_text, sizeof s_low_text, s_tapped ? "Thanks, hold still" : "Tap the display\nwhen you see it well");
      break;
    case QUIET:
      snprintf(s_big_text, sizeof s_big_text, "%s", p->title);
      snprintf(s_low_text, sizeof s_low_text, "Don't look until\ntwo buzzes");
      break;
    default:
      s_top_text[0] = 0;
      if (s_sent < 0) { snprintf(s_big_text, sizeof s_big_text, "Done!"); snprintf(s_low_text, sizeof s_low_text, "Keep this open.\nSELECT = send"); }
      else if (s_sent < s_count) { snprintf(s_big_text, sizeof s_big_text, "Sending"); snprintf(s_low_text, sizeof s_low_text, "%d %%", s_sent * 100 / s_count); }
      else { snprintf(s_big_text, sizeof s_big_text, "Sent"); snprintf(s_low_text, sizeof s_low_text, "Keep this open.\nSELECT = again"); }
  }
  window_set_background_color(s_win, back);
  text_layer_set_text(s_top, s_top_text);
  text_layer_set_text(s_big, s_big_text);
  text_layer_set_text(s_low, s_low_text);
}

static void accel(AccelData *d, uint32_t n) {
  if (s_state == READY || s_state == DONE) return;
  for (uint32_t i = 0; i < n && s_count < MAX_SAMPLES; i++) {
    s_data[s_count++] = (Sample){d[i].x, d[i].y, d[i].z, s_pose * 8 + s_state + (d[i].did_vibrate ? 64 : 0) + (s_mark_tap ? 128 : 0)};
    s_mark_tap = false;
  }
}

static void next(void *ctx);
static void later(int ms) { s_timer = app_timer_register(ms / DIV, next, NULL); }
static void rest(void) { s_state = REST; later(4000 + rand() % 3000); }  // uneven, so that the look comes as a surprise
static void finish_pose(void) {
  s_state = ++s_pose < POSE_COUNT ? READY : DONE;
  if (s_state == DONE) { s_pose = POSE_COUNT - 1; accel_data_service_unsubscribe(); APP_LOG(APP_LOG_LEVEL_INFO, "done, %d samples", s_count); }
}
static void next(void *ctx) {
  s_timer = NULL;
  if (s_state == REST) { s_state = LOOK; s_tapped = false; vibes_short_pulse(); light_enable_interaction(); later(9000); }  // no tap: give up
  else if (s_state == LOOK) {
    vibes_double_pulse();
    if (--s_left > 0) rest(); else finish_pose();
  } else if (s_state == QUIET) { vibes_double_pulse(); light_enable_interaction(); finish_pose(); }
  show();
}

static void tapped(void) {
  if (s_state != LOOK || s_tapped) return;
  s_tapped = s_mark_tap = true;
  app_timer_cancel(s_timer);
  later(1200);
  show();
}
static void touch(const TouchEvent *e, void *ctx) { if (e->type == TouchEvent_Touchdown) tapped(); }

static void send(void *ctx) {
  char line[100];
  int len = snprintf(line, sizeof line, "D %d", s_sent);
  for (int i = 0; i < 4 && s_sent < s_count; i++, s_sent++) {
    Sample *a = &s_data[s_sent];
    len += snprintf(line + len, sizeof line - len, " %d,%d,%d,%d", a->x, a->y, a->z, a->mark);
  }
  APP_LOG(APP_LOG_LEVEL_INFO, "%s", line);
  if (s_sent < s_count) app_timer_register(40, send, NULL);
  else APP_LOG(APP_LOG_LEVEL_INFO, "sent %d", s_count);
  if (s_sent % 100 == 0 || s_sent == s_count) { light_enable_interaction(); show(); }
}

static void select_click(ClickRecognizerRef r, void *ctx) {
  if (s_state == LOOK) { tapped(); return; }  // the same as a tap, if the display does not feel it
  if (s_state == READY) {
    const Pose *p = &POSES[s_pose];
    if (p->looks) { s_left = p->looks; rest(); }
    else { s_state = QUIET; later(p->secs * 1000); }
    show();
  } else if (s_state == DONE && s_count && (s_sent < 0 || s_sent >= s_count)) { s_sent = 0; show(); send(NULL); }
}
#if defined(FAST)
// Presses SELECT by itself and stops once the recording is sent
static void robot(void *ctx) { if (s_sent < 0) { select_click(NULL, NULL); app_timer_register(700, robot, NULL); } }
#endif
// Leaving would lose the recording, so BACK does nothing once it has started; holding it still leaves
static void back_click(ClickRecognizerRef r, void *ctx) { if (!s_count) window_stack_pop_all(true); }
static void clicks(void *ctx) {
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

static TextLayer *text(Layer *root, GRect r, const char *font) {
  TextLayer *t = text_layer_create(r);
  text_layer_set_background_color(t, GColorClear);
  text_layer_set_text_color(t, GColorWhite);
  text_layer_set_font(t, fonts_get_system_font(font));
  text_layer_set_text_alignment(t, GTextAlignmentCenter);
  layer_add_child(root, text_layer_get_layer(t));
  return t;
}
static void load(Window *w) {
  Layer *root = window_get_root_layer(w);
  GRect b = layer_get_bounds(root);
  int m = b.size.h / 2;
  s_top = text(root, GRect(0, m - 82, b.size.w, 28), FONT_KEY_GOTHIC_24);
  s_big = text(root, GRect(0, m - 46, b.size.w, 40), FONT_KEY_BITHAM_30_BLACK);
  s_low = text(root, GRect(0, m + 6, b.size.w, 70), FONT_KEY_GOTHIC_24_BOLD);
  show();
}
static void unload(Window *w) { text_layer_destroy(s_top); text_layer_destroy(s_big); text_layer_destroy(s_low); }

int main(void) {
  s_data = malloc(MAX_SAMPLES * sizeof(Sample));
  if (!s_data) { APP_LOG(APP_LOG_LEVEL_ERROR, "no memory"); return 1; }
  srand(time(NULL));
  s_win = window_create();
  window_set_window_handlers(s_win, (WindowHandlers){.load = load, .unload = unload});
  window_set_click_config_provider(s_win, clicks);
  window_stack_push(s_win, true);
  touch_service_subscribe(touch, NULL);
#if defined(FAST)
  app_timer_register(700, robot, NULL);
#endif
  accel_data_service_subscribe(1, accel);  // one by one, so that a tap lands on the right sample
  accel_service_set_sampling_rate(ACCEL_SAMPLING_10HZ);
  APP_LOG(APP_LOG_LEVEL_INFO, "Look Lab ready, heap free %u", (unsigned)heap_bytes_free());
  APP_LOG(APP_LOG_LEVEL_INFO, "touch %d", touch_service_is_enabled());
  app_event_loop();
  touch_service_unsubscribe();
  window_destroy(s_win);
  free(s_data);
}
