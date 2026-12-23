// Throwaway test: does a log get from the watch to a file on the iPhone, and a message back?
// Select logs. Up reads the phone's message. Logs wait on the watch until the phone says "saved".
#include <pebble.h>

#define KEY_QUEUE 1
#define KEY_NEXT_ID 2
#define MAX_QUEUE 30
#define RETRY_MS 8000

typedef struct { int32_t id; int32_t time; } Log;

static Window *s_window;
static TextLayer *s_layer;
static char s_text[420];
static Log s_queue[MAX_QUEUE];
static int s_count;
static bool s_ready;
static AppTimer *s_retry;
static int32_t s_sent_id;
static uint64_t s_sent_ms, s_launch_ms;
static int s_ready_ms = -1, s_saved_ms = -1;
static char s_saved[24] = "none yet";
static char s_today[112] = "not read yet";
static char s_error[112];

static uint64_t now_ms(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (uint64_t)s * 1000 + ms;
}

static void firmware(char *out, size_t size) {
  WatchInfoVersion v = watch_info_get_firmware_version();
  snprintf(out, size, "%d.%d.%d", v.major, v.minor, v.patch);
}

static void render(void) {
  char fw[16];
  firmware(fw, sizeof(fw));
  snprintf(s_text, sizeof(s_text),
           "SELECT log   UP read\nWaiting: %d\nSaved: %s (%d ms)\nPhone: %s\n%s%s\nReady %d ms  fw %s",
           s_count, s_saved, s_saved_ms, s_today, s_error[0] ? "ERROR " : "", s_error, s_ready_ms, fw);
  text_layer_set_text(s_layer, s_text);
}

static void store(void) {
  // One value holds at most 256 bytes: 30 logs of 8 bytes.
  if (s_count) persist_write_data(KEY_QUEUE, s_queue, s_count * sizeof(Log));
  else persist_delete(KEY_QUEUE);
}

static void flush(void *unused);

static void retry_later(void) {
  if (s_retry) app_timer_cancel(s_retry);
  s_retry = app_timer_register(RETRY_MS, flush, NULL);
}

// Sends the oldest waiting log. The next one goes when its "saved" arrives.
static void flush(void *unused) {
  s_retry = NULL;
  if (!s_ready || !s_count) return;
  retry_later();
  DictionaryIterator *it;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) return;
  char fw[16];
  firmware(fw, sizeof(fw));
  dict_write_int32(it, MESSAGE_KEY_LogId, s_queue[0].id);
  dict_write_int32(it, MESSAGE_KEY_LogTime, s_queue[0].time);
  dict_write_cstring(it, MESSAGE_KEY_Firmware, fw);
  if (s_sent_id != s_queue[0].id) {
    s_sent_id = s_queue[0].id;
    s_sent_ms = now_ms();
  }
  app_message_outbox_send();
}

static void read_today(void) {
  DictionaryIterator *it;
  if (app_message_outbox_begin(&it) != APP_MSG_OK) return;
  dict_write_int32(it, MESSAGE_KEY_ReadToday, 1);
  app_message_outbox_send();
}

static void select_click(ClickRecognizerRef r, void *c) {
  if (s_count == MAX_QUEUE) {
    snprintf(s_error, sizeof(s_error), "watch is full");
    render();
    return;
  }
  int32_t id = persist_exists(KEY_NEXT_ID) ? persist_read_int(KEY_NEXT_ID) : 1;
  persist_write_int(KEY_NEXT_ID, id + 1);
  s_queue[s_count++] = (Log){ .id = id, .time = (int32_t)time(NULL) };
  store();
  s_error[0] = 0;
  vibes_short_pulse();
  render();
  if (s_count == 1) flush(NULL);
}

static void up_click(ClickRecognizerRef r, void *c) {
  s_error[0] = 0;
  snprintf(s_today, sizeof(s_today), "asking...");
  render();
  read_today();
}

static void inbox(DictionaryIterator *it, void *c) {
  Tuple *t;
  if (dict_find(it, MESSAGE_KEY_Ready)) {
    s_ready = true;
    s_ready_ms = (int)(now_ms() - s_launch_ms);
    if (s_count) flush(NULL);
    else read_today();
  }
  if ((t = dict_find(it, MESSAGE_KEY_SavedId))) {
    Tuple *when = dict_find(it, MESSAGE_KEY_SavedTime);
    int32_t id = t->value->int32;
    // A late "saved" for a log that is no longer first must not drop another log.
    if (s_count && when && s_queue[0].id == id && s_queue[0].time == when->value->int32) {
      memmove(s_queue, s_queue + 1, --s_count * sizeof(Log));
      store();
      s_saved_ms = (int)(now_ms() - s_sent_ms);
      snprintf(s_saved, sizeof(s_saved), "#%d", (int)id);
      s_error[0] = 0;
      if (s_count) flush(NULL);
      else read_today();
    }
  }
  if ((t = dict_find(it, MESSAGE_KEY_Today))) snprintf(s_today, sizeof(s_today), "%s", t->value->cstring);
  if ((t = dict_find(it, MESSAGE_KEY_Error))) snprintf(s_error, sizeof(s_error), "%s", t->value->cstring);
  render();
}

static void clicks(void *c) {
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click);
  window_single_click_subscribe(BUTTON_ID_UP, up_click);
}

int main(void) {
  s_launch_ms = now_ms();
  if (persist_exists(KEY_QUEUE)) {
    int bytes = persist_read_data(KEY_QUEUE, s_queue, sizeof(s_queue));
    s_count = bytes > 0 ? bytes / (int)sizeof(Log) : 0;
  }
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  Layer *root = window_get_root_layer(s_window);
  s_layer = text_layer_create(grect_inset(layer_get_bounds(root), GEdgeInsets(6)));
  text_layer_set_background_color(s_layer, GColorClear);
  text_layer_set_text_color(s_layer, GColorWhite);
  text_layer_set_font(s_layer, fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD));
  layer_add_child(root, text_layer_get_layer(s_layer));
  window_set_click_config_provider(s_window, clicks);
  render();
  window_stack_push(s_window, true);
  app_message_register_inbox_received(inbox);
  app_message_open(512, 256);
  app_event_loop();
  text_layer_destroy(s_layer);
  window_destroy(s_window);
}
