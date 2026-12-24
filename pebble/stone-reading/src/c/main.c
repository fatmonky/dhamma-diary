// PROTOTYPE, throwaway. Question: what do the watch's two reading screens show, and how do you reach them from the stone?
//   Up (or a quick swipe down) opens Today; Down (or a quick swipe up) opens tonight's passage.
//   On either: Select = next look, hold Select = next sample. See reading.h.
// Grown from ../stone-at-hand (Stone Face). Your own logs are real and kept on the watch; the "phone's" logs and passages are samples.
#include <pebble.h>
#include "variant.h"

#define CX 100
#define CY (FACE ? 130 : 92)
#define SLIDE_CY 114      // a slide uses the whole screen
#define AWAKE_MS 10000    // Stone Face: touch works this long after the last use
#define LEAVE_MS 20000    // Stone Button: goes back to the watchface if left alone this long
#define R 46
#define TRAVEL 80        // finger travel from in between to either end
#define FOLLOW 48        // how far the stone itself moves
#define BTN_ARM_MS 350   // Up/Down: shorter than this is a tap, which opens a reading screen
#define ARM_MS 200       // hold still this long before a slide can start (as on the phone)
#define LOG_MS 800
#define CONFIRM_MS 10000
#define UNDO_TOP 184      // the Undo bar; touches from a little above it count too
#define STEP_MS 10000    // step buttons: forget an unfinished choice after this

enum { LOOK_GRAIN, LOOK_RINGS, LOOK_ROUGH };
enum { BUZZ_DENSER, BUZZ_STEPS, BUZZ_OFF };
enum { BTN_HOLD, BTN_STEPS };
enum { GREY_DOTS, GREY_FLAT };
static int s_look = LOOK_RINGS, s_buzz, s_btn, s_grey;

static Window *s_win, *s_menu_win;
static Layer *s_layer;
static MenuLayer *s_menu;
static AppTimer *s_frame, *s_buzz_timer;

static bool s_black;            // the displayed stone
static bool s_pressed, s_sliding, s_touching, s_stepping, s_fired;
static int s_noise = 50;        // 0 still .. 100 noisy
static int s_noise_milli = 50000;
static int s_offset, s_shade;   // s_shade: 0 black .. 255 white, eased
static int s_flip;              // 0, or 1..FLIP_FRAMES while flipping
#define FLIP_FRAMES 10
static uint32_t s_t0, s_last_ms, s_confirm_until, s_step_until;
static int s_x0, s_y0;
static bool s_up_held, s_down_held;
static char s_msg[96];
static bool s_can_undo;
static int s_last_word = 2;
static uint32_t s_seed;
enum { GUARD_BUTTON, GUARD_DOUBLE, GUARD_NONE };
static int s_guard;
static bool s_awake = !FACE, s_visible, s_subscribed, s_woke, s_by_touch;
static AppTimer *s_awake_timer, *s_leave_timer, *s_menu_timer;
typedef struct { int16_t min; uint8_t noise, what; } Log;   // min: minutes since 03:00; noise 0..100, or PLAIN; what: 0 none, 1 white, 2 black, +4 by touch
#define PLAIN 200
#define MAXLOG 60
static struct { int32_t day, n; Log log[MAXLOG]; } s_day;   // this watch's own logs, oldest first
static Log s_phone[48]; static int s_phone_n;               // sample logs, as if from the phone
enum { AT_FACE, AT_TODAY, AT_PASSAGE };
static int s_at, s_pull;                                    // s_pull: how far the reading screen still has to travel in
static int s_batt0; static time_t s_batt_t;
// Measured during the last slide, shown in the menu.
static int s_frames, s_samples; static uint32_t s_slide_start; static char s_stats[48] = "No slide yet";

static uint32_t now_ms(void) {   // never runs backwards: the clock's seconds and milliseconds can disagree for a moment
  static uint32_t last; time_t s; uint16_t ms; time_ms(&s, &ms);
  uint32_t t = (uint32_t)s * 1000u + ms; int32_t d = t - last; if (!last || d > 0 || d < -2000) last = t; return last;
}
static int clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static uint32_t hash(uint32_t a, uint32_t b) {
  uint32_t x = a * 2654435761u ^ (b + 0x9e3779b9u) * 2246822519u; x ^= x >> 15; x *= 3266489917u; return x ^ (x >> 13);
}
static const char *WORDS[] = { "very still", "fairly still", "in between", "fairly noisy", "very noisy" };
static int word_of(int n) { return n < 20 ? 0 : n < 40 ? 1 : n < 60 ? 2 : n < 80 ? 3 : 4; }

// ---------------------------------------------------------------- vibration
static void pulse(uint32_t ms) {
  static uint32_t seg[1]; seg[0] = ms;
  vibes_enqueue_custom_pattern((VibePattern){ .durations = seg, .num_segments = 1 });
}
static void two_pulses(void) {
  static const uint32_t seg[] = { 40, 80, 40 };
  vibes_cancel(); vibes_enqueue_custom_pattern((VibePattern){ .durations = seg, .num_segments = 3 });
}
static void buzz_tick(void *unused) {
  s_buzz_timer = NULL;
  if (!s_sliding || s_buzz != BUZZ_DENSER) return;
  int q = 100 - s_noise, wait = 45 + q * q * 81 / 1000;
  if (s_noise >= 10) pulse(20); else wait = 100;   // silent when still
  s_buzz_timer = app_timer_register(wait, buzz_tick, NULL);
}
static void buzz_moved(void) {
  int w = word_of(s_noise);
  if (w != s_last_word && s_buzz == BUZZ_STEPS) pulse(15 + 12 * w);
  s_last_word = w;
  // Don't wait out a long gap when the slide has moved on to a denser part.
  if (s_buzz_timer) { int q = 100 - s_noise; uint32_t wait = 45 + q * q * 81 / 1000; app_timer_reschedule(s_buzz_timer, wait); }
}

// ---------------------------------------------------------------- state
static void frame(void *unused);
static bool s_idle, s_in_frame;   // idle: the pending frame is only there to clear a message later
static void wake(void) {
  if (s_in_frame) return;           // frame() decides for itself when to run next
  if (s_frame && s_idle) { app_timer_cancel(s_frame); s_frame = NULL; }
  if (!s_frame) { s_last_ms = now_ms(); s_idle = false; s_frame = app_timer_register(1, frame, NULL); }
}

// ---------------------------------------------------------------- staying at hand
static void touch(const TouchEvent *e, void *unused);
static bool undo_showing(void);
static void touch_sync(void) {   // listen for touch only when it can do something: a listening app keeps the sensor on
  bool want = s_visible && (s_awake || s_guard != GUARD_BUTTON);
  if (want && !s_subscribed) touch_service_subscribe(touch, NULL); else if (!want && s_subscribed) touch_service_unsubscribe();
  s_subscribed = want;
}
static bool busy(void) { return s_pressed || s_sliding || s_touching || s_up_held || s_down_held || s_at || undo_showing(); }
static void snooze(void *u) {
  s_awake_timer = NULL;
  if (s_guard == GUARD_NONE) return;
  if (busy()) { s_awake_timer = app_timer_register(1000, snooze, NULL); return; }
  s_awake = false; touch_sync(); layer_mark_dirty(s_layer);
}
static void leave(void) { exit_reason_set(APP_EXIT_ACTION_PERFORMED_SUCCESSFULLY); window_stack_pop_all(true); }
static void leave_later(void *u) {
  s_leave_timer = NULL;
  if (busy()) s_leave_timer = app_timer_register(300, leave_later, NULL); else leave();
}
static void stay(uint32_t ms) { if (s_leave_timer) app_timer_cancel(s_leave_timer); s_leave_timer = app_timer_register(ms, leave_later, NULL); }
static void poke(void) {   // the wearer did something on purpose
  if (!FACE) { stay(LEAVE_MS); return; }
  if (!s_awake) { s_awake = true; touch_sync(); wake(); }
  if (s_awake_timer) app_timer_cancel(s_awake_timer);
  s_awake_timer = app_timer_register(AWAKE_MS, snooze, NULL);
}
static struct tm *day_tm(void) { time_t t = time(NULL) - 3 * 3600; return localtime(&t); }   // the reflection day runs until 3am
static int32_t today(void) { struct tm *l = day_tm(); return l->tm_year * 366 + l->tm_yday; }
static int now_min(void) { struct tm *l = day_tm(); return l->tm_hour * 60 + l->tm_min; }
static void save(void) { persist_write_data(10, &s_day, 8); persist_write_data(11, s_day.log, sizeof s_day.log); }
static void sample(void);
static void new_day(void) { if (s_day.day != today()) { memset(&s_day, 0, sizeof s_day); s_day.day = today(); save(); sample(); } }
static void totals(int *w, int *b) {
  *w = *b = 0;
  for (int i = 0; i < s_day.n; i++) { *w += (s_day.log[i].what & 3) == 1; *b += (s_day.log[i].what & 3) == 2; }
  for (int i = 0; i < s_phone_n; i++) { *w += s_phone[i].what == 1; *b += s_phone[i].what == 2; }
}

static void set_noise(int milli) {
  s_noise_milli = clampi(milli, 0, 100000);
  int n = s_noise_milli / 1000;
  if (n != s_noise) { s_noise = n; if (word_of(n) != s_last_word) buzz_moved(); }
  wake();
}
static void start_slide(void) {
  s_sliding = true; s_noise = 50; s_noise_milli = 50000; s_last_word = 2; s_confirm_until = 0;
  s_frames = s_samples = 0; s_slide_start = now_ms();
  light_enable(true);
  if (s_buzz != BUZZ_OFF) pulse(20);
  if (!s_buzz_timer) s_buzz_timer = app_timer_register(150, buzz_tick, NULL);
  wake();
}
static void end_slide(void) {
  uint32_t ms = now_ms() - s_slide_start; if (ms < 1) ms = 1;
  snprintf(s_stats, sizeof s_stats, "%d frames/s, %d touches/s", (int)(s_frames * 1000 / ms), (int)(s_samples * 1000 / ms));
  s_sliding = s_stepping = s_pressed = false; s_up_held = s_down_held = false;
  if (s_buzz_timer) { app_timer_cancel(s_buzz_timer); s_buzz_timer = NULL; }
  light_enable(false); light_enable_interaction();
  wake();
}
static void say(const char *text, bool undo) {
  snprintf(s_msg, sizeof s_msg, "%s", text); s_can_undo = undo;
  s_confirm_until = now_ms() + (undo ? CONFIRM_MS : 1500); wake();
}
static void count(int w, int b, int noise) {
  new_day();
  if (s_day.n == MAXLOG) { memmove(s_day.log, s_day.log + 1, sizeof(Log) * (MAXLOG - 1)); s_day.n--; }
  s_day.log[s_day.n++] = (Log){ now_min(), noise, (w ? 1 : b ? 2 : 0) + (s_by_touch ? 4 : 0) };
  save();
}
static void clock_text(char *buf, size_t n) { time_t t = time(NULL); strftime(buf, n, "%H:%M", localtime(&t)); }

static void record_slide(void) {
  char at[8], text[96]; clock_text(at, sizeof at); int n = s_noise;
  end_slide(); two_pulses();
  count(n < 50, n > 50, n);
  snprintf(text, sizeof text, "Noted at %s: %s%s", at, WORDS[word_of(n)],
           n > 50 ? ", with a black stone." : n < 50 ? ", with a white stone." : ".");
  say(text, true);
}
static void log_stone(void) {
  char at[8], text[96]; clock_text(at, sizeof at); two_pulses();
  count(!s_black, s_black, PLAIN);
  snprintf(text, sizeof text, "Logged at %s: %s stone.", at, s_black ? "black" : "white");
  say(text, true);
}
static void undo(void) {
  if (s_day.n) s_day.n--;
  save(); pulse(20); say("Undone.", false);
}
static bool undo_showing(void) { return s_can_undo && now_ms() < s_confirm_until; }
static void hold_stop(void);
static void cancel(void) {
  if (s_sliding) { end_slide(); say("Not noted.", false); }
  s_pressed = s_touching = s_up_held = s_down_held = false; hold_stop(); wake();
}
static void flip(void) { if (!s_flip) { s_flip = 1; pulse(20); s_confirm_until = 0; wake(); } }

// Holds are timed with timers, not clock readings.
static AppTimer *s_arm_timer, *s_log_timer; static bool s_armed;
static void armed(void *u) { s_arm_timer = NULL; s_armed = true; if ((s_up_held || s_down_held) && !s_pressed) start_slide(); }
static void held(void *u) { s_log_timer = NULL; if (s_pressed && !s_sliding && !s_fired) { s_fired = true; log_stone(); } }
static void hold_stop(void) {
  if (s_arm_timer) { app_timer_cancel(s_arm_timer); s_arm_timer = NULL; }
  if (s_log_timer) { app_timer_cancel(s_log_timer); s_log_timer = NULL; }
}
static void hold_start(bool can_log) {
  hold_stop(); s_armed = false; s_t0 = now_ms();
  s_arm_timer = app_timer_register(can_log ? ARM_MS : BTN_ARM_MS, armed, NULL);
  if (can_log) s_log_timer = app_timer_register(LOG_MS, held, NULL);
}

static void open_at(int where);
static bool reading_touch(const TouchEvent *e);
static void reading_button(ButtonId id);
static void reading_select(bool down);
// ---------------------------------------------------------------- touch
static void touch(const TouchEvent *e, void *unused) {
  int dx = e->x - s_x0, dy = e->y - s_y0;
  if (s_at && e->type != TouchEvent_Touchdown) { reading_touch(e); return; }
  switch (e->type) {
    case TouchEvent_Touchdown:
      if (!s_awake) {   // guarded: at most, a double tap wakes it, and the rest of that touch is ignored
        static uint32_t last; uint32_t t = now_ms();
        if (s_guard == GUARD_DOUBLE && last && t - last < 500) { poke(); pulse(20); s_touching = s_fired = true; }
        last = t; return;
      }
      poke(); if (s_at) { reading_touch(e); return; }
      if (s_stepping || s_up_held || s_down_held) return;
      if (undo_showing() && e->y >= UNDO_TOP - 14) {   // on touching, however long or shaky the tap; the rest of it is ignored
        s_touching = s_fired = true; undo(); return;
      }
      s_x0 = e->x; s_y0 = e->y; s_by_touch = true; hold_start(true);
      s_touching = s_pressed = true; s_fired = false; wake();
      break;
    case TouchEvent_PositionUpdate:
      if (!s_touching || s_fired) return;
      if (s_sliding) { s_samples++; set_noise(50000 - dy * 50000 / TRAVEL); return; }
      if (!s_pressed) return;
      if (abs(dx) > 10 || abs(dy) > 10) {
        if (!s_armed) { s_pressed = false; hold_stop(); }       // moved too soon: a swipe, not a hold
        else if (abs(dy) >= abs(dx)) { hold_stop(); start_slide(); set_noise(50000 - dy * 50000 / TRAVEL); }
      }
      break;
    case TouchEvent_Liftoff:
      if (!s_touching) return;
      s_touching = false; hold_stop();
      if (s_sliding) { record_slide(); return; }
      if (!s_fired) {
        if (abs(dx) >= 30 && abs(dx) * 2 > abs(dy) * 3) flip();
        else if (!s_armed && abs(dy) >= 30 && abs(dy) * 2 > abs(dx) * 3) { s_pressed = false; open_at(dy > 0 ? AT_TODAY : AT_PASSAGE); }
      }
      s_pressed = false; wake();
      break;
  }
}

// ---------------------------------------------------------------- buttons
static void select_down(ClickRecognizerRef r, void *c) {
  s_woke = !s_awake; poke();
  if (s_at) { reading_select(true); return; }
  if (s_sliding || s_touching) return;
  s_by_touch = false; s_pressed = true; s_fired = false; hold_start(true); wake();
}
static void select_up(ClickRecognizerRef r, void *c) {
  if (s_at) { reading_select(false); return; }
  if (!s_touching) hold_stop();
  if (s_pressed && !s_fired && !s_touching && !s_sliding && !s_woke) flip();   // the press that wakes it does not flip
  if (!s_touching) s_pressed = false;
  s_fired = false; wake();
}
static void updown(bool up, bool down) {
  if (down) poke();
  static bool turned;  // this press worked a reading screen: ignore its release
  if (s_at && down) { turned = true; reading_button(up ? BUTTON_ID_UP : BUTTON_ID_DOWN); return; }
  if (!down && turned) { turned = false; return; }
  static bool undid;   // this press of Down was an undo: ignore its release
  if (!up && !down && undid) { undid = false; return; }
  if (s_touching) return;
  if (!up && down && !s_sliding && !s_pressed && !s_up_held && undo_showing()) { undid = true; undo(); return; }
  if (s_btn == BTN_STEPS) {
    if (!down) return;
    if (!s_stepping) { start_slide(); s_stepping = true; }
    set_noise(s_noise_milli + (up ? 25000 : -25000)); s_step_until = now_ms() + STEP_MS;
    return;
  }
  if (down) {
    if (!s_up_held && !s_down_held && !s_sliding && !s_pressed) { s_by_touch = false; hold_start(false); }
    if (up) s_up_held = true; else s_down_held = true;
    wake(); return;
  }
  if (up) s_up_held = false; else s_down_held = false;
  if (s_up_held || s_down_held) return;
  if (s_pressed && !s_sliding) return;
  hold_stop();
  if (s_sliding) record_slide(); else if (!s_armed) open_at(up ? AT_TODAY : AT_PASSAGE);
}
static void up_down(ClickRecognizerRef r, void *c) { updown(true, true); }
static void up_up(ClickRecognizerRef r, void *c) { updown(true, false); }
static void down_down(ClickRecognizerRef r, void *c) { updown(false, true); }
static void down_up(ClickRecognizerRef r, void *c) { updown(false, false); }
static void back(ClickRecognizerRef r, void *c) {
  if (s_at) open_at(AT_FACE); else if (s_sliding) cancel(); else if (FACE) window_stack_push(s_menu_win, true); else leave();
}
static void clicks(void *c) {
  window_raw_click_subscribe(BUTTON_ID_SELECT, select_down, select_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_UP, up_down, up_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, down_down, down_up, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back);
}

// ---------------------------------------------------------------- frame loop
static int shade_target(void) { return s_sliding ? 255 - s_noise * 255 / 100 : s_black ? 0 : 255; }
static int offset_target(void) { return s_sliding ? (50 - s_noise) * FOLLOW / 50 : 0; }
static int ease(int v, int to, int div) { int d = to - v; return d == 0 ? v : abs(d) < div ? to : v + d / div; }

static void frame(void *unused) {
  s_frame = NULL; s_in_frame = true;
  uint32_t t = now_ms(); int dt = clampi(t - s_last_ms, 0, 100); s_last_ms = t; s_seed++;
  if (s_sliding && s_up_held != s_down_held) set_noise(s_noise_milli + (s_up_held ? 45 : -45) * dt);
  if (s_stepping && t > s_step_until) cancel();
  if (s_flip) { s_flip++; if (s_flip == FLIP_FRAMES / 2) { s_black = !s_black; s_shade = shade_target(); }
                if (s_flip > FLIP_FRAMES) s_flip = 0; }
  if (!s_flip) s_shade = ease(s_shade, shade_target(), 3);
  s_offset = ease(s_offset, offset_target(), s_sliding ? 2 : 3);
  if (s_sliding) s_frames++;
  s_pull = ease(s_pull, 0, 2);
  layer_mark_dirty(s_layer);
  bool moving = s_pull || s_sliding || s_pressed || s_up_held || s_down_held || s_flip ||
                s_shade != shade_target() || s_offset != offset_target();
  s_in_frame = false; s_idle = !moving; t = now_ms();
  if (moving) s_frame = app_timer_register(33, frame, NULL);
  else if (t < s_confirm_until) s_frame = app_timer_register(s_confirm_until - t + 5, frame, NULL);
}

// ---------------------------------------------------------------- drawing
static const uint8_t GREYS[4] = { 0xC0, 0xD5, 0xEA, 0xFF };
static const uint8_t BAYER[4][4] = { {0,8,2,10}, {12,4,14,6}, {3,11,1,9}, {15,7,13,5} };
static uint8_t grey(int v, int x, int y) {
  v = clampi(v, 0, 255);
  if (s_grey == GREY_FLAT) return GREYS[(v * 3 + 127) / 255];
  int q = v * 3, i = q / 255, f = q % 255;
  return GREYS[i + (i < 3 && f > BAYER[y & 3][x & 3] * 16 + 7)];
}
static void draw_grain(GContext *ctx, int level) {
  // Behind the stone: coarse specks, more of them and more restless towards noisy.
  GBitmap *fb = graphics_capture_frame_buffer(ctx); if (!fb) return;
  GRect b = gbitmap_get_bounds(fb); int n = 9 * level, jitter = 2 + level / 8;
  for (int i = 0; i < n; i++) {
    uint32_t h = hash(i, 1), j = hash(i, s_seed);
    int x = h % 200 + (int)(j % jitter) - jitter / 2, y = (h >> 12) % 228 + (int)((j >> 8) % jitter) - jitter / 2;
    int size = 1 + (h >> 28) % (level > 60 ? 3 : 2); uint8_t c = GREYS[1 + ((h >> 24) & 1)];
    for (int yy = y; yy < y + size; yy++) {
      if (yy < 0 || yy >= b.size.h) continue;
      GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, yy);
      for (int xx = x; xx < x + size; xx++) if (xx >= row.min_x && xx <= row.max_x) row.data[xx] = c;
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}
static void draw_rings(GContext *ctx, int cy, int level) {
  // Three calm rings in between, dropping away one by one to none at the bottom (where the buzz also
  // stops); more, closer and more broken towards noisy.
  if (level < 10) return;
  int up = clampi(level - 50, 0, 50), rings = clampi(1 + (level - 10) / 15, 1, 6), gap = 22 - level / 9, wobble = up * up / 227;
  graphics_context_set_stroke_width(ctx, 1);
  for (int k = 1; k <= rings; k++) {
    graphics_context_set_stroke_color(ctx, k <= 3 ? GColorLightGray : GColorDarkGray);
    GPoint first = GPointZero, prev = GPointZero;
    for (int i = 0; i < 32; i++) {
      int w = wobble ? (int)(hash(i + k * 40, s_seed / 2) % (2 * wobble + 1)) - wobble : 0;
      int r = R + 6 + k * gap - gap / 2 + w; int32_t a = TRIG_MAX_ANGLE * i / 32;
      GPoint p = GPoint(CX + sin_lookup(a) * r / TRIG_MAX_RATIO, cy - cos_lookup(a) * r / TRIG_MAX_RATIO);
      if (i) graphics_draw_line(ctx, prev, p); else first = p;
      prev = p;
    }
    graphics_draw_line(ctx, prev, first);
  }
}
static void draw_stone(GContext *ctx, int cy, int r, int squash, int rough) {
  static int16_t edge[65];
  int amp = rough * 16 / 100;
  for (int i = 0; i < 64; i++) edge[i] = r + (amp ? (int)(hash(i, s_seed / 2) % (2 * amp + 1)) - amp : 0);
  edge[64] = edge[0];
  GBitmap *fb = graphics_capture_frame_buffer(ctx); if (!fb) return;
  GRect b = gbitmap_get_bounds(fb); int out = r + amp, in = r - amp - 4;
  for (int dy = -out; dy <= out; dy++) {
    int y = cy + dy; if (y < 0 || y >= b.size.h) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    int half = out * squash / 100;
    for (int sx = -half; sx <= half; sx++) {
      int x = CX + sx, dx = sx * 100 / squash; if (x < row.min_x || x > row.max_x) continue;
      int d2 = dx * dx + dy * dy, re = r;
      if (d2 > out * out) continue;
      if (amp && d2 > in * in) { uint16_t an = atan2_lookup(dy, dx); int i = an >> 10; re = edge[i] + (edge[i + 1] - edge[i]) * (an & 1023) / 1024; }
      if (d2 > re * re) continue;
      if (d2 > (re - (amp ? 3 : 2)) * (re - (amp ? 3 : 2))) { row.data[x] = s_shade > 170 ? GREYS[2] : GREYS[1]; continue; }  // rim
      // Light from the top left, as on the phone's stone.
      int v = s_shade;
      if (s_grey == GREY_DOTS) {
        int hx = dx + r * 2 / 5, hy = dy + r / 2, h2 = hx * hx + hy * hy, spot = r * r / 4;
        if (h2 < spot) v += 70 * (spot - h2) / spot;
        if (dx + dy > r / 2) v -= (dx + dy - r / 2) * 60 / r;
      }
      row.data[x] = grey(v, x, y);
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}
static void text(GContext *ctx, const char *s, const char *font, GRect box, GColor c, GTextAlignment a) {
  graphics_context_set_text_color(ctx, c);
  graphics_draw_text(ctx, s, fonts_get_system_font(font), box, GTextOverflowModeWordWrap, a, NULL);
}
static void arrow(GContext *ctx, int x, int y, int ax, int ay) {   // a small chevron pointing (ax, ay)
  graphics_context_set_stroke_color(ctx, GColorDarkGray); graphics_context_set_stroke_width(ctx, 3);
  GPoint tip = GPoint(x + ax * 5, y + ay * 5);
  graphics_draw_line(ctx, tip, GPoint(x + ay * 8, y + ax * 8)); graphics_draw_line(ctx, tip, GPoint(x - ay * 8, y - ax * 8));
}
#include "reading.h"

static void draw(Layer *layer, GContext *ctx) {
  graphics_context_set_fill_color(ctx, GColorBlack); graphics_fill_rect(ctx, layer_get_bounds(layer), 0, GCornerNone);
  if (s_at) { draw_reading(ctx); return; }
  int cy = (s_sliding ? SLIDE_CY : CY) + s_offset; bool confirm = now_ms() < s_confirm_until;
  if (s_sliding && s_look == LOOK_GRAIN) draw_grain(ctx, s_noise);
  if (s_sliding && s_look == LOOK_RINGS) draw_rings(ctx, cy, s_noise);
  if (!s_sliding && s_awake) { arrow(ctx, CX - 68, CY, -1, 0); arrow(ctx, CX + 68, CY, 1, 0); arrow(ctx, CX, CY - (FACE ? 54 : 60), 0, -1); if (now_ms() >= s_confirm_until) arrow(ctx, CX, CY + 60, 0, 1); }

  int r = R;
  if (s_pressed && !s_sliding && !s_fired) r += clampi((int)(now_ms() - s_t0) * 6 / LOG_MS, 0, 6);  // grows while held
  int squash = 100;
  if (s_flip) squash = clampi(abs(s_flip - FLIP_FRAMES / 2) * 200 / FLIP_FRAMES, 8, 100);
  draw_stone(ctx, cy, r, squash, s_sliding && s_look == LOOK_ROUGH ? s_noise : 0);

  if (s_sliding) {
    // The word sits in the space the stone has left, which is also clear of the finger.
    bool noisy = s_noise > 60, still = s_noise < 40;
    if (noisy || still) {
      GColor c = (noisy ? s_noise > 80 : s_noise < 20) ? GColorWhite : GColorLightGray;
      GRect box = noisy ? GRect(30, 166, 140, 32) : GRect(68, 34, 64, 32);
      graphics_context_set_fill_color(ctx, GColorBlack); graphics_fill_rect(ctx, box, 6, GCornersAll);
      text(ctx, noisy ? "Noisy Mind" : "Still", FONT_KEY_GOTHIC_24_BOLD, box, c, GTextAlignmentCenter);
    }
    if (s_stepping) { graphics_context_set_fill_color(ctx, GColorBlack); graphics_fill_rect(ctx, GRect(128, 104, 72, 20), 4, GCornersLeft); }
    if (s_stepping) text(ctx, "Select: note", FONT_KEY_GOTHIC_14, GRect(100, 105, 96, 18), GColorLightGray, GTextAlignmentRight);
    return;
  }
  if (!(FACE && confirm)) {
    char hm[8], date[48]; time_t t = time(NULL); struct tm *l = localtime(&t);
    strftime(hm, sizeof hm, clock_is_24h_style() ? "%H:%M" : "%l:%M", l); strftime(date, sizeof date, "%a %e %b", l);
    if (FACE) {
      text(ctx, hm[0] == ' ' ? hm + 1 : hm, FONT_KEY_BITHAM_42_LIGHT, GRect(0, 0, 200, 50), GColorWhite, GTextAlignmentCenter);
      time_t now = time(NULL);   // steps come from the watch itself; left out if Pebble Health is off
      if (health_service_metric_accessible(HealthMetricStepCount, time_start_of_today(), now) & HealthServiceAccessibilityMaskAvailable) {
        int n = health_service_sum_today(HealthMetricStepCount), at = strlen(date);
        if (n >= 1000) snprintf(date + at, sizeof date - at, " \u00b7 %d,%03d steps", n / 1000, n % 1000);
        else snprintf(date + at, sizeof date - at, " \u00b7 %d steps", n);
      }
      text(ctx, date, FONT_KEY_GOTHIC_18, GRect(0, 45, 200, 24), GColorLightGray, GTextAlignmentCenter);
    } else text(ctx, hm[0] == ' ' ? hm + 1 : hm, FONT_KEY_GOTHIC_18_BOLD, GRect(0, 0, 200, 24), GColorLightGray, GTextAlignmentCenter);
  }
  if (confirm) {
    text(ctx, s_msg, FACE ? FONT_KEY_GOTHIC_24 : FONT_KEY_GOTHIC_18, FACE ? GRect(8, 8, 184, 60) : GRect(8, 138, 184, 44), GColorLightGray, GTextAlignmentCenter);
    if (s_can_undo) {
      graphics_context_set_fill_color(ctx, GColorWindsorTan); graphics_fill_rect(ctx, GRect(0, UNDO_TOP, 200, 228 - UNDO_TOP), 0, GCornerNone);
      text(ctx, "Undo", FONT_KEY_GOTHIC_28_BOLD, GRect(0, UNDO_TOP + 3, 200, 34), GColorWhite, GTextAlignmentCenter);
    }
  } else {
    char n[32]; int w, b; totals(&w, &b); snprintf(n, sizeof n, "%d white   %d black", w, b);
    text(ctx, n, FONT_KEY_GOTHIC_18, GRect(8, FACE ? 200 : 180, 184, 24), GColorDarkGray, GTextAlignmentCenter);
  }
}

// ---------------------------------------------------------------- options menu
static void menu_close(void *u) { s_menu_timer = NULL; if (window_stack_contains_window(s_menu_win)) window_stack_remove(s_menu_win, true); }
static void menu_keep(void) { if (s_menu_timer) app_timer_cancel(s_menu_timer); s_menu_timer = app_timer_register(30000, menu_close, NULL); }
static void menu_appear(Window *w) { menu_layer_reload_data(s_menu); menu_keep(); }
static void menu_gone(Window *w) { if (s_menu_timer) { app_timer_cancel(s_menu_timer); s_menu_timer = NULL; } }
static void moved(MenuLayer *m, MenuIndex a, MenuIndex b, void *c) { menu_keep(); }
static uint16_t rows(MenuLayer *m, uint16_t s, void *c) { return 3 + (s_day.n < 5 ? s_day.n : 5); }
static void row(GContext *ctx, const Layer *cell, MenuIndex *i, void *c) {
  static const char *guards[] = { "Press a button first", "Double tap first", "Always on" };
  char a[32], b[32], at[8];
  if (i->row == 0) { strcpy(a, "Touch"); strcpy(b, guards[s_guard]); }
  else if (i->row == 1) {
    strftime(at, sizeof at, "%H:%M", localtime(&s_batt_t));
    strcpy(a, "Battery"); snprintf(b, sizeof b, "%d%%, was %d%% at %s", battery_state_service_peek().charge_percent, s_batt0, at);
  } else if (i->row == 2) { strcpy(a, "Leave"); strcpy(b, "Back to the watchface"); }
  else {
    Log *g = &s_day.log[s_day.n - 1 - (i->row - 3)]; clock_of(at, sizeof at, g->min);
    snprintf(a, sizeof a, "%s %s", at, (g->what & 3) == 1 ? "white" : (g->what & 3) == 2 ? "black" : "no stone");
    strcpy(b, g->what & 4 ? "Logged by touch" : "Logged by button");
  }
  menu_cell_basic_draw(ctx, cell, a, b, NULL);
}
static void picked(MenuLayer *m, MenuIndex *i, void *c) {
  menu_keep();
  if (i->row == 0) { s_guard = (s_guard + 1) % 3; persist_write_int(2, s_guard); poke(); }
  else if (i->row == 2) { leave(); return; }
  layer_mark_dirty(menu_layer_get_layer(m));
}
static void tick(struct tm *t, TimeUnits u) { new_day(); layer_mark_dirty(s_layer); }

// ---------------------------------------------------------------- setup
static void focus(bool in_focus) { if (!in_focus) cancel(); }   // a notification covered us: record nothing
static void appear(Window *w) { s_visible = true; touch_sync(); layer_mark_dirty(s_layer); }
static void disappear(Window *w) { s_visible = false; open_at(AT_FACE); touch_sync(); cancel(); }

int main(void) {
  s_shade = 255;
  if (persist_exists(11)) { persist_read_data(10, &s_day, 8); persist_read_data(11, s_day.log, sizeof s_day.log); }
  new_day(); sample(); if (FACE && persist_exists(2)) s_guard = clampi(persist_read_int(2), 0, 2);
  s_awake = !FACE || s_guard == GUARD_NONE; s_batt0 = battery_state_service_peek().charge_percent; s_batt_t = time(NULL);
  s_win = window_create(); window_set_background_color(s_win, GColorBlack);
  window_set_window_handlers(s_win, (WindowHandlers){ .appear = appear, .disappear = disappear });
  window_set_click_config_provider(s_win, clicks);
  Layer *root = window_get_root_layer(s_win);
  s_layer = layer_create(layer_get_bounds(root)); layer_set_update_proc(s_layer, draw); layer_add_child(root, s_layer);
  s_menu_win = window_create(); window_set_window_handlers(s_menu_win, (WindowHandlers){ .appear = menu_appear, .disappear = menu_gone }); Layer *mr = window_get_root_layer(s_menu_win);
  s_menu = menu_layer_create(layer_get_bounds(mr));
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks){ .get_num_rows = rows, .draw_row = row, .select_click = picked, .selection_changed = moved });
  menu_layer_set_normal_colors(s_menu, GColorBlack, GColorLightGray); menu_layer_set_highlight_colors(s_menu, GColorWindsorTan, GColorWhite);
  menu_layer_set_click_config_onto_window(s_menu, s_menu_win); layer_add_child(mr, menu_layer_get_layer(s_menu));
  app_focus_service_subscribe(focus); tick_timer_service_subscribe(MINUTE_UNIT, tick); if (!FACE) stay(LEAVE_MS);
  window_stack_push(s_win, false);
  app_event_loop();
  light_enable(false);
  menu_layer_destroy(s_menu); window_destroy(s_menu_win); layer_destroy(s_layer); window_destroy(s_win);
}
