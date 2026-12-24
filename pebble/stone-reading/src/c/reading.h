// The two reading screens. Today sits above the face, tonight's passage below it.
#include "passages.h"
#define TODAY_MS 20000      // goes back to the face when left alone this long
#define PASSAGE_MS 90000
static int s_today_look, s_pass_look, s_sample, s_pass, s_page, s_scroll, s_scroll_max;
static AppTimer *s_home, *s_hold, *s_note_timer; static char s_note[40];
static bool s_held_sel; static int s_ry, s_rx, s_rscroll;

static void clock_of(char *buf, size_t n, int min) { min = (min + 180) % 1440; snprintf(buf, n, "%02d:%02d", min / 60, min % 60); }

// ---- samples: what the phone might have sent, spread from morning to now
enum { S_RECENT, S_LATE, S_BUSY, S_NONE };
static int s_phone_seen;    // when the phone was last heard from, minutes since 03:00; -1 not today
static void sample(void) {
  static const uint8_t few[][2] = { {35,1},{72,2},{64,2},{PLAIN,1},{45,1},{88,2},{PLAIN,2},{22,1},{50,0},{8,1} };
  int now = now_min(), start = now > 270 ? 210 : now / 3, n = s_sample == S_NONE ? 0 : s_sample == S_BUSY ? 44 : 10, till = s_sample == S_LATE ? start + (now - start) / 2 : now;
  s_phone_n = 0; s_phone_seen = s_sample == S_NONE ? -1 : s_sample == S_LATE ? till : now;
  for (int i = 0; i < n; i++) {
    int at = start + (now - start) * (2 * i + 1) / (2 * n) + (int)(hash(i, 7) % 9) - 4; if (at > till || at < 0) continue;
    int noise = few[i % 10][0], what = few[i % 10][1];
    if (s_sample == S_BUSY && noise != PLAIN) { noise = hash(i, 3) % 101; what = noise < 50 ? 1 : noise > 50 ? 2 : 0; }
    s_phone[s_phone_n++] = (Log){ at, noise, what };
  }
}
static int all(Log *out) {   // both sides, in time order
  int n = 0, i = 0, j = 0;
  while (i < s_day.n || j < s_phone_n) out[n++] = j >= s_phone_n || (i < s_day.n && s_day.log[i].min <= s_phone[j].min) ? s_day.log[i++] : s_phone[j++];
  return n;
}

// ---- getting there and back
static void go_home(void *u) { s_home = NULL; open_at(AT_FACE); }
static void keep_open(void) {
  if (s_home) { app_timer_cancel(s_home); s_home = NULL; }
  if (s_at) s_home = app_timer_register(s_at == AT_TODAY ? TODAY_MS : PASSAGE_MS, go_home, NULL);
}
static void open_at(int where) {
  if (where == s_at) return;
  if (where) { s_pull = where == AT_TODAY ? -228 : 228; s_confirm_until = 0; new_day(); }
  if (s_hold) { app_timer_cancel(s_hold); s_hold = NULL; }
  s_at = where; s_page = s_scroll = 0; s_note[0] = 0; s_pressed = s_touching = false;
  keep_open(); if (s_visible) { layer_mark_dirty(s_layer); wake(); }
}
static void note_gone(void *u) { s_note_timer = NULL; s_note[0] = 0; layer_mark_dirty(s_layer); }
static void note(const char *t) {
  snprintf(s_note, sizeof s_note, "%s", t); if (s_note_timer) app_timer_cancel(s_note_timer);
  s_note_timer = app_timer_register(1800, note_gone, NULL); layer_mark_dirty(s_layer);
}
static void next_sample(void *u) {
  static const char *names[] = { "Phone just heard from", "Phone quiet for hours", "A busy day", "This watch's logs only" };
  s_hold = NULL; s_held_sel = true; pulse(20);
  if (s_at == AT_TODAY) { s_sample = (s_sample + 1) % 4; sample(); note(names[s_sample]); }
  else { s_pass = (s_pass + 1) % ARRAY_LENGTH(PASSAGES); s_page = s_scroll = 0; note("Another passage"); }
}
static void reading_select(bool down) {
  keep_open();
  if (down) { s_held_sel = false; if (s_hold) app_timer_cancel(s_hold); s_hold = app_timer_register(600, next_sample, NULL); return; }
  if (!s_hold || s_held_sel) return;
  app_timer_cancel(s_hold); s_hold = NULL;
  static const char *t[] = { "Look 1: chart", "Look 2: white and black", "Look 3: counts" }, *p[] = { "Look 1: one page", "Look 2: two pages", "Look 3: large, scrolls" };
  if (s_at == AT_TODAY) { s_today_look = (s_today_look + 1) % 3; note(t[s_today_look]); }
  else { s_pass_look = (s_pass_look + 1) % 3; s_page = s_scroll = 0; note(p[s_pass_look]); }
}
static void turn(int by) {   // -1 up, 1 down
  keep_open();
  if (s_at == AT_TODAY) { if (by > 0) open_at(AT_FACE); return; }
  if (by < 0 && !s_page && s_scroll <= 0) { open_at(AT_FACE); return; }
  if (s_pass_look == 1) s_page = by > 0;
  if (s_pass_look == 2) s_scroll = clampi(s_scroll + by * 120, 0, s_scroll_max);
  layer_mark_dirty(s_layer);
}
static void reading_button(ButtonId id) { turn(id == BUTTON_ID_UP ? -1 : 1); }
static bool reading_touch(const TouchEvent *e) {
  static bool on; int dx = e->x - s_rx, dy = e->y - s_ry;
  if (e->type == TouchEvent_Touchdown) { on = true; s_rx = e->x; s_ry = e->y; s_rscroll = s_scroll; keep_open(); return true; }
  if (!on) return true;      // the end of the swipe that opened this screen
  bool drags = s_at == AT_PASSAGE && s_pass_look == 2;
  if (e->type == TouchEvent_PositionUpdate) { if (drags) { s_scroll = clampi(s_rscroll - dy, 0, s_scroll_max); layer_mark_dirty(s_layer); } return true; }
  on = false;
  if (abs(dx) >= 30 && abs(dx) * 2 > abs(dy) * 3) open_at(AT_FACE);
  else if (abs(dy) >= 30 && (!drags || (dy > 0 && s_rscroll == 0))) turn(dy > 0 ? -1 : 1);
  return true;
}

// ---- drawing
static void mini(GContext *ctx, int cx, int cy, int r, int v) {
  cy += s_pull; GBitmap *fb = graphics_capture_frame_buffer(ctx); if (!fb) return;
  GRect b = gbitmap_get_bounds(fb);
  for (int dy = -r; dy <= r; dy++) {
    int y = cy + dy; if (y < 0 || y >= b.size.h) continue;
    GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, y);
    for (int dx = -r; dx <= r; dx++) {
      int x = cx + dx, d2 = dx * dx + dy * dy; if (x < row.min_x || x > row.max_x || d2 > r * r + r / 2) continue;
      row.data[x] = d2 > (r - 1) * (r - 1) + (r - 1) / 2 ? GREYS[2] : grey(v, x, y);
    }
  }
  graphics_release_frame_buffer(ctx, fb);
}
static void line_at(GContext *ctx, const char *s, const char *font, int x, int y, int w, int h, GColor c, GTextAlignment a) { text(ctx, s, font, GRect(x, y + s_pull, w, h), c, a); }
static int shade_of(const Log *g) { return g->noise == PLAIN ? (g->what & 3) == 1 ? 255 : 0 : 255 - g->noise * 255 / 100; }
static int x_of(int min) { return 14 + (min < 180 ? 0 : (min - 180) * 172 / 1080); }   // 06:00 to midnight, earlier and later at the edges
static void hours(GContext *ctx, int y) {
  static const char *h[] = { "6", "12", "18", "24" };
  for (int i = 0; i < 4; i++) line_at(ctx, h[i], FONT_KEY_GOTHIC_14, x_of(180 + 360 * i) - 12, y, 24, 16, GColorLightGray, GTextAlignmentCenter);
}
static void rule(GContext *ctx, int y, GColor c) { graphics_context_set_stroke_color(ctx, c); graphics_context_set_stroke_width(ctx, 1); graphics_draw_line(ctx, GPoint(8, y + s_pull), GPoint(192, y + s_pull)); }

static void draw_today(GContext *ctx) {
  static Log g[MAXLOG + 48]; int n = all(g), w, b, last = -1, lo = -1, hi = -1, checks = 0; char t[64], a1[8], a2[8]; totals(&w, &b);
  for (int i = 0; i < n; i++) {
    last = i; if (g[i].noise == PLAIN) continue;
    checks++; if (lo < 0 || g[i].noise < g[lo].noise) lo = i;
    if (hi < 0 || g[i].noise > g[hi].noise) hi = i;
  }
  int small = n > 30 ? 4 : 6;
  if (s_today_look == 0) {          // as on the phone: check-ins only, by time and noise
    rule(ctx, 32, GColorDarkGray); rule(ctx, 82, GColorDarkGray); rule(ctx, 132, GColorDarkGray);
    line_at(ctx, "Noisy", FONT_KEY_GOTHIC_14, 8, 32, 60, 16, GColorLightGray, GTextAlignmentLeft);
    line_at(ctx, "Still", FONT_KEY_GOTHIC_14, 8, 114, 60, 16, GColorLightGray, GTextAlignmentLeft);
    for (int i = 0; i < n; i++) if (g[i].noise != PLAIN) mini(ctx, x_of(g[i].min), 126 - g[i].noise * 88 / 100, small, shade_of(&g[i]));
    hours(ctx, 132);
    snprintf(t, sizeof t, "%d white   %d black", w, b); line_at(ctx, t, FONT_KEY_GOTHIC_24_BOLD, 0, 148, 200, 28, GColorWhite, GTextAlignmentCenter);
    if (checks > 1) { clock_of(a1, 8, g[lo].min); clock_of(a2, 8, g[hi].min); snprintf(t, sizeof t, "Stillest %s, noisiest %s", a1, a2); }
    else snprintf(t, sizeof t, checks ? "1 check-in today" : "No check-ins yet today");
    line_at(ctx, t, FONT_KEY_GOTHIC_18, 0, 178, 200, 22, GColorLightGray, GTextAlignmentCenter);
  } else if (s_today_look == 1) {   // every stone: white ones pile up from the line, black ones hang below it, by the hour
    int up[24] = { 0 }, down[24] = { 0 }, step = 12, r = 5;
    for (int i = 0; i < n; i++) { int h = clampi(g[i].min / 60, 0, 23); if ((g[i].what & 3) == 1) up[h]++; if ((g[i].what & 3) == 2) down[h]++; }
    for (int h = 0; h < 24; h++) while (r > 2 && (up[h] > 60 / step || down[h] > 60 / step)) { step -= 2; r--; }
    memset(up, 0, sizeof up); memset(down, 0, sizeof down);
    rule(ctx, 102, GColorLightGray);
    for (int i = 0; i < n; i++) {
      int h = clampi(g[i].min / 60, 0, 23), x = x_of(h * 60 + 30), k = g[i].what & 3;
      mini(ctx, x, k == 1 ? 102 - 7 - step * up[h]++ : k == 2 ? 102 + 7 + step * down[h]++ : 102, r, shade_of(&g[i]));
    }
    hours(ctx, 172);
    snprintf(t, sizeof t, "%d white", w); line_at(ctx, t, FONT_KEY_GOTHIC_18_BOLD, 8, 22, 90, 22, GColorWhite, GTextAlignmentLeft);
    snprintf(t, sizeof t, "%d black", b); line_at(ctx, t, FONT_KEY_GOTHIC_18_BOLD, 8, 154, 90, 22, GColorWhite, GTextAlignmentLeft);
  } else {                          // a glance: two stones, two numbers, the last log
    mini(ctx, 54, 66, 26, 255); mini(ctx, 146, 66, 26, 0);
    snprintf(t, sizeof t, "%d", w); line_at(ctx, t, FONT_KEY_BITHAM_42_BOLD, 4, 92, 100, 50, GColorWhite, GTextAlignmentCenter);
    snprintf(t, sizeof t, "%d", b); line_at(ctx, t, FONT_KEY_BITHAM_42_BOLD, 96, 92, 100, 50, GColorWhite, GTextAlignmentCenter);
    if (last < 0) strcpy(t, "No stones yet today");
    else { clock_of(a1, 8, g[last].min); int k = g[last].what & 3; snprintf(t, sizeof t, "Last at %s: %s", a1, g[last].noise == PLAIN ? k == 1 ? "white stone" : "black stone" : WORDS[word_of(g[last].noise)]); }
    line_at(ctx, t, FONT_KEY_GOTHIC_18, 0, 154, 200, 24, GColorLightGray, GTextAlignmentCenter);
  }
  // Said only when the phone has been quiet for over an hour, since its logs may be missing.
  if (s_phone_seen < 0) strcpy(t, "Nothing from the phone yet today");
  else if (now_min() - s_phone_seen > 60) { clock_of(a1, 8, s_phone_seen); snprintf(t, sizeof t, "Phone's logs up to %s", a1); }
  else return;
  line_at(ctx, t, FONT_KEY_GOTHIC_18, 0, 202, 200, 24, GColorWhite, GTextAlignmentCenter);
}

static int height(const char *s, const char *font) { return graphics_text_layout_get_content_size(s, fonts_get_system_font(font), GRect(0, 0, 188, 1000), GTextOverflowModeWordWrap, GTextAlignmentLeft).h; }
static void draw_passage(GContext *ctx) {
  static const char *fonts[] = { FONT_KEY_GOTHIC_28, FONT_KEY_GOTHIC_24, FONT_KEY_GOTHIC_18, FONT_KEY_GOTHIC_14 };
  const char *l = PASSAGES[s_pass].line, *q = PASSAGES[s_pass].question; int f = 0;
  if (s_pass_look == 0) {           // the largest size that fits both on one page
    while (f < 3 && height(l, fonts[f]) + height(q, fonts[f]) + 18 > 200) f++;
    int h = height(l, fonts[f]);
    APP_LOG(APP_LOG_LEVEL_INFO, "passage %s size %d height %d", PASSAGES[s_pass].ref, f, h + height(q, fonts[f]) + 18);
    line_at(ctx, l, fonts[f], 6, 22, 188, h + 8, GColorLightGray, GTextAlignmentLeft);
    line_at(ctx, q, fonts[f], 6, 22 + h + 12, 188, 228, GColorWhite, GTextAlignmentLeft);
  } else if (s_pass_look == 1) {    // the line on its own, then the question
    const char *s = s_page ? q : l; while (f < 3 && height(s, fonts[f]) > 172) f++;
    int h = height(s, fonts[f]);
    line_at(ctx, s, fonts[f], 6, 24 + (172 - h) / 2, 188, h + 8, s_page ? GColorWhite : GColorLightGray, GTextAlignmentLeft);
    for (int i = 0; i < 2; i++) { graphics_context_set_fill_color(ctx, i == s_page ? GColorWhite : GColorDarkGray); graphics_fill_circle(ctx, GPoint(94 + i * 12, 218 + s_pull), 3); }
  } else {                          // both at the largest size, scrolled
    int h = height(l, fonts[0]), all_h = h + 16 + height(q, fonts[0]); s_scroll_max = all_h > 196 ? all_h - 196 : 0;
    line_at(ctx, l, fonts[0], 6, 22 - s_scroll, 188, h + 8, GColorLightGray, GTextAlignmentLeft);
    line_at(ctx, q, fonts[0], 6, 22 - s_scroll + h + 16, 188, 1000, GColorWhite, GTextAlignmentLeft);
    if (s_scroll < s_scroll_max) { graphics_context_set_fill_color(ctx, GColorBlack); graphics_fill_rect(ctx, GRect(0, 214 + s_pull, 200, 14), 0, GCornerNone); arrow(ctx, 100, 217 + s_pull, 0, 1); }
  }
}
static void draw_reading(GContext *ctx) {
  char hm[8]; time_t t = time(NULL); strftime(hm, sizeof hm, clock_is_24h_style() ? "%H:%M" : "%l:%M", localtime(&t));
  if (s_at == AT_TODAY) draw_today(ctx); else draw_passage(ctx);
  graphics_context_set_fill_color(ctx, GColorBlack); graphics_fill_rect(ctx, GRect(0, s_pull, 200, 22), 0, GCornerNone);
  if (s_note[0]) { graphics_context_set_fill_color(ctx, GColorWindsorTan); graphics_fill_rect(ctx, GRect(0, s_pull, 200, 24), 0, GCornerNone); line_at(ctx, s_note, FONT_KEY_GOTHIC_18_BOLD, 0, -1, 200, 22, GColorWhite, GTextAlignmentCenter); return; }
  line_at(ctx, s_at == AT_TODAY ? "Today" : PASSAGES[s_pass].ref, FONT_KEY_GOTHIC_18, 6, -3, 110, 22, GColorLightGray, GTextAlignmentLeft);
  line_at(ctx, hm[0] == ' ' ? hm + 1 : hm, FONT_KEY_GOTHIC_18_BOLD, 104, -3, 90, 22, GColorWhite, GTextAlignmentRight);
}
