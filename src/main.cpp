// Daily fortune display: Wi-Fi setup, clock, touch, web page and updates.
#include <Arduino.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Update.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <vector>
#include "board.h"
#include "config.h"
#include "slide.h"
#include "ui.h"

static LGFX lcd;
static WiFiManager wm;
static WebServer server(80);
static Preferences prefs;
static char setupPass[9];
static bool servicesUp = false, wasOnline = false, setupShown = false;
static bool otaAuthed = false, otaOk = false;

enum Mode : uint8_t { MODE_MESSAGE, MODE_SETUP, MODE_RUN };
static Mode mode = MODE_MESSAGE;
static lgfx::LGFX_Sprite band;
static Fortune fortune;
static View view;
static long shownDay = -1;
static uint8_t page = PAGE_SCENE, rotation = 1;
static int bright = DAY_BRIGHT;
static uint32_t pageSince = 0, frameMs = 0;
static bool byTouch = false, nightNow = false;

// Touch is sampled on its own task every 8 ms, so quick flicks are caught while the picture is being drawn.
struct Touch {
  volatile bool down = false;
  volatile uint32_t count = 0, t0 = 0, t1 = 0;     // touches so far; start and end times
  volatile int x0 = 0, y0 = 0, x = 0, y = 0;
  volatile float vx = 0;                           // speed when the finger lifted, pixels per ms
};
static Touch touch;
static void touchTask(void*) {
  int hx[12] = {}, hy[12] = {}; uint32_t ht[12] = {};
  int n = 0, miss = 0;
  auto mid = [](int a, int b, int c) { return max(min(a, b), min(max(a, b), c)); };
  TickType_t wake = xTaskGetTickCount();
  for (;;) {
    vTaskDelayUntil(&wake, pdMS_TO_TICKS(8));
    int32_t x, y;
    if (lcd.getTouch(&x, &y)) {
      miss = 0;
      for (int i = 11; i; i--) { hx[i] = hx[i - 1]; hy[i] = hy[i - 1]; ht[i] = ht[i - 1]; }
      hx[0] = x; hy[0] = y; ht[0] = millis();
      if (n < 12) n++;
      if (n < 3) continue;
      touch.x = mid(hx[0], hx[1], hx[2]); touch.y = mid(hy[0], hy[1], hy[2]);   // drops single stray readings
      if (!touch.down) { touch.x0 = touch.x; touch.y0 = touch.y; touch.t0 = ht[2]; touch.vx = 0; touch.count++; touch.down = true; }
    } else if (n && ++miss >= 3) {
      if (touch.down) {                              // the last readings wander as pressure falls, so skip two
        int a = 2, b = min(n - 1, 10);
        if (b > a + 1 && ht[a] > ht[b]) touch.vx = (float)(hx[a] - hx[b]) / (ht[a] - ht[b]);
        if (n > 2) touch.x = hx[2];
        touch.t1 = millis();
        touch.down = false;
      }
      n = 0;
    }
  }
}

template <class F> static void paint(F draw, bool yield = false) {
  for (int y = 0; y < SCREEN_H; y += BAND_H) {
    if (yield && touch.down) return;
    draw(y);
    band.pushSprite(&lcd, 0, y);
  }
}
static void showMessage(const char* title, const char* a = "", const char* b = "") {
  mode = MODE_MESSAGE;
  paint([&](int y) { uiMessage(band, y, title, a, b); });
}
static void showSetup() {
  mode = MODE_SETUP;
  paint([](int y) { uiSetup(band, y, SETUP_AP_NAME, setupPass); });
}
// The second core paints half of every strip.
static TaskHandle_t helper = nullptr, painter = nullptr;
static volatile int halfY = 0;
static void helperTask(void*) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    sceneBand((uint16_t*)band.getBuffer() + SCREEN_W * BAND_H / 2, halfY, BAND_H / 2);
    xTaskNotifyGive(painter);
  }
}
void scenePaint(uint16_t* out, int y0, int rows) {
  halfY = y0 + rows / 2;
  painter = xTaskGetCurrentTaskHandle();
  xTaskNotifyGive(helper);
  sceneBand(out, y0, rows / 2);
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}
static void showPage(bool yield = false) {
  if (page == PAGE_SCENE) sceneFrame(millis());
  paint([](int y) { uiPage(band, y, (Page)page, view); }, yield);
}
// Changes page with a short dip in the backlight, so one picture melts into the next.
static void goTo(uint8_t p) {
  for (int i = 6; i >= 1; i--) { lcd.setBrightness(bright * i / 7); delay(28); }
  page = p; byTouch = false;
  showPage();
  for (int i = 2; i <= 7; i++) { lcd.setBrightness(bright * i / 7); delay(28); }
  pageSince = millis();
}
// The living picture rests on screen. By day it gives way to the reading now and then.
static void animate() {
  if (mode != MODE_RUN) return;
  uint32_t ms = millis(), on = ms - pageSince;
  if (page == PAGE_SCENE) {
    if (!nightNow && on > 40000) {                  // today, money and relationships take turns
      static uint8_t turn = 0;
      return goTo(PAGE_TODAY + turn++ % 3);
    }
    static uint32_t last = 0;
    if (ms - last < 60) return;
    last = ms;
    showPage(true);
    if (!touch.down) frameMs = millis() - ms;
  } else if (on > (byTouch ? 60000u : 25000u)) goTo(PAGE_SCENE);
}

// Works out the reading when the date changes; follows the clock for dimming and the greeting.
static void tick() {
  time_t t = time(nullptr);
  if (t < 1790000000) return;                       // no network time yet
  struct tm lt;
  localtime_r(&t, &lt);
  bool night = lt.tm_hour >= NIGHT_START || lt.tm_hour < MORNING;
  bool morning = lt.tm_hour >= MORNING && lt.tm_hour < 11;
  nightNow = night;
  int want = night ? NIGHT_BRIGHT : DAY_BRIGHT;
  if (want != bright) lcd.setBrightness(bright = want);
  static uint32_t lit = 0;
  bool relight = !lit || millis() - lit > 20000 || shownDay < 0;
  long n = daysFrom(lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday);
  auto light = [&]() {
    lit = millis();
    float h = lt.tm_hour + lt.tm_min / 60.f - (lt.tm_isdst > 0 ? 1 : 0);
    sceneSet({h < 0 ? h + 24 : h, view.r.day.decl, view.r.day.elong, view.r.day.m, view.r.el, view.r.day.level});
  };
  if (n == shownDay && relight) light();
  if (n == shownDay && morning == view.morning && mode == MODE_RUN) return;
  if (n != shownDay) {
    uint32_t t0 = millis();
    view.r = fortune.read(n);
    view.o = outlook(n);
    shownDay = n;
    page = PAGE_SCENE; pageSince = millis();
    light();
    Serial.printf("[fortune] day %ld ready in %u ms\n", n, (unsigned)(millis() - t0));
  }
  view.morning = morning;
  mode = MODE_RUN;
  showPage();
}

// ---- swiping: the page follows the finger, then glides home or on to its neighbour
static int slid = 0;
static uint32_t slideSteps = 0, slideMsMax = 0, slideMsAll = 0;
static int lastDx = 0, lastMs = 0; static float lastV = 0;

static uint8_t neighbour(int which) { return (page + which + PAGE_COUNT) % PAGE_COUNT; }
static void slide(int to) {
  if (to == slid) return;
  uint32_t t = millis();
  slideMove(slid, to,
    [](int which, int x0, int x1) {                  // paint only these columns
      sceneClip(x0, x1);
      for (int y = 0; y < SCREEN_H; y += BAND_H) {
        band.setClipRect(x0, 0, x1 - x0, BAND_H);
        uiPage(band, y, (Page)neighbour(which), view);
        lcd.setClipRect(x0, y, x1 - x0, BAND_H);
        band.pushSprite(&lcd, 0, y);
      }
      band.clearClipRect(); lcd.clearClipRect(); sceneClip(0, SCREEN_W);
    },
    [](int s) { lcd.startWrite(); lcd.writeCommand(0x37); lcd.writeData16(s); lcd.endWrite(); });
  t = millis() - t; slideSteps++; slideMsAll += t; if (t > slideMsMax) slideMsMax = t;
}
// Glides from where the finger left it to -1, 0 or +1 pages away, slowing gently at the end.
static void glide(int which) {
  int from = slid, to = which * SCREEN_W;
  float len = 140 + abs(to - from) * .75f;
  for (uint32_t t0 = millis(); slid != to;) {
    float t = (millis() - t0) / len, q = 1 - t;
    slide(t >= 1 ? to : (int)lroundf(to + (from - to) * q * q * q));
    delay(1);
  }
  slid = 0;                                          // a full slide is a full turn of the scroll
  page = neighbour(which);
  pageSince = millis(); byTouch = true;
}
static void swipeStart() {
  slideSteps = slideMsMax = slideMsAll = 0;
  if (page != PAGE_SCENE) sceneFrame(millis());      // the picture holds still while it slides
}
// Swipe left or right: change page (SWIPE_DIR sets which way the screens move). Hold still 1.5 s: turn the picture upside down (remembered).
static void pollTouch() {
  static uint32_t seen = 0;
  if (touch.count == seen) return;
  seen = touch.count;
  bool drag = false, held = false;
  int x0 = touch.x0, y0 = touch.y0, dx = 0;
  while (touch.down && touch.count == seen) {
    dx = SWIPE_DIR * (touch.x - x0);
    int dy = touch.y - y0;
    if (!drag && !held && mode == MODE_RUN && abs(dx) > 10 && abs(dx) > abs(dy)) { drag = true; swipeStart(); }
    if (drag) slide(constrain(-dx, -SCREEN_W + 1, SCREEN_W - 1));
    else if (!held && abs(dx) < 10 && abs(dy) < 10 && millis() - touch.t0 >= 1500) {
      held = true;
      rotation = rotation == 1 ? 3 : 1;
      prefs.putUChar("rot", rotation);
      lcd.setRotation(rotation);
      if (mode == MODE_RUN) showPage(); else if (mode == MODE_SETUP) showSetup();
    }
    delay(2);
  }
  if (held || mode != MODE_RUN) return;
  if (touch.count == seen) dx = SWIPE_DIR * (touch.x - x0);
  float v = SWIPE_DIR * touch.vx;
  lastDx = dx; lastMs = touch.t1 - touch.t0; lastV = v;
  int which = 0;
  if (abs(dx) > 100 && v * dx >= -.05f * abs(dx)) which = dx < 0 ? 1 : -1;       // dragged far enough
  else if (abs(dx) > 18 && fabsf(v) > .22f && v * dx > 0) which = dx < 0 ? 1 : -1;   // or a quick flick
  if (!drag && !which) return;
  if (!drag) swipeStart();
  glide(which);
}

// The page as a BMP, drawn from the same code as the screen.  /screen.bmp?page=0..8 (0 is the living picture)
static void onScreen() {
  if (mode != MODE_RUN) return server.send(503, "text/plain", "not ready\n");
  Page p = (Page)(server.hasArg("page") ? constrain(server.arg("page").toInt(), 0, PAGE_COUNT - 1) : page);
  uint8_t h[54] = {'B', 'M'};
  auto put = [&](int at, int32_t v) { memcpy(h + at, &v, 4); };
  put(2, 54 + 230400); put(10, 54); put(14, 40); put(18, SCREEN_W); put(22, -SCREEN_H); h[26] = 1; h[28] = 24; put(34, 230400);
  server.setContentLength(sizeof h + 230400);
  server.send(200, "image/bmp", "");
  server.sendContent((const char*)h, sizeof h);
  static uint8_t row[SCREEN_W * 3];
  for (int y = 0; y < SCREEN_H; y += BAND_H) {
    uiPage(band, y, p, view);
    for (int r = 0; r < BAND_H; r++) {
      for (int x = 0; x < SCREEN_W; x++) { auto c = band.readPixelRGB(x, r); row[x * 3] = c.b; row[x * 3 + 1] = c.g; row[x * 3 + 2] = c.r; }
      server.sendContent((const char*)row, sizeof row);
    }
  }
}

static void onUpload() {
  HTTPUpload& up = server.upload();
  if (up.status == UPLOAD_FILE_START) {
    otaOk = false;
    otaAuthed = *OTA_PASSWORD && server.authenticate(OTA_USER, OTA_PASSWORD);   // no password set: updates over Wi-Fi stay off
    if (otaAuthed) { showMessage("업데이트 중", "전원을 끄지 마세요"); Update.begin(UPDATE_SIZE_UNKNOWN); }
  } else if (!otaAuthed) {
    return;
  } else if (up.status == UPLOAD_FILE_WRITE) {
    if (!Update.hasError()) Update.write(up.buf, up.currentSize);
  } else if (up.status == UPLOAD_FILE_END) {
    otaOk = Update.end(true);
  } else if (up.status == UPLOAD_FILE_ABORTED) {
    Update.abort();
  }
}

static void onUploadDone() {
  if (!*OTA_PASSWORD) return server.send(403, "text/plain", "Set a password in secrets.ini to allow updates over Wi-Fi.\n");
  if (!otaAuthed) return server.requestAuthentication();
  otaAuthed = false;
  if (!otaOk) shownDay = -1;   // go back to the reading
  if (!otaOk) return server.send(500, "text/plain", String("Update failed: ") + Update.errorString() + "\n");
  server.send(200, "text/plain", "Update OK, restarting.\n");
  delay(600);
  ESP.restart();
}

static int localHour() { time_t t = time(nullptr); struct tm lt; localtime_r(&t, &lt); return lt.tm_hour; }

static void startServices() {
  servicesUp = true;
  WiFi.setSleep(false);
  configTzTime(TIME_ZONE, "pool.ntp.org", "time.google.com");
  if (MDNS.begin(HOSTNAME)) MDNS.addService("http", "tcp", 80);
  auto status = []() {
    server.send(200, "application/json",
                String("{\"device\":\"" HOSTNAME "\",\"ip\":\"") + WiFi.localIP().toString() + "\",\"rssi\":" +
                    WiFi.RSSI() + ",\"uptime_s\":" + millis() / 1000 + ",\"mode\":" + (int)mode + ",\"day\":" + shownDay +
                    ",\"page\":" + (int)page + ",\"touches\":" + touch.count + ",\"swipe_dx\":" + lastDx + ",\"swipe_ms\":" + lastMs + ",\"swipe_v\":" + lastV + ",\"slide_steps\":" + slideSteps + ",\"frame_ms\":" + frameMs + ",\"local_hour\":" + localHour() + ",\"free_heap\":" + ESP.getFreeHeap() + "}\n");
  };
  server.on("/", HTTP_GET, status);
  server.on("/status", HTTP_GET, status);
  server.on("/screen.bmp", HTTP_GET, onScreen);
  server.on("/swipe", HTTP_GET, []() {               // ?dir=1 next, ?dir=-1 previous
    if (mode == MODE_RUN) { swipeStart(); glide(server.arg("dir").toInt() < 0 ? -1 : 1); }
    server.send(200, "application/json", String("{\"page\":") + (int)page + ",\"steps\":" + slideSteps + ",\"avg_ms\":" + (slideSteps ? slideMsAll / slideSteps : 0) + ",\"max_ms\":" + slideMsMax + "}\n");
  });
  server.on("/update", HTTP_POST, onUploadDone, onUpload);
  server.begin();
}

// Hold BOOT for 5 s to forget the Wi-Fi and start setup again.
static void pollButton() {
  static uint32_t downAt = 0;
  if (digitalRead(PIN_BOOT) == HIGH) { downAt = 0; return; }
  if (!downAt) downAt = millis() | 1;
  else if (millis() - downAt >= 5000) {
    showMessage("와이파이 초기화", "다시 시작할게요");
    wm.resetSettings();
    delay(1200);
    ESP.restart();
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT, INPUT_PULLUP);
  for (int p : {PIN_LED_R, PIN_LED_G, PIN_LED_B}) { pinMode(p, OUTPUT); digitalWrite(p, HIGH); }
  bool ok = lcd.begin();
  prefs.begin("setup", false);
  rotation = prefs.getUChar("rot", 1) == 3 ? 3 : 1;
  lcd.setRotation(rotation);
  lcd.setBrightness(DAY_BRIGHT);
  lcd.startWrite();                                  // the whole screen scrolls, starting at zero
  lcd.writeCommand(0x33); lcd.writeData16(0); lcd.writeData16(320); lcd.writeData16(0);
  lcd.writeCommand(0x37); lcd.writeData16(0);
  lcd.endWrite();
  band.setColorDepth(16);
  bool mem = band.createSprite(SCREEN_W, BAND_H) != nullptr, fonts = uiBegin();
  xTaskCreatePinnedToCore(touchTask, "touch", 3072, nullptr, 3, nullptr, 0);
  xTaskCreatePinnedToCore(helperTask, "paint", 4096, nullptr, 1, &helper, 0);
  Serial.printf("\n[boot] %s, lcd %d buffer %d fonts %d\n", DEVICE_NAME, ok, mem, fonts);
  showMessage("오늘의 운세", "준비하고 있어요");

  WiFi.mode(WIFI_STA);
  // Random setup password, made once and kept (radio is on, so esp_random is truly random).
  String pw = prefs.getString("setuppw", "");
  if (pw.length() != 8) {
    static const char letters[] = "abcdefghjknpqrstuvxyz23456789";
    pw = "";
    for (int i = 0; i < 8; i++) pw += letters[esp_random() % (sizeof(letters) - 1)];
    prefs.putString("setuppw", pw);
  }
  strlcpy(setupPass, pw.c_str(), sizeof setupPass);

  wm.setDebugOutput(false);
  wm.setConfigPortalBlocking(false);
  wm.setHostname(HOSTNAME);
  wm.setTitle(DEVICE_NAME);
  wm.setDarkMode(true);
  wm.setShowInfoUpdate(false);
  wm.setConnectTimeout(20);
  static std::vector<const char*> menu = {"wifi"};
  wm.setMenu(menu);
  // WiFiManager's own upload and erase pages have no password, so block them.
  wm.setWebServerCallback([]() {
    auto deny = []() { wm.server->send(403, "text/plain", "Not available during setup.\n"); };
    for (const char* path : {"/update", "/u", "/erase", "/info"}) wm.server->on(path, deny);
  });
  wm.setAPCallback([](WiFiManager*) {
    setupShown = true;
    showSetup();
    Serial.println("[wifi] setup network is up: " SETUP_AP_NAME);
  });
  if (wm.getWiFiIsSaved()) {
    wm.setConfigPortalTimeout(180);  // router may be down briefly: retry after 3 min
    showMessage("오늘의 운세", "와이파이에 연결하고 있어요");
  }
  wm.autoConnect(SETUP_AP_NAME, setupPass);
}

void loop() {
  wm.process();
  pollButton();
  bool portal = wm.getConfigPortalActive();
  bool online = WiFi.status() == WL_CONNECTED && !portal;
  if (online && !servicesUp) startServices();
  if (online && !wasOnline) {
    setupShown = false;
    if (shownDay < 0) showMessage("연결됐어요", "시간을 맞추고 있어요");
    Serial.printf("[wifi] connected, http://%s.local or http://%s\n", HOSTNAME, WiFi.localIP().toString().c_str());
  } else if (!online && wasOnline) {
    Serial.println("[wifi] lost, reconnecting");
  } else if (!online && setupShown && !portal) {
    ESP.restart();  // setup timed out
  }
  wasOnline = online;
  if (online) server.handleClient();
  pollTouch();
  static uint32_t lastTick = 0;
  if (!portal && millis() - lastTick > 500) { lastTick = millis(); tick(); }
  if (!portal) animate();
  delay(5);
}
