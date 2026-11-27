#include <LovyanGFX.hpp>
#include <WiFi.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <time.h>
#include <math.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

// ====== EKRAN AYARLARI ======
#define USE_ST7789    1      
#define PANEL_ROT     0
#define INVERT_COL    0      
// ============================

// ====== DOKUNMA YONU ======
#define TOUCH_FLIP_Y  1      
#define TOUCH_FLIP_X  0      
// ==========================

// ====== FIZIKSEL BUTON PINI (GPIO 27) ======
#define HOME_BTN_PIN  27

uint16_t calData[8] = {0, 0, 0, 0, 0, 0, 0, 0};

class LGFX : public lgfx::LGFX_Device {
#if USE_ST7789
  lgfx::Panel_ST7789 _panel;
#else
  lgfx::Panel_ILI9341 _panel;
#endif
  lgfx::Bus_SPI _bus;
  lgfx::Light_PWM _light;
  lgfx::Touch_XPT2046 _touch;

public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;
      cfg.freq_read = 10000000;
      cfg.pin_sclk = 14;
      cfg.pin_mosi = 13;
      cfg.pin_miso = 12;
      cfg.pin_dc = 2;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs = 15;
      cfg.pin_rst = -1;
      cfg.pin_busy = -1;
      cfg.panel_width = 240;
      cfg.panel_height = 320;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = PANEL_ROT;
      cfg.readable = false;
      cfg.invert = INVERT_COL;
      cfg.rgb_order = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }
    {
      auto cfg = _light.config();
      cfg.pin_bl = 21;
      cfg.invert = false;
      cfg.freq = 44100;
      cfg.pwm_channel = 7;
      _light.config(cfg);
      _panel.setLight(&_light);
    }
    {
      auto cfg = _touch.config();
      cfg.x_min = 300;
      cfg.x_max = 3900;
      cfg.y_min = 200;
      cfg.y_max = 3700;
      cfg.pin_int = -1;
      cfg.bus_shared = false;
      cfg.offset_rotation = 0;
      cfg.spi_host = SPI3_HOST;
      cfg.freq = 1000000;
      cfg.pin_sclk = 25;
      cfg.pin_mosi = 32;
      cfg.pin_miso = 39;
      cfg.pin_cs = 33;
      _touch.config(cfg);
      _panel.setTouch(&_touch);
    }
    setPanel(&_panel);
  }
};

LGFX lcd;

// ============================================================
// CAAY OS & TECHNO AI & WIFI & MINECRAFT & TETRIS & TÜM UYGULAMALAR
// ============================================================

#define WORLD_W 512
#define WORLD_H 64
#define VW 10                  
#define VH 7                    
#define TS 28                  
#define UI_Y 196                

#define HB_X 280                
#define HB_W 40
#define HB_H 19.3              

#define C565(r,g,b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))

// Blok ve Eşya Kodlari
#define B_AIR        0
#define B_GRASS      1
#define B_DIRT       2
#define B_STONE      3
#define B_WOOD       4
#define B_LEAVES     5
#define B_PLANKS     6
#define B_SAND       7
#define B_BEDROCK    8
#define B_GLASS      9
#define B_COAL       10
#define B_IRON       11        
#define B_DIAMOND    12        
#define B_CRAFT      13        
#define B_PICKAXE    14
#define B_SWORD      15        
#define B_TORCH      16        
#define B_GOLD_BLOCK 17        
#define B_DIAMOND_BLK 18      
#define B_BOOKSHELF  19        
#define B_CHEST      20        
#define B_DOOR       21        
#define B_DOOR_OPEN  22        
#define B_VILLAGE    23        

#define P_HEAD       30
#define P_BODY       31
#define M_COW        32        
#define M_VILLAGER   33        

uint16_t COL_SKY = C565(135, 206, 250);

const uint8_t allItems[17] = {B_WOOD, B_PLANKS, B_STONE, B_DIRT, B_SAND, B_COAL, B_IRON, B_DIAMOND, B_SWORD, B_PICKAXE, B_TORCH, B_GOLD_BLOCK, B_DIAMOND_BLK, B_BOOKSHELF, B_CHEST, B_GLASS, B_DOOR};
uint8_t activeItems[17] = {0};
int activeItemCount = 0;
const uint8_t hardness[24] = {0, 1, 1, 3, 2, 1, 2, 1, 0, 1, 2, 3, 4, 2, 0, 0, 0, 4, 5, 2, 2, 1, 1, 2};

// Sistem Durumları
enum { ST_SPLASH, ST_MENU, ST_MC_MODE, ST_PLAY, ST_DEAD, ST_CRAFT, ST_RECIPES, ST_CALC, ST_SETTINGS, ST_TETRIS, ST_ANIM, ST_SNAKE, ST_STOPWATCH, ST_NOTES, ST_TECHNO_AI, ST_WIFI_LIST, ST_WIFI_KB, ST_AMONG, ST_DINO, ST_BOTTLE, ST_KIVI_GAME, ST_PAINT, ST_DRINK_NIGHT, ST_SODA_DEFENSE, ST_GALLERY, ST_PHOTO, ST_PIN, ST_FILES, ST_BLUE };
int state = ST_SPLASH;
unsigned long splashTimer = 0;
int splashPhase = 0;
int homePage = 0;
static int galleryPhotoSlot = -1;
static String galleryPhotoPath = "";
static int galleryScroll = 0;
static int filesScroll = 0;
static int galleryPathCount = 0;
static uint32_t galleryPhotoBytes = 0;
static unsigned long lastPinClockDraw = 0;
static unsigned long weatherHoldStart = 0;
static bool weatherBlueShown = false;
static unsigned long blueScreenAt = 0;
static int filesCategory = 0;
static String filesSelectedPath = "";
static int appDragId = -1;
static unsigned long appPressAt = 0;
static int appPressX = 0, appPressY = 0;
static bool appDragging = false;
static int appOffsetX[24] = {0};
static int appOffsetY[24] = {0};

// Kalıcı Hafıza & Wi-Fi & Saat
Preferences preferences;
int numNetworks = 0;
String ssidList[6];
String selectedSSID = "";
char kbBuffer[64] = "";
bool wifiConnecting = false;
static const int MAX_KNOWN_WIFI = 5;
String knownWifiSSID[MAX_KNOWN_WIFI];
String knownWifiPASS[MAX_KNOWN_WIFI];
int knownWifiCount = 0;
bool wifiSetupPending = false;
// Acilista Wi-Fi baglantisi asenkron yurutulur; dokunmatik dongusu bloke edilmez.
uint8_t wifiBootState = 0; // 0=bos, 1=tarama, 2=baglanti bekleniyor
int wifiBootScanCount = 0;
int wifiBootKnownIndex = 0;
unsigned long wifiBootConnectStarted = 0;
unsigned long lastTimeUpdate = 0;
const long gmtOffset_sec = 3 * 3600;
const int daylightOffset_sec = 0;

// Hava durumu: IP konumundan koordinat alir; gerekirse Izmir varsayilanina duser.
String weatherCity = "Konum bekleniyor";
float weatherLat = 0.0f, weatherLon = 0.0f;
float weatherTemp = 0.0f, weatherFeels = 0.0f, weatherWind = 0.0f;
int weatherHumidity = 0, weatherCode = -1;
bool weatherLocationValid = false;
bool weatherValid = false;
unsigned long weatherUpdatedAt = 0;
unsigned long weatherLastAttempt = 0;

// Ayarlar
int settingTab = 0;
int brightness = 200;
int saturation = 50;  
bool darkMode = false;
int colorTemp = 1;      
int cpuMhz = 200;      
int ramKb = 512;

// Telefon PIN kilidi (4 haneli)
bool pinEnabled = false;
bool pinUnlocked = false;
String phonePin = "";
String pinEntry = "";
int pinPurpose = 0; // 0=kilit ac, 1=PIN olustur, 2=PIN kapat
bool pinSwipeReady = false;

// ============================================================
// TEKNO YZ YEREL KOMUTLARI + DIKEY MOD + EKRAN KARARTMA
// ============================================================

// ---- Tekno YZ: internet ve API anahtari gerektirmeyen yerel asistan ----
#define AI_INPUT_MAX   90

// ---- Ekran yonu ----
#define LANDSCAPE_ROT   1     // yatay
#define PORTRAIT_ROT    0     // dikey (ters dikey istersen 2 yap)
#define TOUCH_FLIP_X_P  1     // DIKEYDE dokunma ters ise bu ikisini degistir
#define TOUCH_FLIP_Y_P  0
bool portraitMode = false;    // kullanicinin ayar tercihi
int curRot = -1;

// ---- Telefonlardaki gibi: 30 sn tam parlaklik, ardindan 5 sn'de yumusak kararma ----
#define DIM_START_MS  30000UL
#define DIM_FADE_MS    5000UL
bool sleepEnabled = true;
bool screenOff = false;
bool manualScreenLock = false;
bool lockHoldActive = false;
unsigned long lockHoldStart = 0;
unsigned long screenOffAt = 0;
unsigned long lastActivity = 0;
int lastAppliedBrightness = -1;
unsigned long versionTapAt = 0;
uint8_t versionTapCount = 0;
uint8_t kiviPeelProgress = 0;

// ---- Techno AI degiskenleri ----
struct AiLay { int W, H, qx, qy, qw, qh, rx, ry, rw, rh, by, bh, cols, rows; };
struct AiKb  { int x0, y0, kw, kh, gap; };
AiLay aiL;
AiKb  aiK;
char aiInputBuffer[AI_INPUT_MAX + 4] = "";
char aiLastQ[AI_INPUT_MAX + 4] = "";
char aiAnswer[1200] = "Merhaba! Ben Tekno YZ. Soru sormak icin SORU SOR tusuna dokun.";
bool aiKbOpen = false;
int  aiScroll = 0;
int  aiLineStart[120], aiLineLen[120], aiLineCount = 0;

// ---- Yon / uyku yardimcilari ----
// Bu fonksiyon sleepScreen/updateIdleBrightness tarafinda kullanildigi icin
// tanimindan once prototipi bulunmalidir.
void resetAnimationSessionForPhoneOff();
bool isPortrait() { return lcd.width() < lcd.height(); }

void setOrientation(bool portrait) {
  int r = portrait ? PORTRAIT_ROT : LANDSCAPE_ROT;
  if (r != curRot) {
    lcd.setRotation(r);
    curRot = r;
  }
}
void applyUserRotation() { setOrientation(portraitMode); }
void goLandscape()       { setOrientation(false); }

void sleepScreen() {
  // Ekran kapandigi andan itibaren iki saniyelik PIN esigi baslar.
  if (!screenOff) {
    screenOffAt = millis();
    resetAnimationSessionForPhoneOff();
  }
  screenOff = true;
  lcd.setBrightness(0);
  lastAppliedBrightness = 0;
}
void wakeScreen() {
  screenOff = false;
  lastActivity = millis();
  lcd.setBrightness(brightness);
  lastAppliedBrightness = brightness;
}

void updateIdleBrightness() {
  if (!sleepEnabled || screenOff) return;

  unsigned long idleMs = millis() - lastActivity;
  if (idleMs < DIM_START_MS) {
    // Hareketten sonra parlaklik dusuk kaldiysa normale don.
    if (lastAppliedBrightness != brightness) {
      lcd.setBrightness(brightness);
      lastAppliedBrightness = brightness;
    }
    return;
  }

  unsigned long fadeMs = idleMs - DIM_START_MS;
  if (fadeMs >= DIM_FADE_MS) {
    lcd.setBrightness(0);
    lastAppliedBrightness = 0;
    if (!screenOff) {
      screenOffAt = millis();
      resetAnimationSessionForPhoneOff();
    }
    screenOff = true;   // 30 + 5 saniye sonunda ekran tamamen kararir.
    return;
  }

  // 30. saniyeden 35. saniyeye kadar parlakligi dogrusal ve yumusak azalt.
  int targetBrightness = brightness - (int)((long)brightness * fadeMs / DIM_FADE_MS);
  targetBrightness = constrain(targetBrightness, 0, brightness);
  if (targetBrightness != lastAppliedBrightness) {
    lcd.setBrightness(targetBrightness);
    lastAppliedBrightness = targetBrightness;
  }
}
      

// Not Defteri Değişkenleri
char noteBuffer[64] = "Caay OS Notlar...";
bool capsLock = false;

// Techno AI Değişkenleri

// Tetris Değişkenleri
#define TETRIS_W 10
#define TETRIS_H 16
uint8_t tetrisBoard[TETRIS_H][TETRIS_W];
int tetrisScore = 0;
int curPieceX = 3, curPieceY = 0;
int curPieceShape = 0;
int curPieceRot = 0;
unsigned long lastTetrisDrop = 0;

// Animasyon Programı Değişkenleri
// Kareler LittleFS dosyasinda tutulur; RAM'de yalnizca duzenlenen kare bulunur.
static const uint16_t ANIM_FRAME_BYTES = 18; // 12x12 piksel, 1 bit/piksel
bool animCanvas[12][12];
int totalAnimFrames = 3;
int currentAnimFrame = 0;
bool storageReady = false;
bool paintReturnToGallery = false;
int animScrollOffset = 0;
bool isPlayingAnim = false;
unsigned long lastAnimFrameTime = 0;

// Yılan Oyunu Değişkenleri
#define SNAKE_MAX_LEN 50
int snakeX[SNAKE_MAX_LEN];
int snakeY[SNAKE_MAX_LEN];
int snakeLen = 3;
int snakeDir = 1;
int foodX = 5, foodY = 5;
int snakeScore = 0;
unsigned long lastSnakeTick = 0;

// Kronometre Değişkenleri
unsigned long stopwatchStart = 0;
unsigned long stopwatchElapsed = 0;
bool stopwatchRunning = false;

uint8_t overworldData[WORLD_H][WORLD_W];
uint8_t (*world)[WORLD_W] = overworldData;

int16_t shown[VH][VW];
uint8_t inv[35];

uint8_t craftGrid[3][3] = {{0,0,0},{0,0,0},{0,0,0}};
uint8_t craftResult = B_AIR;
uint8_t craftResultCount = 0;
int selectedMaterial = B_WOOD;

bool creative = false;
bool flying = false;
int hp = 10;

int px = 256, py = 40;    
int overworldX = 256, overworldY = 40;

int camX = -1, camY = -1;
int jumpLeft = 0;
int fallCount = 0;
int mode = 0;              
int sel = 0;                

int mineX = -1, mineY = -1, mineHits = 0;

bool wasTouched = false;
uint16_t touchStartX = 0;
uint16_t touchStartY = 0;
unsigned long lastTick = 0;
unsigned long lastMove = 0;
unsigned long lastFly = 0;
unsigned long lastJumpTap = 0;
unsigned long lastRegen = 0;
unsigned long deadTime = 0;

char calcInput[16] = "0";
char calcDisplay[24] = "0";
double calcVal1 = 0;
double calcVal2 = 0;
char calcOp = 0;
bool calcNewNum = true;

#define BTN_LEFT  0
#define BTN_RIGHT 1
#define BTN_JUMP  2
#define BTN_MODE  3
#define BTN_DOWN  4

// Prototipler
void showMenu();
void drawTime();
void drawWeatherMenuWidget();
void handleWeatherWidgetTouch(int x, int y);
bool fetchWeather();
String weatherJsonValue(const String &json, const char *key);
float weatherJsonNumber(const String &json, const char *key, float fallback);
const char* weatherDescription(int code);
void updateSplashAnimation();
void showWiFiList();
void handleWiFiListTouch(int x, int y);
void showWiFiKeyboard();
void drawWiFiKeyboardScreen();
void handleWiFiKeyboardTouch(int x, int y);
void drawKey(int x, int y, int w, int h, const char* keyStr);
void appendChar(const char* c);

void showMcModeSelect();
void startGame(bool cr);
void generateWorld();
bool solid(int x, int y);
bool freeCell(int x, int y);
int cellCode(int wx, int wy);
void render();
void drawHud();
void drawHotbar();
void updateActiveItems();
void drawTile(int code, int x, int y);
void drawItemIcon(int code, int x, int y, int size);
void drawButtons();
void drawButton(int slot);
int hitButton(int x, int y);
int numButtons();
int slotId(int slot);
int slotX(int slot);
int slotW();
void movePlayer(int dir);
void flyMove(int dy);
void physicsTick();
void worldTap(int x, int y);
void collect(uint8_t b);
void damage(int n);
void die();
void showCraftingMenu();
void drawCraftingScreen();
void showCalculator();
void drawCalcScreen();
void handleCalcTouch(int x, int y);
void showSettings();
void showPinScreen(int purpose);
void drawPinScreen();
void handlePinTouch(int x, int y);
void resetAnimationSessionForPhoneOff();
void drawKiviPeelGame();
void drawSettingsScreen();
void handleSettingsTouch(int x, int y);
void showNotesApp();
void drawNotesScreen();
void handleNotesTouch(int x, int y);
void showTechnoAI();
void drawTechnoAIScreen();
void handleTechnoAITouch(int x, int y);
void showTetris();
void drawTetrisScreen();
void updateTetrisBoardArea();
void handleTetrisTouch(int x, int y);
void tetrisTick();
void showAnimStudio();
void drawAnimScreen();
void handleAnimTouch(int x, int y);
void showSnakeGame();
void drawSnakeScreen();
void handleSnakeTouch(int x, int y);
void snakeTick();
void showStopwatchApp();
void drawStopwatchScreen();
void handleStopwatchTouch(int x, int y);
void ctext(const char* s, int cx, int y, int size, uint16_t fg, uint16_t bg);
bool inRect(int x, int y, int rx, int ry, int rw, int rh);
void updateFallingBlocks();
void updateMobs();
void showAmongUs();
void amongLoop(bool touching, bool newPress, int x, int y);
void showDino();
void showBottleFlip();
void showPaint();
void drawPaintScreen();
void drawPaintPalette();
void handlePaintTouch(int x, int y, bool raw);
void showGallery();
void handleGalleryTouch(int x, int y);
void drawGalleryScreen();
void showGalleryPhoto(int slot);
void drawGalleryPhotoScreen();
void showFilesApp();
void drawFilesScreen();
void handleFilesTouch(int x, int y);
void drawBlueEasterEgg();
String galleryPathAt(int index);
void refreshGalleryPaths();
bool loadAnimFrame(int index);
bool saveAnimFrame(int index);
void saveAnimationToGallery();
void showDrinkNight();
void drawDrinkNightScreen();
void handleDrinkNightTouch(int x, int y);
void drinkNightTick();
void showSodaDefense();
void drawSodaDefenseScreen();
void handleSodaDefenseTouch(int x, int y);
void sodaDefenseTick();
void drawDrinkMascot(int id, int x, int y, int scale);
void drawBottleUI();
void handleBottleTouch(int x, int y);
void bottleTick();
void initBtlSpr();
void updateBtlSpr();
void dinoLoop(bool touching, bool newPress, int x, int y);

static inline void fr(int x, int y, int a, int b, int w, int h, uint16_t col) {
  int x0 = x + a * TS / 16;
  int y0 = y + b * TS / 16;
  int x1 = x + (a + w) * TS / 16;
  int y1 = y + (b + h) * TS / 16;
  int ww = x1 - x0; if (ww < 1) ww = 1;
  int hh = y1 - y0; if (hh < 1) hh = 1;
  lcd.fillRect(x0, y0, ww, hh, col);
}

bool persistKnownWiFi() {
  bool ok = true;
  preferences.putUInt("wcount", (uint32_t)knownWifiCount);
  for (int i = 0; i < MAX_KNOWN_WIFI; ++i) {
    String sk = String("w") + String(i) + "s";
    String pk = String("w") + String(i) + "p";
    String ss = i < knownWifiCount ? knownWifiSSID[i] : "";
    String pw = i < knownWifiCount ? knownWifiPASS[i] : "";
    if (preferences.putString(sk.c_str(), ss) == 0 && ss.length() > 0) ok = false;
    if (preferences.putString(pk.c_str(), pw) == 0 && pw.length() > 0) ok = false;
  }
  // Yazilan kayitlari NVS'den geri okuyarak dogrula.
  for (int i = 0; i < knownWifiCount; ++i) {
    String sk = String("w") + String(i) + "s";
    String pk = String("w") + String(i) + "p";
    if (preferences.getString(sk.c_str(), "") != knownWifiSSID[i] ||
        preferences.getString(pk.c_str(), "") != knownWifiPASS[i]) ok = false;
  }
  return ok;
}

void loadKnownWiFi() {
  knownWifiCount = 0;
  uint32_t savedCount = preferences.getUInt("wcount", 0);
  int limit = (savedCount > 0 && savedCount <= MAX_KNOWN_WIFI) ? (int)savedCount : MAX_KNOWN_WIFI;
  for (int i = 0; i < limit; ++i) {
    String sk = String("w") + String(i) + "s";
    String pk = String("w") + String(i) + "p";
    String ss = preferences.getString(sk.c_str(), "");
    String pw = preferences.getString(pk.c_str(), "");
    if (ss.length() > 0) {
      knownWifiSSID[knownWifiCount] = ss;
      knownWifiPASS[knownWifiCount] = pw;
      ++knownWifiCount;
    }
  }

  // Mevcut surumde kaydedilmis tek agi yeni coklu ag listesine aktar.
  if (knownWifiCount == 0) {
    String oldSSID = preferences.getString("ssid", "");
    String oldPASS = preferences.getString("pass", "");
    if (oldSSID.length() > 0) {
      knownWifiSSID[0] = oldSSID;
      knownWifiPASS[0] = oldPASS;
      knownWifiCount = 1;
      persistKnownWiFi();
    }
  }
}

bool rememberKnownWiFi(const String &ssid, const String &pass) {
  if (ssid.length() == 0) return false;
  int found = -1;
  for (int i = 0; i < knownWifiCount; ++i) {
    if (knownWifiSSID[i] == ssid) { found = i; break; }
  }
  if (found >= 0) {
    for (int i = found; i > 0; --i) {
      knownWifiSSID[i] = knownWifiSSID[i - 1];
      knownWifiPASS[i] = knownWifiPASS[i - 1];
    }
  } else {
    if (knownWifiCount < MAX_KNOWN_WIFI) ++knownWifiCount;
    for (int i = knownWifiCount - 1; i > 0; --i) {
      knownWifiSSID[i] = knownWifiSSID[i - 1];
      knownWifiPASS[i] = knownWifiPASS[i - 1];
    }
  }
  knownWifiSSID[0] = ssid;
  knownWifiPASS[0] = pass;
  bool saved = persistKnownWiFi();
  // Eski tek-ag anahtarlari diger mevcut modullerle uyum icin tutulur.
  preferences.putString("ssid", ssid);
  preferences.putString("pass", pass);
  return saved && preferences.getString("ssid", "") == ssid &&
         preferences.getString("pass", "") == pass;
}

// Kayitli Wi-Fi aglarini arka planda dener. Bu fonksiyonlarda bekleme/delay yoktur.
void tryNextKnownWiFiAtBoot() {
  while (wifiBootKnownIndex < knownWifiCount) {
    int k = wifiBootKnownIndex++;
    bool nearby = false;
    for (int n = 0; n < wifiBootScanCount; ++n) {
      if (WiFi.SSID(n) == knownWifiSSID[k]) { nearby = true; break; }
    }
    if (!nearby) continue;

    WiFi.disconnect(false, false);
    WiFi.begin(knownWifiSSID[k].c_str(), knownWifiPASS[k].c_str());
    wifiBootConnectStarted = millis();
    wifiBootState = 2;
    return;
  }

  WiFi.scanDelete();
  wifiBootState = 0;
}

void updateKnownWiFiBootConnect() {
  if (wifiSetupPending && wifiBootState == 0) {
    wifiSetupPending = false;
    if (knownWifiCount <= 0) return;
    WiFi.mode(WIFI_STA);
    WiFi.scanDelete();
    WiFi.scanNetworks(true, true); // Asenkron tarama: ana dongu devam eder.
    wifiBootState = 1;
    return;
  }

  if (wifiBootState == 1) {
    int result = WiFi.scanComplete();
    if (result == WIFI_SCAN_RUNNING) return;
    if (result < 0) {
      WiFi.scanDelete();
      wifiBootState = 0;
      return;
    }
    wifiBootScanCount = result;
    wifiBootKnownIndex = 0;
    tryNextKnownWiFiAtBoot();
    return;
  }

  if (wifiBootState == 2) {
    if (WiFi.status() == WL_CONNECTED) {
      configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");
      WiFi.scanDelete();
      wifiBootState = 0;
      return;
    }
    // Bir ag 10 saniyede baglanmazsa diger kayitli ag denenir.
    if (millis() - wifiBootConnectStarted >= 10000UL) {
      WiFi.disconnect(false, false);
      wifiBootState = 1;
      tryNextKnownWiFiAtBoot();
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(HOME_BTN_PIN, INPUT_PULLUP);

  // Kalici hafiza en basta acilir (yon ve uyku tercihleri okunur)
  preferences.begin("caay_os", false);
  // Uygulama simgelerinin suruklenerek tasinmasi kapali; sabit varsayilan konumlar kullanilir.
  for (int i=0;i<24;i++) { appOffsetX[i]=0; appOffsetY[i]=0; }
  // LittleFS kalici dosya alani: begin(false) mevcut verileri asla otomatik bicimlendirmez.
  storageReady = LittleFS.begin(false);
  if (!storageReady) {
    Serial.println("LittleFS mount failed; trying one-time format and remount.");
    // Bozuk/ilk kullanimdaki dosya sistemi icin kurtarma. Format mevcut dosyalari silebilir.
    LittleFS.end();
    bool formatted = LittleFS.format();
    storageReady = formatted && LittleFS.begin(false);
  }
  Serial.printf("LittleFS: %s, total=%u, used=%u\n", storageReady ? "READY" : "FAILED",
                storageReady ? (unsigned)LittleFS.totalBytes() : 0,
                storageReady ? (unsigned)LittleFS.usedBytes() : 0);
  portraitMode = preferences.getBool("portrait", false);
  sleepEnabled = preferences.getBool("sleep", true);
  brightness = constrain(preferences.getInt("brightness", 200), 50, 255);
  phonePin = preferences.getString("phonepin", "");
  pinEnabled = preferences.getBool("pinen", false) && phonePin.length() == 4;

  lcd.init();
  setOrientation(false);            // acilis animasyonu her zaman yatay
  lcd.setBrightness(brightness);

  bool hasCal = false;
  for (int i = 0; i < 8; i++) if (calData[i] != 0) hasCal = true;
  if (hasCal) lcd.setTouchCalibrate(calData);

  randomSeed(esp_random());

  WiFi.mode(WIFI_STA);
  loadKnownWiFi();
  // Acilis animasyonunu geciktirmemek icin Wi-Fi taramasi acilis ekranindan
  // sonraya birakilir. Boylece ekran hazir olur olmaz animasyon baslar.
  wifiSetupPending = true;

  state = ST_SPLASH;
  splashPhase = 0;
  splashTimer = millis();
  lastActivity = millis();
  lcd.fillScreen(TFT_BLACK);
}

void loop() {
  bool homeDown = (digitalRead(HOME_BTN_PIN) == LOW);

  // ---- EKRAN KAPALI: manuel KAPAT secildiyse 2 saniye kesintisiz basili tut ----
  if (screenOff) {
    uint16_t sx = 0, sy = 0;
    bool wakeHeld = homeDown || lcd.getTouch(&sx, &sy);
    if (manualScreenLock) {
      if (wakeHeld) {
        if (!lockHoldActive) {
          lockHoldActive = true;
          lockHoldStart = millis();
        } else if (millis() - lockHoldStart >= 2000UL) {
          bool needPin = pinEnabled && (millis() - screenOffAt >= 2000UL);
          manualScreenLock = false;
          lockHoldActive = false;
          wakeScreen();
          while (digitalRead(HOME_BTN_PIN) == LOW || lcd.getTouch(&sx, &sy)) delay(10);
          wasTouched = false;
          if (needPin) { pinUnlocked = false; showPinScreen(0); }
          else if (state == ST_PIN) drawPinScreen();
          else if (state == ST_ANIM) drawAnimScreen();
          else if (state == ST_MENU) showMenu();
        }
      } else {
        lockHoldActive = false;
        lockHoldStart = 0;
      }
      delay(10);
    } else if (wakeHeld) {
      // Ekran karardiktan sonraki ilk 2 saniye icinde acilmazsa PIN iste.
      bool needPin = pinEnabled && (millis() - screenOffAt >= 2000UL);
      wakeScreen();
      unsigned long t0 = millis();
      while ((digitalRead(HOME_BTN_PIN) == LOW || lcd.getTouch(&sx, &sy)) && millis() - t0 < 1500) delay(10);
      wasTouched = false;
      if (needPin) { pinUnlocked = false; showPinScreen(0); }
      else if (state == ST_PIN) drawPinScreen();
      else if (state == ST_ANIM) drawAnimScreen();
      else if (state == ST_MENU) showMenu();
    } else {
      delay(30);
    }
    return;
  }

  if (homeDown) {
    if (lastAppliedBrightness != brightness) wakeScreen();
    else lastActivity = millis();
    if (state != ST_MENU && state != ST_PIN) {
      showMenu();
      delay(200);
    }
  }

  updateIdleBrightness();

  if (state == ST_SPLASH) {
    updateSplashAnimation();
    return;
  }

  // Wi-Fi taramasi/baglantisi arka planda ilerler. Dokunmatik her dongude okunmaya devam eder.
  if (state != ST_WIFI_LIST && state != ST_WIFI_KB) updateKnownWiFiBootConnect();

  if (state == ST_MENU && millis() - lastTimeUpdate > 60000) {
    drawTime();
    lastTimeUpdate = millis();
  }
  // Hava durumu yalnizca ilgili menu sayfasindayken ve aralikli olarak yenilenir.
  if (state == ST_MENU && homePage == 4 && WiFi.status() == WL_CONNECTED &&
      (!weatherValid || millis() - weatherUpdatedAt > 300000UL) &&
      (weatherLastAttempt == 0 || millis() - weatherLastAttempt > 30000UL)) {
    weatherLastAttempt = millis();
    if (fetchWeather()) showMenu();
    else { weatherValid = false; drawWeatherMenuWidget(); }
  }

  static unsigned long lastSeen = 0;
  static uint16_t lx = 0, ly = 0;

  uint16_t tx, ty;
  bool raw = lcd.getTouch(&tx, &ty);

  if (raw) {
    lastSeen = millis();
    lastActivity = lastSeen;
    // Kararma surerken dokunulursa ekran hemen normal parlakliga doner.
    if (lastAppliedBrightness != brightness) {
      lcd.setBrightness(brightness);
      lastAppliedBrightness = brightness;
    }

    // Yone gore dokunma cevirme (yatay / dikey ayri ayarlanir)
    bool portrait = isPortrait();
    bool flipX = portrait ? TOUCH_FLIP_X_P : TOUCH_FLIP_X;
    bool flipY = portrait ? TOUCH_FLIP_Y_P : TOUCH_FLIP_Y;
    lx = flipX ? (lcd.width()  - 1 - tx) : tx;
    ly = flipY ? (lcd.height() - 1 - ty) : ty;

    if (!wasTouched) {
      touchStartX = lx;
      touchStartY = ly;
      weatherHoldStart = (state == ST_MENU && homePage == 4 && inRect(lx,ly,15,85,lcd.width()-30,isPortrait()?190:126)) ? millis() : 0;
      weatherBlueShown = false;
    }
    if (weatherHoldStart && !weatherBlueShown && state == ST_MENU && millis()-weatherHoldStart >= 3500UL) {
      weatherBlueShown = true;
      drawBlueEasterEgg();
    }
  } else {
    weatherHoldStart = 0;
  }

  // Hareketsizlik suresi dolduysa ekran telefonlardaki gibi uykuya gecer.
  updateIdleBrightness();

  bool touching = raw || (millis() - lastSeen < 60);
  bool newPress = touching && !wasTouched;
  static bool menuSuppressSwipe = false;
  if (state == ST_MENU) {
    if (newPress) {
      appDragId = menuAppAt(lx,ly);
      appPressAt = appDragId >= 0 ? millis() : 0;
      menuSuppressSwipe = appDragId >= 0;
    }
    // Uygulama simgeleri artik tasinamaz. Kisa dokunus uygulamayi acar;
    // basili tutma veya surukleme simgenin konumunu degistirmez.
    if (appDragId >= 0 && !touching && wasTouched) {
      if (millis()-appPressAt < 500UL && abs((int)lx-(int)touchStartX) <= 50 &&
          abs((int)ly-(int)touchStartY) <= 50) {
        launchMenuApp(appDragId);
      } else {
        menuSuppressSwipe = false;
      }
      appDragId=-1;
      appPressAt=0;
    }
  }

  if (state == ST_MENU) {
    // Sayfalar arasi yatay kaydirma korunur; uygulama simgesi tasima kapali.
    if (!touching && wasTouched && !menuSuppressSwipe) {
      int swipeDelta = (int)lx - (int)touchStartX;
      if (swipeDelta < -50) {
        if (homePage < 4) { homePage++; showMenu(); }
      } else if (swipeDelta > 50) {
        if (homePage > 0) { homePage--; showMenu(); }
      }
      // Alt sayfa noktalarina dokunarak gecis de calismaya devam eder.
      int dotY = lcd.height() - 15;
      if (abs((int)ly - dotY) <= 14 && abs(swipeDelta) <= 50) {
        for (int p = 0; p < 5; ++p) {
          int dotX = lcd.width() / 2 - 40 + p * 20;
          if (abs((int)lx - dotX) <= 9) { homePage = p; showMenu(); break; }
        }
      }
    }

    if (false && newPress) {
      // Uygulama dokunuslari artik 0.5 sn basili tutma/serbest birakma
      // denetleyicisinden geciyor; eski tek tik blogu devre disi.
      // Ayarlar ve Techno AI dikey calisir; digerleri yatay acilir (goLandscape)
      if (homePage == 0) {
        if (inRect(lx, ly, 15, 15, 60, 60)) {
          goLandscape(); showMcModeSelect();
        }
        else if (inRect(lx, ly, 15, 85, 60, 60)) {
          goLandscape(); showCalculator();
        }
        else if (inRect(lx, ly, 15, 155, 60, 50)) {
          goLandscape(); showNotesApp();
        }
      }
      else if (homePage == 1) {
        if (inRect(lx, ly, 15, 15, 60, 60)) {
          showSettings();
        }
        else if (inRect(lx, ly, 90, 15, 60, 60)) {
          applyUserRotation(); showTetris();
        }
        else if (inRect(lx, ly, 15, 155, 60, 50)) {
          applyUserRotation(); showSnakeGame();
        }
        else if (inRect(lx, ly, 90, 155, 60, 50)) {
          goLandscape(); showStopwatchApp();
        }
      }
      else if (homePage == 2) {
        if (inRect(lx, ly, 15, 15, 60, 60)) {
          showTechnoAI();
        }
        else if (inRect(lx, ly, 90, 15, 60, 60)) {
          goLandscape(); showWiFiList();
        }
        else if (inRect(lx, ly, 165, 15, 60, 60)) {
          goLandscape(); showAmongUs();
        }
        else if (inRect(lx, ly, 165, 85, 60, 60)) {
          goLandscape(); showDino();
        }
      }
      else if (homePage == 3) {
        if (inRect(lx, ly, 15, 15, 60, 60)) {
          goLandscape(); showBottleFlip();
        }
        else if (inRect(lx, ly, 90, 15, 60, 60)) {
          paintReturnToGallery = false; goLandscape(); showPaint();
        }
        else if (inRect(lx, ly, 165, 15, 60, 60)) {
          goLandscape(); showDrinkNight();
        }
      }
      else if (homePage == 4) {
        if (inRect(lx, ly, 15, 15, 60, 60)) {
          goLandscape(); showSodaDefense();
        }
        // Hava durumu karti otomatik yenilenir; dokunusla yenileme kapatildi.
      }
    }
    menuSuppressSwipe = false;
  }
  else if (state == ST_PIN) {
    if (pinPurpose == 0 && !pinSwipeReady) {
      if (!touching && wasTouched && ((int)touchStartY - (int)ly > 35)) {
        pinSwipeReady = true;
        drawPinScreen();
      }
    } else if (newPress) {
      handlePinTouch(lx, ly);
    }
  }
  else if (state == ST_WIFI_LIST) {
    if (newPress) handleWiFiListTouch(lx, ly);
  }
  else if (state == ST_WIFI_KB) {
    if (newPress) handleWiFiKeyboardTouch(lx, ly);
  }
  else if (state == ST_MC_MODE) {
    if (newPress) {
      if (inRect(lx, ly, 40, 50, 240, 50)) startGame(true);
      else if (inRect(lx, ly, 40, 120, 240, 50)) startGame(false);
      else if (inRect(lx, ly, 10, 5, 55, 24)) showMenu();
    }
  }
  else if (state == ST_CALC) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) showMenu();
      else handleCalcTouch(lx, ly);
    }
  }
  else if (state == ST_NOTES) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) showMenu();
      else handleNotesTouch(lx, ly);
    }
  }
  else if (state == ST_TECHNO_AI) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        if (aiKbOpen) {            // klavye aciksa once klavyeyi kapat
          aiKbOpen = false;
          drawTechnoAIScreen();
        } else {
          homePage = 1;
          showMenu();
        }
      } else {
        handleTechnoAITouch(lx, ly);
      }
    }
  }
  else if (state == ST_SETTINGS) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        homePage = 1;
        showMenu();
      } else {
        handleSettingsTouch(lx, ly);
      }
    }
  }
  else if (state == ST_KIVI_GAME) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        state = ST_SETTINGS;
        drawSettingsScreen();
      } else if (kiviPeelProgress < 8) {
        kiviPeelProgress++;
        drawKiviPeelGame();
      } else {
        kiviPeelProgress = 0;
        drawKiviPeelGame();
      }
    }
  }
  else if (state == ST_TETRIS) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        homePage = 1;
        showMenu();
      } else {
        handleTetrisTouch(lx, ly);
      }
    }
    if (state == ST_TETRIS && millis() - lastTetrisDrop > 400) {
      lastTetrisDrop = millis();
      tetrisTick();
    }
  }
  else if (state == ST_ANIM) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        isPlayingAnim = false;
        homePage = 1;
        showMenu();
      } else {
        handleAnimTouch(lx, ly);
      }
    }
    if (isPlayingAnim && millis() - lastAnimFrameTime > 200) {
      lastAnimFrameTime = millis();
      currentAnimFrame = (currentAnimFrame + 1) % totalAnimFrames;
      loadAnimFrame(currentAnimFrame);
      drawAnimScreen();
    }
  }
  else if (state == ST_SNAKE) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        showMenu();
      } else {
        handleSnakeTouch(lx, ly);
      }
    }
    if (state == ST_SNAKE && millis() - lastSnakeTick > 300) {
      lastSnakeTick = millis();
      snakeTick();
    }
  }
  else if (state == ST_STOPWATCH) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        showMenu();
      } else {
        handleStopwatchTouch(lx, ly);
      }
    }
    if (stopwatchRunning && state == ST_STOPWATCH) {
      drawStopwatchScreen();
    }
  }
  else if (state == ST_AMONG) {
    amongLoop(touching, newPress, lx, ly);
  }
  else if (state == ST_DINO) {
    dinoLoop(touching, newPress, lx, ly);
  }
  else if (state == ST_BOTTLE) {
    if (newPress) handleBottleTouch(lx, ly);
    bottleTick();
  }
  else if (state == ST_PAINT) {
    handlePaintTouch(lx, ly, raw);
  }
  else if (state == ST_GALLERY) {
    if (!touching && wasTouched && abs((int)ly-(int)touchStartY)>25) {
      int rows=(lcd.height()-76)/58; if(rows<1)rows=1; int vis=rows*3;
      if ((int)ly < (int)touchStartY && (galleryScroll+1)*vis<galleryPathCount) galleryScroll++;
      else if ((int)ly > (int)touchStartY && galleryScroll>0) galleryScroll--;
      drawGalleryScreen();
    } else if (newPress) handleGalleryTouch(lx, ly);
  }
  else if (state == ST_FILES) {
    if (!touching && wasTouched && abs((int)ly-(int)touchStartY)>25) {
      if ((int)ly < (int)touchStartY) filesScroll+=4; else filesScroll=max(0,filesScroll-4);
      drawFilesScreen();
    } else if (newPress) handleFilesTouch(lx, ly);
  }
  else if (state == ST_BLUE) {
    // Mavi ekran yalnizca Easter egg'dir; dokunma birakilinca veya 8 sn sonra cik.
    if (!touching || millis() - blueScreenAt > 8000UL) { homePage = 2; showMenu(); }
  }
  else if (state == ST_PHOTO) {
    if (newPress) {
      if (inRect(lx, ly, 7, 4, 58, 25)) showGallery();
      else if (inRect(lx, ly, 252, 4, 60, 24)) {
        if (storageReady && galleryPhotoPath.length()) LittleFS.remove(galleryPhotoPath);
        galleryPhotoSlot = -1;
        galleryPhotoPath = "";
        showGallery();
      }
    }
  }
  else if (state == ST_DRINK_NIGHT) {
    if (newPress) handleDrinkNightTouch(lx, ly);
    drinkNightTick();
  }
  else if (state == ST_SODA_DEFENSE) {
    if (newPress) handleSodaDefenseTouch(lx, ly);
    sodaDefenseTick();
  }
  else if (state == ST_CRAFT) {
    if (newPress) {
      if (inRect(lx, ly, 10, 5, 55, 24)) {
        state = ST_PLAY;
        render();
      }
    }
  }
  else if (state == ST_DEAD) {
    if (newPress && millis() - deadTime > 700) showMenu();
  }
  else if (state == ST_PLAY) {
    if (touching) {
      if (newPress && inRect(lx, ly, 2, 2, 55, 16)) {
        showMenu();
        wasTouched = touching;
        delay(10);
        return;
      }
      else if (newPress && inRect(lx, ly, 60, 2, 45, 16)) {
        showCraftingMenu();
      }
      else if (ly >= UI_Y - 2) {
        int b = hitButton(lx, ly);
        if (b == BTN_LEFT || b == BTN_RIGHT) {
          int moveDelay = (cpuMhz < 130) ? 200 : 130;
          if (newPress || millis() - lastMove > moveDelay) {
            lastMove = millis();
            movePlayer(b == BTN_LEFT ? -1 : 1);
          }
        }
        else if (b == BTN_JUMP) {
          if (creative && newPress) {
            if (millis() - lastJumpTap < 350) {
              flying = !flying;
              jumpLeft = 0;
              fallCount = 0;
              lastJumpTap = 0;
              drawButtons();
              drawHud();
            } else {
              lastJumpTap = millis();
            }
          }
          if (creative && flying) {
            if (newPress || millis() - lastFly > 90) {
              lastFly = millis();
              flyMove(-1);
            }
          }
          else if (newPress && solid(px, py + 2) && jumpLeft == 0) {
            jumpLeft = 2;
          }
        }
        else if (b == BTN_DOWN) {
          if (creative && flying) {
            if (newPress || millis() - lastFly > 90) {
              lastFly = millis();
              flyMove(1);
            }
          }
        }
        else if (newPress && b == BTN_MODE) {
          mode = 1 - mode;
          drawButtons();
        }
      }
      else if (lx >= HB_X) {
        if (newPress) {
          int s = (int)((float)ly / (float)HB_H);
          if (s < 0) s = 0;
          if (s >= activeItemCount) s = activeItemCount - 1;
          if (activeItemCount > 0) {
            sel = s;
            drawHotbar();
          }
        }
      }
      else if (newPress) {
        worldTap(lx, ly);
      }
    }

    if (state == ST_PLAY) {
      int tickInterval = (cpuMhz < 130) ? 250 : 120;
      if (millis() - lastTick >= tickInterval) {
        lastTick = millis();
        physicsTick();
        updateFallingBlocks();
        updateMobs();
      }
      if (!creative && state == ST_PLAY && hp < 10 && millis() - lastRegen > 8000) {
        lastRegen = millis();
        hp++;
        drawHud();
      }
    }
  }

  wasTouched = touching;
  delay(10);
}

// ================= KIVI CIZIMLERI / SOYMA OYUNU =================
void drawKivi(int cx, int cy, int r) {
  // Enine kesilmis kivi dilimi: kahverengi kabuk, yesil meyve eti,
  // acik renkli merkez ve merkezin cevresinde siyah cekirdekler.
  const uint16_t peel = C565(105, 69, 39);
  const uint16_t flesh = C565(125, 190, 65);
  const uint16_t fleshLight = C565(165, 215, 95);
  const uint16_t core = C565(225, 232, 175);
  const uint16_t seed = C565(35, 43, 25);

  lcd.fillCircle(cx, cy, r, peel);
  if (r < 3) return;

  int innerR = max(1, r - max(1, r / 7));
  lcd.fillCircle(cx, cy, innerR, flesh);
  lcd.drawCircle(cx, cy, innerR, C565(85, 145, 45));

  int coreR = max(1, r / 5);
  lcd.fillCircle(cx, cy, coreR + max(1, r / 18), fleshLight);
  lcd.fillCircle(cx, cy, coreR, core);

  // Cekirdekler halka halinde yerlestirilir. Kucuk ikonlarda tasma olmaz.
  int seedCount = (r >= 9) ? 10 : ((r >= 5) ? 6 : 0);
  int orbitR = max(1, (r * 2) / 3);
  int seedR = max(1, r / 13);
  for (int i = 0; i < seedCount; ++i) {
    float angle = 6.2831853f * (float)i / (float)seedCount;
    int sx = cx + (int)(cosf(angle) * orbitR);
    int sy = cy + (int)(sinf(angle) * orbitR);
    lcd.fillCircle(sx, sy, seedR, seed);
  }
}

void drawKiviPeelGame() {
  state = ST_KIVI_GAME;
  int W = lcd.width(), H = lcd.height();
  uint16_t bg = C565(255, 239, 210);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, W, 32, C565(60, 60, 70));
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10); lcd.print("GERI");
  ctext("KIVI SOYMA", W / 2, 9, 1, TFT_YELLOW, C565(60, 60, 70));

  int cx = W / 2, cy = H / 2 + 2;
  int r = min(W, H) / 4;
  drawKivi(cx, cy, r);
  // Her dokunusta kabuk parcasi azalir; sekiz dokunusta soyma tamamlanir.
  for (int i = 0; i < kiviPeelProgress; i++) {
    float a = (float)i * 0.785398f;
    int px = cx + (int)(cosf(a) * (r + 2));
    int py = cy + (int)(sinf(a) * (r + 2));
    lcd.fillCircle(px, py, max(5, r / 3), bg);
  }
  lcd.setTextSize(1); lcd.setTextColor(C565(100, 65, 25), bg);
  lcd.setCursor(12, H - 30);
  if (kiviPeelProgress >= 8) lcd.print("Harika! Kivi soyuldu. Dokun ve yeniden basla.");
  else lcd.printf("Kiviyi soymak icin dokun: %u/8", kiviPeelProgress);
}

// ================= ACILIS ANIMASYONU =================
void updateSplashAnimation() {
  unsigned long passed = millis() - splashTimer;
 
  if (splashPhase == 0) {
    lcd.fillScreen(TFT_BLACK);
    // Acilis ekraninin cevresinde her acilista farkli konumlarda bol kivi
    // Orta kisimdaki logo alanini bos birakip kenarlara dagit.
    for (int i = 0; i < 24; i++) {
      int x, y;
      if (i < 8) {                 // ust ve alt kenarlar
        x = random(8, 312);
        y = (i < 4) ? random(8, 65) : random(174, 232);
      } else if (i < 16) {         // sol ve sag kenarlar
        x = (i < 12) ? random(5, 38) : random(282, 315);
        y = random(65, 175);
      } else {                     // kose cevresi, kucuk kiviler
        x = random(12, 308);
        y = (i % 2) ? random(12, 70) : random(170, 228);
      }
      int r = random(5, 13);
      drawKivi(x, y, r);
    }
    // Adım 1: Modern karelerin sırayla patlayarak gelmesi
    lcd.fillRoundRect(70, 95, 18, 18, 4, TFT_RED);
    splashTimer = millis();
    splashPhase = 1;
  }
  else if (splashPhase == 1 && passed > 200) {
    lcd.fillRoundRect(100, 95, 18, 18, 4, TFT_GREEN);
    splashTimer = millis();
    splashPhase = 2;
  }
  else if (splashPhase == 2 && passed > 200) {
    lcd.fillRoundRect(130, 95, 18, 18, 4, TFT_BLUE);
    splashTimer = millis();
    splashPhase = 3;
  }
  else if (splashPhase == 3 && passed > 200) {
    lcd.fillRoundRect(160, 95, 18, 18, 4, TFT_YELLOW);
    splashTimer = millis();
    splashPhase = 4;
  }
  else if (splashPhase == 4 && passed > 200) {
    lcd.fillRoundRect(190, 95, 18, 18, 4, TFT_MAGENTA);
    splashTimer = millis();
    splashPhase = 5;
  }
  else if (splashPhase == 5 && passed > 350) {
    // Adım 2: CAAY TECH logosu ve havalı çerçeve
    lcd.fillRoundRect(45, 76, 230, 68, 8, C565(20, 20, 30));
    lcd.drawRoundRect(45, 76, 230, 68, 8, TFT_CYAN);

    lcd.setTextSize(2);
    lcd.setTextColor(TFT_WHITE, C565(20, 20, 30));
    lcd.setCursor(55, 88);
    lcd.print("CAAY OS 0.9.3 KIVI");
    // KIVI yazisi surum yazisindan yaklasik 1.5 kat buyuk
    // (TFT bitmap fontunda tam 1.4 katsayisi olmadigi icin en yakin boyut kullanilir).
    lcd.setTextSize(3);
    lcd.setTextColor(C565(130, 210, 95), C565(20, 20, 30));
    lcd.setCursor(79, 112);
    lcd.print("KIVI");
   
    splashTimer = millis();
    splashPhase = 6;
  }
  else if (splashPhase == 6 && passed > 500) {
    // Adım 3: Yeni Alt Yazı - Sistem Bileşenleri Kontrolü
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_LIGHTGREY, C565(20, 20, 30));
    lcd.setCursor(70, 157);
    lcd.print("CAAY OS HAZIRLANIYOR...");
   
    splashTimer = millis();
    splashPhase = 7;
  }
  else if (splashPhase == 7 && passed > 600) {
    // Adim 4: Dokunmatik ve arayuz hazirligi
    lcd.setTextColor(TFT_GREEN, C565(20, 20, 30));
    lcd.setCursor(70, 171);
    lcd.print("Dokunmatik sistem hazir...");
   
    splashTimer = millis();
    splashPhase = 8;
  }
  else if (splashPhase == 8 && passed > 400) {
    // Adim 5: CAAY OS yukleme cubugu
    lcd.fillRoundRect(50, 194, 220, 12, 4, C565(35, 35, 45));
    lcd.drawRect(50, 194, 220, 12, TFT_DARKGREY);
   
    for (int i = 0; i <= 212; i += 12) {
      lcd.fillRoundRect(54, 196, i, 8, 2, TFT_CYAN);
      delay(20); // Yumuşak, akıcı dolum efekti
    }
   
    splashTimer = millis();
    splashPhase = 9;
  }
  else if (splashPhase == 9 && passed > 350) {
    // Animasyonun sonunda beklemeden PIN veya ana menuye gec.
    // Wi-Fi baglantisi menu acildiktan sonra arka plandaki loop adiminda denenir.
    if (pinEnabled && !pinUnlocked) showPinScreen(0);
    else showMenu();
  }
}

// Uygulama ikonlari sabit konumda; basili tutup tasima devre disi.
static int menuAppAt(int x, int y) {
  if (homePage < 0 || homePage > 4) return -1;
  const int px[18] = {
    15,15,15, 15,90,165,15,90, 15,90,165,165,
    15,90,165, 15,90,165
  };
  const int py[18] = {
    15,85,155, 15,15,15,155,155, 15,15,15,85,
    15,15,15, 15,15,15
  };
  const int first[5] = {0,3,8,12,15};
  const int last[5]  = {2,7,11,14,17};
  for (int id = first[homePage]; id <= last[homePage]; ++id) {
    // Kaldirilan uygulamalar: Animasyon (5), Galeri (16), Dosyalar (17).
    if (id == 5 || id == 16 || id == 17) continue;
    if (inRect(x, y, px[id], py[id], 60, 60)) return id;
  }
  return -1;
}
static void launchMenuApp(int id) {
  homePage = (id <= 2) ? 0 : (id <= 7) ? 1 : (id <= 11) ? 2 : (id <= 14) ? 3 : 4;
  switch(id){
    case 0: goLandscape(); showMcModeSelect(); break;
    case 1: goLandscape(); showCalculator(); break;
    case 2: goLandscape(); showNotesApp(); break;
    case 3: showSettings(); break;
    case 4: applyUserRotation(); showTetris(); break;
    case 6: applyUserRotation(); showSnakeGame(); break;
    case 7: goLandscape(); showStopwatchApp(); break;
    case 8: showTechnoAI(); break;
    case 9: goLandscape(); showWiFiList(); break;
    case 10: goLandscape(); showAmongUs(); break;
    case 11: goLandscape(); showDino(); break;
    case 12: goLandscape(); showBottleFlip(); break;
    case 13: paintReturnToGallery=false; goLandscape(); showPaint(); break;
    case 14: goLandscape(); showDrinkNight(); break;
    case 15: goLandscape(); showSodaDefense(); break;
  }
}

// ================= MENÜ =================
// Animasyon Studio, Galeri ve Dosyalar uygulamalari ana menuden kaldirildi.
// Uygulama logosu cizimi: kompakt, ekranda metinler logonun altinda.
void drawAppTile(int x, int y, uint16_t color, uint8_t kind, const char *name) {
  const int iconX = x + 4, iconY = y, iconW = 52, iconH = 44;
  int cx = iconX + 26, cy = iconY + 22;
  lcd.fillRoundRect(iconX, iconY, iconW, iconH, 7, color);
  lcd.drawRoundRect(iconX, iconY, iconW, iconH, 7, darkMode ? TFT_LIGHTGREY : TFT_DARKGREY);
  switch (kind) {
    case 0: lcd.fillRect(cx-9,cy-9,18,18,C565(90,170,75)); lcd.drawRect(cx-9,cy-9,18,18,TFT_WHITE); lcd.drawLine(cx-9,cy-2,cx+9,cy-2,C565(55,115,50)); break;
    case 1: lcd.fillRoundRect(cx-9,cy-12,18,24,3,TFT_DARKGREY); lcd.fillRect(cx-6,cy-8,12,5,TFT_CYAN); for(int a=0;a<2;a++) for(int b=0;b<2;b++) lcd.fillCircle(cx-4+b*8,cy+1+a*7,2,TFT_WHITE); break;
    case 2: lcd.fillRoundRect(cx-9,cy-11,18,22,2,TFT_WHITE); for(int a=-5;a<=5;a+=5) lcd.drawFastHLine(cx-6,cy+a,12,C565(80,130,210)); break;
    case 3: lcd.drawCircle(cx,cy,9,TFT_WHITE); lcd.drawCircle(cx,cy,4,TFT_WHITE); for(int a=0;a<8;a++){float q=a*0.785f; lcd.drawLine(cx+(int)(9*cosf(q)),cy+(int)(9*sinf(q)),cx+(int)(13*cosf(q)),cy+(int)(13*sinf(q)),TFT_WHITE);} break;
    case 4: lcd.fillRect(cx-9,cy-8,8,8,TFT_YELLOW); lcd.fillRect(cx-1,cy-8,8,8,TFT_YELLOW); lcd.fillRect(cx-1,cy,8,8,TFT_YELLOW); lcd.fillRect(cx-1,cy+8,8,8,TFT_YELLOW); break;
    case 5: lcd.fillTriangle(cx-8,cy-9,cx-8,cy+9,cx+9,cy,TFT_WHITE); break;
    case 6: lcd.drawLine(cx-10,cy+5,cx-3,cy+5,TFT_GREEN); lcd.drawLine(cx-3,cy+5,cx-3,cy-5,TFT_GREEN); lcd.drawLine(cx-3,cy-5,cx+7,cy-5,TFT_GREEN); lcd.fillCircle(cx+8,cy-5,3,TFT_YELLOW); break;
    case 7: lcd.drawCircle(cx,cy+1,9,TFT_WHITE); lcd.drawFastVLine(cx,cy-6,7,TFT_WHITE); lcd.drawFastHLine(cx,cy+1,6,TFT_WHITE); lcd.fillRect(cx-3,cy-12,6,3,TFT_WHITE); break;
    case 8: lcd.fillRoundRect(cx-10,cy-8,20,16,5,TFT_WHITE); lcd.fillCircle(cx-4,cy,2,color); lcd.fillCircle(cx+4,cy,2,color); lcd.drawFastVLine(cx,cy-13,5,TFT_WHITE); lcd.fillCircle(cx,cy-14,2,TFT_YELLOW); break;
    case 9: lcd.drawArc(cx,cy+7,13,13,220,320,TFT_WHITE); lcd.drawArc(cx,cy+7,8,8,220,320,TFT_WHITE); lcd.fillCircle(cx,cy+7,2,TFT_WHITE); break;
    case 10: lcd.fillRoundRect(cx-8,cy-11,16,22,6,C565(210,45,45)); lcd.fillRoundRect(cx-6,cy-5,13,7,3,TFT_CYAN); lcd.drawRoundRect(cx-6,cy-5,13,7,3,TFT_WHITE); break;
    case 11: lcd.fillRect(cx-8,cy-4,14,10,TFT_WHITE); lcd.fillRect(cx+3,cy-10,7,8,TFT_WHITE); lcd.fillRect(cx-5,cy+5,3,6,TFT_WHITE); lcd.fillRect(cx+3,cy+5,3,6,TFT_WHITE); break;
    case 12: lcd.fillRoundRect(cx-5,cy-10,10,21,3,TFT_CYAN); lcd.fillRect(cx-3,cy-13,6,4,TFT_WHITE); break;
    case 13: lcd.fillCircle(cx,cy,10,C565(235,190,120)); lcd.fillCircle(cx-4,cy-3,2,TFT_RED); lcd.fillCircle(cx+3,cy-5,2,TFT_BLUE); lcd.fillCircle(cx+5,cy+3,2,TFT_GREEN); break;
    case 14: lcd.fillRoundRect(cx-8,cy-9,14,17,3,TFT_WHITE); lcd.drawCircle(cx+7,cy-1,5,TFT_WHITE); lcd.drawFastHLine(cx-10,cy+9,20,TFT_WHITE); break;
    case 16: // Galeriye ozel fotograf kapagi
      lcd.fillRoundRect(cx-18,cy-13,36,26,4,C565(20,45,70));
      lcd.drawRoundRect(cx-18,cy-13,36,26,4,TFT_WHITE);
      lcd.fillCircle(cx+8,cy-6,4,TFT_YELLOW);
      lcd.fillTriangle(cx-15,cy+10,cx-3,cy-3,cx+5,cy+10,C565(55,170,115));
      lcd.fillTriangle(cx-5,cy+10,cx+7,cy-1,cx+17,cy+10,C565(65,125,195));
      lcd.fillRect(cx-15,cy+10,30,3,C565(30,95,80));
      break;
    case 17: // Dosya klasoru
      lcd.fillRoundRect(cx-15,cy-9,30,22,3,C565(225,175,55));
      lcd.fillRoundRect(cx-13,cy-13,14,7,2,C565(245,195,75));
      lcd.drawRoundRect(cx-15,cy-9,30,22,3,TFT_WHITE);
      break;
    default: lcd.fillRoundRect(cx-8,cy-12,16,24,4,C565(205,45,55)); lcd.drawRoundRect(cx-8,cy-12,16,24,4,TFT_WHITE); lcd.drawFastHLine(cx-5,cy-8,10,TFT_WHITE); lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,C565(205,45,55)); lcd.setCursor(cx-5,cy-3); lcd.print("GZ"); break;
  }
  lcd.setTextSize(1);
  uint16_t bg = darkMode ? C565(30,30,35) : C565(240,245,250);
  lcd.setTextColor(darkMode ? TFT_WHITE : TFT_BLACK, bg);
  int textW = (int)strlen(name) * 6;
  lcd.setCursor(x + (60 - textW) / 2, y + iconH + 3);
  lcd.print(name);
}

void showMenu() {
  state = ST_MENU;
  stopwatchRunning = false;
  applyUserRotation();

  bool port = isPortrait();
  int W = lcd.width(), H = lcd.height();
  uint16_t menuBg = darkMode ? C565(30, 30, 35) : C565(240, 245, 250);
  lcd.fillScreen(menuBg);

  lcd.setTextSize(4);
  lcd.setTextColor(darkMode ? C565(50,55,65) : C565(210,215,220), menuBg);
  lcd.setCursor(port ? 72 : 65, port ? 215 : 120);
  lcd.print("CAAY");

  // Klasik CAAY OS ana ekran duzeni: uygulamalar eski sayfa gruplarinda.
  if (homePage == 0) {
    drawAppTile(15, 15, C565(100,140,200), 0, "MINECRAFT");
    drawAppTile(15, 85, C565(220,140,80), 1, "HESAP MAK.");
    drawAppTile(15, 155, C565(140,100,180), 2, "NOTLAR");
  }
  else if (homePage == 1) {
    drawAppTile(15, 15, C565(120,120,130), 3, "AYARLAR");
    drawAppTile(90, 15, C565(80,180,100), 4, "TETRIS");
    drawAppTile(15, 155, C565(40,160,100), 6, "YILAN");
    drawAppTile(90, 155, C565(200,100,40), 7, "KRONOMETRE");
  }
  else if (homePage == 2) {
    drawAppTile(15, 15, C565(40,130,200), 8, "TEKNO YZ");
    drawAppTile(90, 15, WiFi.status() == WL_CONNECTED ? TFT_DARKGREEN : TFT_BLUE, 9, "WIFI");
    drawAppTile(165, 15, C565(197,17,17), 10, "AMONG US");
    drawAppTile(165, 85, C565(90,90,90), 11, "DINOZOR");
  }
  else if (homePage == 3) {
    drawAppTile(15, 15, C565(40,150,180), 12, "SISE CEVIR");
    drawAppTile(90, 15, C565(60,130,210), 13, "PAINT");
    drawAppTile(165, 15, C565(80,45,55), 14, "ICECEK GECE");
  }
  else if (homePage == 4) {
    drawAppTile(15, 15, C565(45,115,65), 15, "GAZOZ VS");
    drawWeatherMenuWidget();
  }

  // Sayfa noktalarina dokunarak sayfa degistirilir; kaydirma yoktur.
  for (int i = 0; i < 5; i++) {
    lcd.fillCircle(W / 2 - 40 + i * 20, H - 15, 4,
                   homePage == i ? TFT_WHITE : TFT_DARKGREY);
  }
  drawTime();
}

// Basit JSON alan okuyucu; ArduinoJson gibi ek kutuphane gerektirmez.
String weatherJsonValue(const String &json, const char *key) {
  String token = String("\"") + key + "\"";
  int p = json.indexOf(token);
  if (p < 0) return "";
  p = json.indexOf(':', p + token.length());
  if (p < 0) return "";
  p++;
  while (p < (int)json.length() && (json[p] == ' ' || json[p] == '\n' || json[p] == '\r')) p++;
  if (p >= (int)json.length()) return "";
  if (json[p] == '\"') {
    int e = json.indexOf('\"', p + 1);
    if (e < 0) return "";
    return json.substring(p + 1, e);
  }
  int e = p;
  while (e < (int)json.length() && json[e] != ',' && json[e] != '}' && json[e] != '\n') e++;
  String v = json.substring(p, e);
  v.trim();
  return v;
}

float weatherJsonNumber(const String &json, const char *key, float fallback) {
  String v = weatherJsonValue(json, key);
  if (!v.length() || v == "null") return fallback;
  return v.toFloat();
}

const char* weatherDescription(int code) {
  if (code == 0) return "Acik";
  if (code == 1 || code == 2) return "Az bulutlu";
  if (code == 3) return "Bulutlu";
  if (code == 45 || code == 48) return "Sisli";
  if (code >= 51 && code <= 57) return "Ciseleme";
  if (code >= 61 && code <= 67) return "Yagmurlu";
  if (code >= 71 && code <= 77) return "Karli";
  if (code >= 80 && code <= 82) return "Sag anak";
  if (code >= 85 && code <= 86) return "Kar yagisi";
  if (code >= 95) return "Gok gurultulu";
  return "Degisken";
}

bool fetchWeather() {
  if (WiFi.status() != WL_CONNECTED) return false;
  WiFiClientSecure client;
  client.setInsecure(); // ESP32'de API anahtarsiz HTTPS erisimi
  HTTPClient http;
  http.setTimeout(6000);

  // GPS bulunmadigi icin internet IP adresinden yaklasik sehir/koordinat belirle.
  // Ilk servis basarisizsa ikinci IP-konum servisini dene; sabit sehir kullanma.
  if (!weatherLocationValid) {
    bool located = false;
    if (http.begin(client, "https://ipwho.is/")) {
      int rc = http.GET();
      if (rc == HTTP_CODE_OK) {
        String geo = http.getString();
        String success = weatherJsonValue(geo, "success");
        String city = weatherJsonValue(geo, "city");
        float lat = weatherJsonNumber(geo, "latitude", 999.0f);
        float lon = weatherJsonNumber(geo, "longitude", 999.0f);
        if ((success == "true" || city.length()) && city.length() && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180) {
          weatherCity = city; weatherLat = lat; weatherLon = lon;
          weatherLocationValid = true; located = true;
        }
      }
      http.end();
    }
    if (!located && http.begin(client, "https://ipapi.co/json/")) {
      int rc = http.GET();
      if (rc == HTTP_CODE_OK) {
        String geo = http.getString();
        String city = weatherJsonValue(geo, "city");
        float lat = weatherJsonNumber(geo, "latitude", 999.0f);
        float lon = weatherJsonNumber(geo, "longitude", 999.0f);
        if (city.length() && lat >= -90 && lat <= 90 && lon >= -180 && lon <= 180) {
          weatherCity = city; weatherLat = lat; weatherLon = lon;
          weatherLocationValid = true; located = true;
        }
      }
      http.end();
    }
    if (!located) return false;
  }

  String url = String("https://api.open-meteo.com/v1/forecast?latitude=") + String(weatherLat, 4) +
    "&longitude=" + String(weatherLon, 4) +
    "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m&timezone=auto";
  if (!http.begin(client, url)) return false;
  int code = http.GET();
  if (code != HTTP_CODE_OK) { http.end(); return false; }
  String body = http.getString();
  http.end();
  int currentPos = body.indexOf("\"current\"");
  if (currentPos < 0) return false;
  String current = body.substring(currentPos);
  weatherTemp = weatherJsonNumber(current, "temperature_2m", 0);
  weatherFeels = weatherJsonNumber(current, "apparent_temperature", weatherTemp);
  weatherHumidity = (int)weatherJsonNumber(current, "relative_humidity_2m", 0);
  weatherWind = weatherJsonNumber(current, "wind_speed_10m", 0);
  weatherCode = (int)weatherJsonNumber(current, "weather_code", -1);
  if (weatherCode < 0) return false;
  weatherValid = true;
  weatherUpdatedAt = millis();
  return true;
}

void drawWeatherMenuWidget() {
  bool port = isPortrait();
  int x = 15, y = 85, w = lcd.width() - 30, h = port ? 190 : 126;
  uint16_t panel = darkMode ? C565(35,48,62) : C565(218,232,242);
  uint16_t fg = darkMode ? TFT_WHITE : C565(20,35,50);
  lcd.fillRoundRect(x, y, w, h, 9, panel);
  lcd.drawRoundRect(x, y, w, h, 9, C565(80,155,205));
  lcd.setTextSize(1); lcd.setTextColor(fg, panel);
  lcd.setCursor(x + 12, y + 10); lcd.print("HAVA DURUMU");
  if (WiFi.status() != WL_CONNECTED || !weatherValid) {
    lcd.setTextColor(TFT_ORANGE, panel);
    lcd.setCursor(x + 12, y + 32);
    if (WiFi.status() != WL_CONNECTED) lcd.print("INTERNET YOK");
    else if (!weatherLocationValid) lcd.print("KONUM BULUNAMADI");
    else lcd.print("HAVA VERISI YOK");
    lcd.setTextColor(fg, panel);
    lcd.setCursor(x + 12, y + 54); lcd.print("PARLAKLIK AYARI");
    lcd.setCursor(x + 12, y + 76); lcd.printf("Seviye: %d / 255", brightness);
    int bx = x + 12, by = y + (port ? 112 : 96), bw = w - 24;
    lcd.fillRoundRect(bx, by, bw, 14, 5, C565(75,85,100));
    lcd.fillRoundRect(bx, by, map(brightness,50,255,0,bw), 14, 5, TFT_CYAN);
    lcd.drawRoundRect(bx, by, bw, 14, 5, TFT_WHITE);
    lcd.setTextColor(fg, panel);
    lcd.setCursor(x + 12, by + 22); lcd.print("Ayarlar > Ekran bolumunden degistir");
    return;
  }
  if (!weatherValid) {
    lcd.setTextColor(TFT_CYAN, panel);
    lcd.setCursor(x + 12, y + 40); lcd.print("INTERNETTEN VERI ALINIYOR...");
    lcd.setTextColor(fg, panel);
    lcd.setCursor(x + 12, y + 62); lcd.print("Otomatik guncelleme: 5 dk");
    return;
  }
  lcd.setTextColor(fg, panel);
  lcd.setCursor(x + 12, y + 30); lcd.printf("%s", weatherCity.c_str());
  lcd.setTextSize(3); lcd.setTextColor(TFT_ORANGE, panel);
  lcd.setCursor(x + 12, y + 48); lcd.printf("%.1f C", weatherTemp);
  lcd.setTextSize(1); lcd.setTextColor(fg, panel);
  lcd.setCursor(x + 12, y + (port ? 102 : 91)); lcd.print(weatherDescription(weatherCode));
  if (port) {
    lcd.setCursor(x + 12, y + 124); lcd.printf("Hissedilen: %.1f C", weatherFeels);
    lcd.setCursor(x + 12, y + 143); lcd.printf("Nem: %d%%   Ruzgar: %.0f km/s", weatherHumidity, weatherWind);
    lcd.setTextColor(TFT_CYAN, panel); lcd.setCursor(x + 12, y + 166); lcd.print("Otomatik guncelleme: 5 dk");
  } else {
    lcd.setCursor(x + 125, y + 52); lcd.printf("Nem %d%%", weatherHumidity);
    lcd.setCursor(x + 125, y + 69); lcd.printf("Ruzgar %.0f km/sa", weatherWind);
    lcd.setCursor(x + 125, y + 91); lcd.printf("Hissedilen %.1f C", weatherFeels);
    lcd.setTextColor(TFT_CYAN, panel); lcd.setCursor(x + 12, y + 110); lcd.print("Oto yenileme: 5 dk");
  }
}

void handleWeatherWidgetTouch(int x, int y) {
  // Hava durumu karti dokunusla degistirilemez. 3.5 sn basili tutma
  // easter egg'i loop() icinde algilanir.
  (void)x; (void)y;
}

void drawTime() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5)) {
      char timeStr[20];
      strftime(timeStr, sizeof(timeStr), "%H:%M", &timeinfo);
      char dateStr[20];
      strftime(dateStr, sizeof(dateStr), "%d/%m/%Y", &timeinfo);

      uint16_t bgCol = darkMode ? C565(30, 30, 35) : C565(240, 245, 250);

      // yatayda sag ustte, dikeyde altta (noktalarin ustunde)
      bool port = isPortrait();
      int rx = port ? 70 : 215;
      int ry = port ? (lcd.height() - 50) : 5;
      lcd.fillRect(rx, ry, 100, 25, bgCol);

      uint16_t txtCol = TFT_BLACK;

      lcd.setTextSize(1);
      lcd.setTextColor(txtCol, bgCol);
      lcd.setCursor(rx + 5, ry + 1);
      lcd.print(timeStr);

      lcd.setCursor(rx + 5, ry + 11);
      lcd.print(dateStr);
    } else {
      uint16_t bgCol = darkMode ? C565(30, 30, 35) : C565(240, 245, 250);
      bool port = isPortrait();
      int rx = port ? 70 : 215;
      int ry = port ? (lcd.height() - 50) : 5;
      lcd.fillRect(rx, ry, 100, 25, bgCol);
      lcd.setTextSize(1); lcd.setTextColor(TFT_DARKGREY, bgCol);
      lcd.setCursor(rx + 5, ry + 5); lcd.print("SAAT BEKLENIYOR");
    }
}

// ================= WIFI LISTESI =================
void showWiFiList() {
  state = ST_WIFI_LIST;
  lcd.fillScreen(C565(20, 20, 25));
 
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("AGLAR TARANIYOR...", 160, 8, 1, TFT_YELLOW, C565(60, 60, 70));

  lcd.fillRoundRect(255, 4, 58, 24, 4, TFT_DARKGREEN);
  lcd.drawRoundRect(255, 4, 58, 24, 4, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  lcd.setCursor(264, 10); lcd.print("YENILE");
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  numNetworks = WiFi.scanNetworks(false, true);
 
  lcd.fillRect(60, 0, 190, 32, C565(60, 60, 70));
  ctext("MEVCUT AGLAR", 155, 8, 1, TFT_CYAN, C565(60, 60, 70));

  if (numNetworks <= 0) {
    lcd.setTextColor(TFT_RED, C565(20, 20, 25));
    lcd.setCursor(20, 60);
    lcd.print("Hicbir ag bulunamadi.");
  } else {
    int displayCount = numNetworks > 6 ? 6 : numNetworks;
    for (int i = 0; i < displayCount; i++) {
      ssidList[i] = WiFi.SSID(i);
      int by = 40 + (i * 32);
     
      lcd.fillRoundRect(10, by, 300, 28, 4, C565(40, 40, 50));
      lcd.drawRoundRect(10, by, 300, 28, 4, TFT_WHITE);
     
      lcd.setTextSize(1);
      lcd.setTextColor(TFT_WHITE, C565(40, 40, 50));
      lcd.setCursor(20, by + 10);
      lcd.print(ssidList[i]);
     
      lcd.setCursor(260, by + 10);
      lcd.print(WiFi.RSSI(i));
      lcd.print("dB");
    }
  }
  // SSID'ler ssidList dizisine kopyalandi; tarama tamponunu serbest birak.
  WiFi.scanDelete();
}

void handleWiFiListTouch(int x, int y) {
  if (inRect(x, y, 255, 4, 58, 24)) {
    showWiFiList();
    return;
  }
  if (inRect(x, y, 10, 4, 55, 24)) {
    homePage = 1;
    showMenu();
    return;
  }
 
  int displayCount = numNetworks > 6 ? 6 : numNetworks;
  for (int i = 0; i < displayCount; i++) {
    int by = 40 + (i * 32);
    if (inRect(x, y, 10, by, 300, 28)) {
      selectedSSID = ssidList[i];
      strcpy(kbBuffer, "");
      showWiFiKeyboard();
      return;
    }
  }
}

// ================= WIFI KLAVYE =================
void showWiFiKeyboard() {
  state = ST_WIFI_KB;
  wifiConnecting = false;
  drawWiFiKeyboardScreen();
}

void drawWiFiKeyboardScreen() {
  lcd.fillScreen(C565(35, 35, 45));

  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, C565(60, 60, 70));
  lcd.setCursor(80, 10);
  lcd.print("Ag: " + selectedSSID);
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.fillRoundRect(10, 38, 300, 28, 4, C565(20, 20, 25));
  lcd.drawRoundRect(10, 38, 300, 28, 4, TFT_LIGHTGREY);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, C565(20, 20, 25));
  lcd.setCursor(18, 46);
  if (strlen(kbBuffer) == 0) lcd.print("Sifreyi giriniz...");
  else lcd.print(kbBuffer);

  if (wifiConnecting) return;

  const char* row0[10] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
  const char* row1[10] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
  const char* row2[9]  = {"a", "s", "d", "f", "g", "h", "j", "k", "l"};
  const char* row3[9]  = {"z", "x", "c", "v", "b", "n", "m", ".", ","};

  int startY = 75;
  int btnH = 26;
  int gap = 3;

  for (int c = 0; c < 10; c++) drawKey(10 + c * (27 + gap), startY, 27, btnH, row0[c]);
  for (int c = 0; c < 10; c++) drawKey(10 + c * (27 + gap), startY + btnH + gap, 27, btnH, row1[c]);
  for (int c = 0; c < 9; c++) drawKey(10 + c * (31 + gap), startY + (btnH + gap) * 2, 31, btnH, row2[c]);
  for (int c = 0; c < 9; c++) drawKey(10 + c * (31 + gap), startY + (btnH + gap) * 3, 31, btnH, row3[c]);

  int bottomY = startY + (btnH + gap) * 4;
 
  lcd.fillRoundRect(10, bottomY, 50, 26, 4, capsLock ? TFT_DARKGREEN : C565(90, 90, 100));
  lcd.drawRoundRect(10, bottomY, 50, 26, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, capsLock ? TFT_DARKGREEN : C565(90, 90, 100));
  lcd.setCursor(20, bottomY + 9);
  lcd.print("BUYUK");

  lcd.fillRoundRect(65, bottomY, 80, 26, 4, C565(80, 80, 90));
  lcd.drawRoundRect(65, bottomY, 80, 26, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, C565(80, 80, 90));
  lcd.setCursor(85, bottomY + 9);
  lcd.print("BOSLUK");

  lcd.fillRoundRect(150, bottomY, 60, 26, 4, TFT_NAVY);
  lcd.drawRoundRect(150, bottomY, 60, 26, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(168, bottomY + 9);
  lcd.print("SIL");

  lcd.fillRoundRect(215, bottomY, 95, 26, 4, TFT_DARKGREEN);
  lcd.drawRoundRect(215, bottomY, 95, 26, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  lcd.setCursor(240, bottomY + 9);
  lcd.print("BAGLAN");
}

void drawKey(int x, int y, int w, int h, const char* keyStr) {
  lcd.fillRoundRect(x, y, w, h, 4, C565(70, 70, 80));
  lcd.drawRoundRect(x, y, w, h, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, C565(70, 70, 80));
 
  char displayChar[2];
  strcpy(displayChar, keyStr);
  if (capsLock && displayChar[0] >= 'a' && displayChar[0] <= 'z') {
    displayChar[0] = toupper(displayChar[0]);
  }
  lcd.setCursor(x + (w/2) - 3, y + 8);
  lcd.print(displayChar);
}

void handleWiFiKeyboardTouch(int x, int y) {
  if (wifiConnecting) return;

  const char* row0[10] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
  const char* row1[10] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
  const char* row2[9]  = {"a", "s", "d", "f", "g", "h", "j", "k", "l"};
  const char* row3[9]  = {"z", "x", "c", "v", "b", "n", "m", ".", ","};

  int startY = 75;
  int btnH = 26;
  int gap = 3;

  for (int c = 0; c < 10; c++) if (inRect(x, y, 10 + c * (27 + gap), startY, 27, btnH)) { appendChar(row0[c]); return; }
  for (int c = 0; c < 10; c++) if (inRect(x, y, 10 + c * (27 + gap), startY + btnH + gap, 27, btnH)) { appendChar(row1[c]); return; }
  for (int c = 0; c < 9; c++) if (inRect(x, y, 10 + c * (31 + gap), startY + (btnH + gap) * 2, 31, btnH)) { appendChar(row2[c]); return; }
  for (int c = 0; c < 9; c++) if (inRect(x, y, 10 + c * (31 + gap), startY + (btnH + gap) * 3, 31, btnH)) { appendChar(row3[c]); return; }

  int bottomY = startY + (btnH + gap) * 4;

  if (inRect(x, y, 10, 4, 55, 24)) {
    showWiFiList();
  }
  else if (inRect(x, y, 10, bottomY, 50, 26)) {
    capsLock = !capsLock;
    drawWiFiKeyboardScreen();
  }
  else if (inRect(x, y, 65, bottomY, 80, 26)) {
    appendChar(" ");
  }
  else if (inRect(x, y, 150, bottomY, 60, 26)) {
    int len = strlen(kbBuffer);
    if (len > 0) { kbBuffer[len - 1] = '\0'; drawWiFiKeyboardScreen(); }
  }
  else if (inRect(x, y, 215, bottomY, 95, 26)) {
    wifiConnecting = true;
    lcd.fillRect(10, 75, 300, 150, C565(35, 35, 45));
   
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_YELLOW, C565(35, 35, 45));
    lcd.setCursor(60, 120);
    lcd.print("Baglanti kuruluyor...");
   
    WiFi.disconnect();
    WiFi.begin(selectedSSID.c_str(), kbBuffer);
   
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
      delay(500);
      attempts++;
    }

    lcd.fillRect(10, 110, 300, 40, C565(35, 35, 45));
    if (WiFi.status() == WL_CONNECTED) {
      bool wifiSaved = rememberKnownWiFi(selectedSSID, String(kbBuffer));
      wifiSetupPending = false;

      configTime(gmtOffset_sec, daylightOffset_sec, "pool.ntp.org", "time.nist.gov");

      lcd.setTextColor(wifiSaved ? TFT_GREEN : TFT_YELLOW, C565(35, 35, 45));
      lcd.setCursor(35, 120);
      lcd.print(wifiSaved ? "BAGLANDI / KAYDEDILDI" : "BAGLANDI, KAYIT HATASI");
      delay(2000);
      homePage = 1;
      showMenu();
    } else {
      lcd.setTextColor(TFT_RED, C565(35, 35, 45));
      lcd.setCursor(40, 120);
      lcd.print("Baglanti hatasi!");
      WiFi.disconnect();
      delay(2000);
      showWiFiKeyboard();
    }
  }
}

void appendChar(const char* c) {
  if (strlen(kbBuffer) < 60) {
    char ch[2];
    strcpy(ch, c);
    if (capsLock && ch[0] >= 'a' && ch[0] <= 'z') ch[0] = toupper(ch[0]);
    strcat(kbBuffer, ch);
    drawWiFiKeyboardScreen();
  }
}

// ================= TECHNO AI =================
// ================= TECHNO AI (YEREL KOMUT MOTORU + TAM KLAVYE) =================

const char* const AI_ROWS[4] = {"1234567890", "qwertyuiop", "asdfghjkl", "zxcvbnm.,?"};

// ---- Yerlesim hesaplari (yatay ve dikey icin) ----
void aiLayCalc() {
  aiL.W = lcd.width();
  aiL.H = lcd.height();
  bool p = aiL.W < aiL.H;
  aiL.qx = 10; aiL.qy = 38; aiL.qw = aiL.W - 20; aiL.qh = 26;      // soru kutusu
  aiL.rx = 10; aiL.ry = 70; aiL.rw = aiL.W - 20; aiL.rh = p ? 190 : 116;  // cevap kutusu
  aiL.bh = p ? 44 : 38;
  aiL.by = aiL.H - aiL.bh - 8;                                      // alt butonlar
  aiL.cols = (aiL.rw - 12) / 6;
  aiL.rows = (aiL.rh - 6) / 10;
}

void aiKbCalc() {
  bool p = lcd.width() < lcd.height();
  aiK.gap = 3;
  aiK.x0 = p ? 5 : 10;
  aiK.kw = (lcd.width() - 2 * aiK.x0 - 9 * aiK.gap) / 10;
  aiK.kh = p ? 35 : 26;
  aiK.y0 = p ? 124 : 76;
}

// ---- Cevabi satirlara bol (kelime kelime) ----
void aiWrap(int cols) {
  aiLineCount = 0;
  int n = strlen(aiAnswer);
  int i = 0;
  while (i < n && aiLineCount < 120) {
    int start = i;
    int j = i;
    int lastSpace = -1;
    while (j < n && (j - i) < cols && aiAnswer[j] != '\n') {
      if (aiAnswer[j] == ' ') lastSpace = j;
      j++;
    }
    int end;
    if (j >= n || aiAnswer[j] == '\n') {
      end = j;
      i = (j < n) ? j + 1 : j;
    } else if (aiAnswer[j] == ' ') {
      end = j;
      i = j + 1;
    } else if (lastSpace > start) {
      end = lastSpace;
      i = lastSpace + 1;
    } else {
      end = j;
      i = j;
    }
    aiLineStart[aiLineCount] = start;
    aiLineLen[aiLineCount] = end - start;
    aiLineCount++;
  }
}

// ---- Gemini JSON cevabini ASCII metne cevir ----
void aiPut(char* out, int &o, int outMax, char c) {
  if (c == '*' || c == '`' || c == '#' || c == '\r') return;       // markdown artiklari
  if ((unsigned char)c < 32 && c != '\n') return;
  if (o < outMax - 1) out[o++] = c;
}

void aiPutCP(char* out, int &o, int outMax, uint32_t cp) {
  char c = 0;
  if (cp < 0x80) c = (char)cp;
  else {
    switch (cp) {
      case 0xE7: c = 'c'; break;  case 0xC7: c = 'C'; break;   // c cedilla
      case 0x11F: c = 'g'; break; case 0x11E: c = 'G'; break;  // g breve
      case 0x131: c = 'i'; break; case 0x130: c = 'I'; break;  // dotless i / dotted I
      case 0xF6: c = 'o'; break;  case 0xD6: c = 'O'; break;   // o umlaut
      case 0x15F: c = 's'; break; case 0x15E: c = 'S'; break;  // s cedilla
      case 0xFC: c = 'u'; break;  case 0xDC: c = 'U'; break;   // u umlaut
      case 0xE2: c = 'a'; break;  case 0xC2: c = 'A'; break;
      case 0xEE: c = 'i'; break;  case 0xFB: c = 'u'; break;
      case 0x2018: case 0x2019: c = '\''; break;
      case 0x201C: case 0x201D: c = '"'; break;
      case 0x2013: case 0x2014: c = '-'; break;
      case 0x2022: c = '-'; break;
      default: c = 0; break;       // emoji ve bilinmeyenler atlanir
    }
  }
  if (c) aiPut(out, o, outMax, c);
}

bool aiExtractField(const char* json, const char* key, char* out, int outMax) {
  out[0] = 0;
  char pat[24];
  snprintf(pat, sizeof(pat), "\"%s\"", key);
  const char* p = strstr(json, pat);
  if (!p) return false;
  p += strlen(pat);
  while (*p == ' ' || *p == ':' || *p == '\n' || *p == '\r' || *p == '\t') p++;
  if (*p != '"') return false;
  p++;

  int o = 0;
  while (*p && *p != '"') {
    uint8_t b = (uint8_t)*p;
    if (b == '\\') {
      p++;
      if (!*p) break;
      char e = *p;
      if (e == 'n') aiPut(out, o, outMax, '\n');
      else if (e == 't') aiPut(out, o, outMax, ' ');
      else if (e == 'u') {
        if (!p[1] || !p[2] || !p[3] || !p[4]) break;
        char hex[5] = {p[1], p[2], p[3], p[4], 0};
        uint32_t cp = (uint32_t)strtoul(hex, NULL, 16);
        p += 4;
        if (cp >= 0xD800 && cp <= 0xDBFF) {          // emoji (vekil cift): ikisini de atla
          if (p[1] == '\\' && p[2] == 'u') p += 6;
        } else {
          aiPutCP(out, o, outMax, cp);
        }
      }
      else if (e != 'r') aiPut(out, o, outMax, e);   // \" \\ \/
      p++;
    }
    else if (b < 0x80) {
      aiPut(out, o, outMax, (char)b);
      p++;
    }
    else {                                           // UTF-8 cok baytli karakter
      int len = (b >= 0xF0) ? 4 : (b >= 0xE0) ? 3 : 2;
      uint32_t cp = (len == 2) ? (b & 0x1F) : (len == 3) ? (b & 0x0F) : (b & 0x07);
      int k = 1;
      for (; k < len && p[k]; k++) cp = (cp << 6) | (p[k] & 0x3F);
      aiPutCP(out, o, outMax, cp);
      p += k;
    }
  }
  while (o > 0 && (out[o - 1] == '\n' || out[o - 1] == ' ')) o--;
  out[o] = 0;
  return o > 0;
}

// ---- Yerel hazir cevaplar ve cihaz komutlari (API / Wi-Fi gerekmez) ----
// Desteklenen komutlar: selamlama, saat/tarih, Wi-Fi durumu,
// parlaklik, tema, ekran yonu ve uygulama acma.
// 10 konu x 10 cevap = 100 farkli yerel sohbet mesaji
const char* aiPickReply(const char* const replies[], size_t count) {
  size_t index = (size_t)(esp_random() % count);
  strncpy(aiAnswer, replies[index], sizeof(aiAnswer) - 1);
  aiAnswer[sizeof(aiAnswer) - 1] = 0;
  return aiAnswer;
}

bool aiProcessCommand(const char* question) {
  String q = String(question);
  q.trim();
  q.toLowerCase();

  // 1) Selamlasma: 10 farkli cevap
  static const char* const helloReplies[] = {
    "Merhaba! Tekno YZ hizmetinde. Bugun ne yapmak istersin?",
    "Selam! CAAY OS icinde sana yardim etmeye hazirim.",
    "Hey! Komutlarini bekliyorum. Ne yapalim?",
    "Merhabalar! Bir uygulama acabilir veya cihaz ayarlarini degistirebilirim.",
    "Selam, tekrar hos geldin! Sana nasil yardimci olayim?",
    "Gunaydin! Umarim guzel bir gun geciriyorsundur.",
    "Iyi aksamlar! Tekno YZ burada, komutunu yazabilirsin.",
    "Sistem hazir! Merhaba, hangi islemi yapalim?",
    "Hos geldin! Yardim yazarak yapabildigim islemleri gorebilirsin.",
    "Merhaba! Bugun CAAY OS ile neler yapacagiz?"
  };
  if (q == "merhaba" || q == "selam" || q == "hey" || q == "sa" || q == "slm" ||
      q.indexOf("gunaydin") >= 0 || q.indexOf("iyi aksamlar") >= 0 || q.indexOf("iyi gunler") >= 0) {
    aiPickReply(helloReplies, 10); return false;
  }

  // 2) Tesekkur: 10 farkli cevap
  static const char* const thanksReplies[] = {
    "Rica ederim! Baska bir konuda da yardim edebilirim.",
    "Ne demek, gorevim yardimci olmak!",
    "Her zaman! Yeni komutunu yazabilirsin.",
    "Yardimci olabildiysem ne mutlu bana.",
    "Rica ederim. CAAY OS seninle daha kullanisli!",
    "Sorun degil, baska ne yapalim?",
    "Memnuniyetle! Ihtiyacin olursa buradayim.",
    "Tesekkurunu aldim! Siradaki gorev nedir?",
    "Bir sey degil! Komutlarini bekliyorum.",
    "Ben tesekkur ederim. Iyi kullanimlar!"
  };
  if (q.indexOf("tesekkur") >= 0 || q.indexOf("sagol") >= 0 || q.indexOf("eyvallah") >= 0 || q.indexOf("thanks") >= 0) {
    aiPickReply(thanksReplies, 10); return false;
  }

  // 3) Nasilsin: 10 farkli cevap
  static const char* const howReplies[] = {
    "Iyiyim, tesekkur ederim! Sistemlerim hazir. Sen nasilsin?",
    "Gayet iyiyim; komutlari hizla yerine getirmeye hazirim.",
    "Calisiyorum ve yardima hazirim! Sende durumlar nasil?",
    "Enerjim yerinde. Bugun hangi uygulamayi acalim?",
    "Her sey yolunda gorunuyor. Sana nasil yardim edeyim?",
    "Ben bir yazilim asistanıyim; su an calismaya hazirim!",
    "Iyiyim! Biraz sohbet mi edelim, yoksa islem mi yapalim?",
    "Sistem kontrolu tamam, hazirim. Senin keyfin nasil?",
    "Sorunsuz calisiyorum. Yeni bir gorev verebilirsin.",
    "Tesekkurler, ben hazirim! Bugun ne planliyorsun?"
  };
  if (q.indexOf("nasilsin") >= 0 || q.indexOf("naber") >= 0 || q.indexOf("ne haber") >= 0 || q.indexOf("iyi misin") >= 0) {
    aiPickReply(howReplies, 10); return false;
  }

  // 4) Vedalasma: 10 farkli cevap
  static const char* const byeReplies[] = {
    "Gorusuruz! CAAY OS ile guzel vakit gecir.",
    "Hosca kal! Ihtiyacin oldugunda tekrar yazabilirsin.",
    "Gule gule! Sistem seni bekliyor olacak.",
    "Kendine iyi bak, gorusmek uzere!",
    "Gorusmek uzere! Komutlarin hazir oldugunda buradayim.",
    "Iyi gunler! Tekno YZ oturumu tamamlandi.",
    "Bay bay! CAAY OS kullanimin keyifli olsun.",
    "Sonra gorusuruz! Baska bir zaman devam ederiz.",
    "Iyi geceler! Dinlenmeyi unutma.",
    "Gorusuruz! Yeni fikirlerle tekrar beklerim."
  };
  if (q.indexOf("hosca kal") >= 0 || q.indexOf("gorusuruz") >= 0 || q == "bay bay" || q == "bye" || q.indexOf("gidiyorum") >= 0) {
    aiPickReply(byeReplies, 10); return false;
  }

  // 5) Sakalar: 10 farkli cevap
  static const char* const jokeReplies[] = {
    "Bilgisayar neden usumus? Cunku Windows acik kalmis!",
    "Robot neden tatile cikmis? Biraz sarj olmak istemis!",
    "Bilgisayar cay icmez; cunku icinde zaten cok fazla Java var!",
    "Elektrikci neden sakinmis? Cunku her seyi akima birakmis!",
    "Programci neden gozluk takar? Cunku C keskin gorunur!",
    "Telefon neden ders calismis? Hafizasini gelistirmek icin!",
    "Wi-Fi neden partiye gitmis? Baglantilari gucluymus!",
    "Robotun en sevdigi muzik nedir? Metal muzik!",
    "Bilgisayar neden doktora gitmis? Virüs kapmis!",
    "Saat neden bilgisayara kizmis? Surekli tik tak ediyormus!"
  };
  if (q.indexOf("saka") >= 0 || q.indexOf("komik") >= 0 || q.indexOf("fikra") >= 0 || q.indexOf("guldur") >= 0) {
    aiPickReply(jokeReplies, 10); return false;
  }

  // 6) Motivasyon: 10 farkli cevap
  static const char* const motivateReplies[] = {
    "Kucuk adimlar da ilerlemedir. Devam et!",
    "Denemekten vazgecme; her deneme sana yeni bir sey ogretir.",
    "Bugun ogrendigin bir sey, yarin buyuk bir projeye donusebilir.",
    "Hata yapmak gelismenin bir parcasi. Tekrar dene!",
    "Fikrini gercege donusturmek icin ilk adimi atman yeterli.",
    "Sabir ve merak, iyi projelerin guclu iki yardimcisidir.",
    "Kendine guven; zor gorunen seyler parcalara bolununce kolaylasir.",
    "Her gun biraz gelismek, bir anda mukemmel olmaktan daha degerlidir.",
    "Bir sorunla karsilastiysan bu, yeni bir sey ogrenecegin anlamina gelir.",
    "Devam et! En iyi projeler bile baslangicta kucuk bir fikirdi."
  };
  if (q.indexOf("moral") >= 0 || q.indexOf("motivasyon") >= 0 || q.indexOf("uzgunum") >= 0 || q.indexOf("basaramiyorum") >= 0) {
    aiPickReply(motivateReplies, 10); return false;
  }

  // 7) Tekno YZ kimdir: 10 farkli cevap
  static const char* const identityReplies[] = {
    "Ben Tekno YZ'yim. CAAY OS icin hazirlanmis yerel komut asistanıyim.",
    "Adim Tekno YZ. Cihazindaki bazi uygulamalari ve ayarlari yonetebilirim.",
    "Ben CAAY OS icinde calisan bir yardimci yazilimim.",
    "Tekno YZ burada! Internet olmadan da tanimli komutlara cevap verebilirim.",
    "Ben bir ESP32 asistanıyim; cevaplarim cihazdaki hazir mesajlardan gelir.",
    "Gorevim CAAY OS komutlarini anlamak ve desteklenen islemleri baslatmak.",
    "Ben Tekno YZ. Uygulama acma, ekran ayari ve basit sohbetlerde yardimci olurum.",
    "Bir yerel asistanim; cevaplarim bu cihaza yuklenmis kurallara dayanir.",
    "CAAY OS'nin Tekno YZ bolumuyum. Komutlarini yazman yeterli.",
    "Ben Tekno YZ'yim; destekledigim komutlari 'yardim' yazarak gorebilirsin."
  };
  if (q.indexOf("kimsin") >= 0 || q.indexOf("adin ne") >= 0 || q.indexOf("sen nesin") >= 0 || q.indexOf("tekno yz") >= 0) {
    aiPickReply(identityReplies, 10); return false;
  }

  // 8) Yetenekler: 10 farkli cevap
  static const char* const abilityReplies[] = {
    "Uygulamalari acabilir, Wi-Fi durumunu gosterebilir ve ekran ayarlarini degistirebilirim.",
    "Saat, tarih, parlaklik, tema ve ekran yonu komutlarini destekliyorum.",
    "Minecraft, Among Us, Tetris, Yilan ve diger yuklu uygulamalari acabilirim.",
    "Bana 'yardim' yaz; destekledigim komutlari listeleyeyim.",
    "Yerel hazir cevaplarla sohbet edebilir, tanimli cihaz islemlerini yapabilirim.",
    "Wi-Fi baglantisini kontrol edebilir ve Wi-Fi ekranini acabilirim.",
    "Ekrani dikey veya yatay yapabilir, karanlik temayi yonetebilirim.",
    "Parlakligi ayarlayabilir ve CAAY OS uygulamalarina kisayoldan gidebilirim.",
    "Her soruya internetten cevap bulamam; yalnizca tanimli komutlari uygulayabilirim.",
    "Komutlari ASCII harflerle yazarsan daha iyi tanirim: ornegin 'parlakligi artir'."
  };
  if (q.indexOf("ne yapabilirsin") >= 0 || q.indexOf("yetenek") >= 0 || q.indexOf("ozelliklerin") >= 0 || q.indexOf("neler yaparsin") >= 0) {
    aiPickReply(abilityReplies, 10); return false;
  }

  // 9) Genel onay ve sohbet: 10 farkli cevap
  static const char* const chatReplies[] = {
    "Anladim! Baska bir sey denemek ister misin?",
    "Guzel fikir. Bunu CAAY OS uzerinde deneyebiliriz.",
    "Ilginc! Biraz daha anlatirsan sana uygun komutu bulabilirim.",
    "Tamamdir. Siradaki istegini yazabilirsin.",
    "Bunu not ettim demeyeyim; ama bu sohbet boyunca dikkate alabilirim.",
    "Peki! Simdi hangi islemi yapmami istersin?",
    "Anlasildi. Destekledigim bir komutsa hemen uygulayabilirim.",
    "Bu konuda hazir bir cevabim var; farkli bir komut da deneyebilirsin.",
    "Guzel! CAAY OS'de baska neleri gelistirelim?",
    "Buradayim. Komutunu kisa ve acik yazmayi deneyebilirsin."
  };
  if (q.indexOf("tamam") >= 0 || q.indexOf("peki") >= 0 || q.indexOf("anladim") >= 0 || q.indexOf("guzel") >= 0) {
    aiPickReply(chatReplies, 10); return false;
  }

  // 10) Mini bilgi ve teknoloji sohbeti: 10 farkli cevap
  static const char* const techReplies[] = {
    "ESP32, Wi-Fi ve Bluetooth ozellikleri bulunan kucuk bir mikrodenetleyici ailesidir.",
    "ST7789 ekranin 320x240 piksel cozunurlugunde goruntu gosterebilir.",
    "Arduino IDE, mikrodenetleyici projelerini kodlamak ve karta yuklemek icin kullanilir.",
    "Bir uygulamayi hizlandirmanin ilk adimi gereksiz cizimleri azaltmaktir.",
    "Gomulu sistemlerde bellek sinirlidir; kisa ve verimli kod yazmak onemlidir.",
    "Wi-Fi sinyal gucu dBm ile olculur. Deger sifira yaklastikca sinyal genellikle guclenir.",
    "Bir projeyi gelistirirken once kucuk bir ozelligi test etmek hata bulmayi kolaylastirir.",
    "Ekran arayuzlerinde okunabilir yazi ve belirgin tuslar kullanmak deneyimi iyilestirir.",
    "ESP32 projelerinde guc tuketimini azaltmak icin kullanilmayan birimler kapatilabilir.",
    "Kodunu duzenli bolumlere ayirmak bakim ve hata ayiklama islemlerini kolaylastirir."
  };
  if (q.indexOf("esp32") >= 0 || q.indexOf("arduino") >= 0 || q.indexOf("teknoloji") >= 0 || q.indexOf("bilgisayar") >= 0 || q.indexOf("yazilim") >= 0) {
    aiPickReply(techReplies, 10); return false;
  }

  if (q.indexOf("yardim") >= 0 || q == "komutlar" || q == "ne yapabilirsin") {
    strcpy(aiAnswer, "Komutlar: saat/tarih, Wi-Fi, parlaklik, tema, yon. Uygulama ac: Minecraft, hesap makinesi, notlar, ayarlar, Tetris, yilan, kronometre, Tekno YZ, Wi-Fi, Among Us, Dinozor, sise cevir, Paint, Gazoz VS veya Icecek Gece.");
    return false;
  }

  // Saat ve tarih
  if (q.indexOf("saat") >= 0 || q.indexOf("tarih") >= 0 || q.indexOf("gun") >= 0) {
    struct tm ti;
    if (WiFi.status() == WL_CONNECTED && getLocalTime(&ti, 20)) {
      char t[32];
      if (q.indexOf("tarih") >= 0 || q.indexOf("gun") >= 0)
        strftime(t, sizeof(t), "%d/%m/%Y", &ti);
      else
        strftime(t, sizeof(t), "%H:%M", &ti);
      snprintf(aiAnswer, sizeof(aiAnswer), "Su an: %s", t);
    } else {
      strcpy(aiAnswer, "Saat bilgisi icin once Wi-Fi'ye baglan ve internet saatinin eszamanlanmasini bekle.");
    }
    return false;
  }

  // Wi-Fi uygulamasini ac
  if (q.indexOf("wifi ac") >= 0 || q.indexOf("wifi uygulama") >= 0) {
    homePage = 1; goLandscape(); showWiFiList(); return true;
  }

  // Wi-Fi durumu
  if (q.indexOf("wifi") >= 0 || q.indexOf("internet") >= 0 || q.indexOf("baglanti") >= 0) {
    if (WiFi.status() == WL_CONNECTED) {
      String msg = "Wi-Fi bagli: " + WiFi.SSID() + " IP: " + WiFi.localIP().toString() + " Sinyal: " + String(WiFi.RSSI()) + " dBm";
      msg.toCharArray(aiAnswer, sizeof(aiAnswer));
    } else {
      strcpy(aiAnswer, "Wi-Fi bagli degil. Wi-Fi uygulamasini acip ag sec.");
    }
    return false;
  }

  // Parlaklik ayari
  if (q.indexOf("parlaklik") >= 0 || q.indexOf("ekrani aydinlat") >= 0) {
    if (q.indexOf("azalt") >= 0 || q.indexOf("dusur") >= 0 || q.indexOf("kıs") >= 0) {
      brightness = constrain(brightness - 30, 50, 255);
      strcpy(aiAnswer, "Ekran parlakligi azaltildi.");
    } else if (q.indexOf("artir") >= 0 || q.indexOf("yukselt") >= 0 || q.indexOf("ac") >= 0) {
      brightness = constrain(brightness + 30, 50, 255);
      strcpy(aiAnswer, "Ekran parlakligi artirildi.");
    } else {
      snprintf(aiAnswer, sizeof(aiAnswer), "Parlaklik seviyesi: %d/255. Artirmak veya azaltmak icin komut ver.", brightness);
    }
    lcd.setBrightness(brightness);
    lastAppliedBrightness = brightness;
    lastActivity = millis();
    return false;
  }

  // Tema ve ekran yonu
  if (q.indexOf("karanlik") >= 0 || q.indexOf("tema") >= 0) {
    if (q.indexOf("kapat") >= 0 || q.indexOf("acik tema") >= 0) darkMode = false;
    else if (q.indexOf("ac") >= 0 || q.indexOf("koyu") >= 0) darkMode = true;
    else darkMode = !darkMode;
    strcpy(aiAnswer, darkMode ? "Karanlik tema acildi." : "Acik tema acildi.");
    return false;
  }
  if (q.indexOf("dikey") >= 0) {
    portraitMode = true;
    preferences.putBool("portrait", true);
    strcpy(aiAnswer, "Ekran dikey moda alindi.");
    showMenu();
    return true;
  }
  if (q.indexOf("yatay") >= 0) {
    portraitMode = false;
    preferences.putBool("portrait", false);
    strcpy(aiAnswer, "Ekran yatay moda alindi.");
    showMenu();
    return true;
  }

  // Uygulama acma komutlari
  if (q.indexOf("minecraft") >= 0 || q == "mc ac" || q.indexOf("minecraft ac") >= 0) {
    homePage = 0; goLandscape(); showMcModeSelect(); return true;
  }
  if (q.indexOf("hesap") >= 0 || q.indexOf("calculator") >= 0) {
    homePage = 0; goLandscape(); showCalculator(); return true;
  }
  if (q.indexOf("not") >= 0) {
    homePage = 0; goLandscape(); showNotesApp(); return true;
  }
  if (q.indexOf("ayar") >= 0) {
    homePage = 1; showSettings(); return true;
  }
  if (q.indexOf("among") >= 0) {
    homePage = 1; goLandscape(); showAmongUs(); return true;
  }
  if (q.indexOf("tetris") >= 0) {
    homePage = 1; applyUserRotation(); showTetris(); return true;
  }
  if (q.indexOf("yilan") >= 0) {
    homePage = 1; applyUserRotation(); showSnakeGame(); return true;
  }
  if (q.indexOf("kronometre") >= 0) {
    homePage = 1; goLandscape(); showStopwatchApp(); return true;
  }
  if (q.indexOf("dino") >= 0) {
    homePage = 1; goLandscape(); showDino(); return true;
  }
  if (q.indexOf("sise") >= 0 || q.indexOf("bottle") >= 0) {
    homePage = 1; goLandscape(); showBottleFlip(); return true;
  }
  if (q.indexOf("paint") >= 0 || q.indexOf("cizim") >= 0) { homePage=3; paintReturnToGallery=false; goLandscape(); showPaint(); return true; }
  if (q.indexOf("gazoz") >= 0 || q.indexOf("savunma oyunu") >= 0) { homePage=4; goLandscape(); showSodaDefense(); return true; }
  if (q.indexOf("icecek gece") >= 0 || q.indexOf("gece oyunu") >= 0) { homePage=3; goLandscape(); showDrinkNight(); return true; }
  if (q.indexOf("wifi") >= 0) { homePage=2; goLandscape(); showWiFiList(); return true; }
  if (q.indexOf("ana menu") >= 0 || q == "geri") {
    showMenu(); return true;
  }

  strcpy(aiAnswer, "Bu komutu henuz tanimiyorum. Destekledigim islemleri gormek icin 'yardim' yaz.");
  return false;
}

void aiAsk() {
  strncpy(aiLastQ, aiInputBuffer, sizeof(aiLastQ) - 1);
  aiLastQ[sizeof(aiLastQ) - 1] = 0;
  aiInputBuffer[0] = 0;
  aiKbOpen = false;
  aiScroll = 0;

  strcpy(aiAnswer, "Tekno YZ dusunuyor...");
  drawTechnoAIScreen();

  bool navigated = aiProcessCommand(aiLastQ);

  aiScroll = 0;
  lastActivity = millis();
  if (!navigated && state == ST_TECHNO_AI) drawTechnoAIScreen();
}

// ---- Cizim ----
void aiDrawHeader() {
  int W = lcd.width();
  lcd.fillRect(0, 0, W, 32, C565(60, 60, 70));
  ctext("TEKNO YZ", (65 + W) / 2, 8, 1, TFT_CYAN, C565(60, 60, 70));

  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");
}

void aiDrawAnswerBox() {
  aiLayCalc();
  uint16_t bg = C565(30, 45, 55);
  lcd.fillRoundRect(aiL.rx, aiL.ry, aiL.rw, aiL.rh, 6, bg);
  lcd.drawRoundRect(aiL.rx, aiL.ry, aiL.rw, aiL.rh, 6, TFT_CYAN);

  aiWrap(aiL.cols);
  int maxScroll = aiLineCount - aiL.rows;
  if (maxScroll < 0) maxScroll = 0;
  if (aiScroll > maxScroll) aiScroll = maxScroll;
  if (aiScroll < 0) aiScroll = 0;

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_GREEN, bg);
  char tmp[64];
  for (int k = 0; k < aiL.rows; k++) {
    int li = aiScroll + k;
    if (li >= aiLineCount) break;
    int n = aiLineLen[li];
    if (n > 60) n = 60;
    memcpy(tmp, aiAnswer + aiLineStart[li], n);
    tmp[n] = 0;
    lcd.setCursor(aiL.rx + 6, aiL.ry + 4 + k * 10);
    lcd.print(tmp);
  }

  // kaydirma cubugu
  if (aiLineCount > aiL.rows && maxScroll > 0) {
    int trackH = aiL.rh - 12;
    int thumbH = trackH * aiL.rows / aiLineCount;
    if (thumbH < 8) thumbH = 8;
    int thumbY = aiL.ry + 6 + (trackH - thumbH) * aiScroll / maxScroll;
    lcd.fillRect(aiL.rx + aiL.rw - 5, thumbY, 3, thumbH, TFT_CYAN);
  }
}

void aiDrawChatView() {
  aiLayCalc();

  // soru kutusu (dokununca klavye acilir)
  uint16_t qbg = C565(40, 40, 50);
  lcd.fillRoundRect(aiL.qx, aiL.qy, aiL.qw, aiL.qh, 4, qbg);
  lcd.drawRoundRect(aiL.qx, aiL.qy, aiL.qw, aiL.qh, 4, TFT_LIGHTGREY);
  lcd.setTextSize(1);
  lcd.setCursor(aiL.qx + 6, aiL.qy + 9);
  int maxc = (aiL.qw - 12) / 6;
  if (maxc > 60) maxc = 60;
  char tmp[64];
  if (aiLastQ[0]) {
    lcd.setTextColor(TFT_YELLOW, qbg);
    strncpy(tmp, aiLastQ, maxc);
  } else {
    lcd.setTextColor(TFT_LIGHTGREY, qbg);
    strncpy(tmp, "Soru yazmak icin buraya dokun...", maxc);
  }
  tmp[maxc] = 0;
  lcd.print(tmp);

  // alt butonlar: SORU SOR | yukari | asagi
  int sw = 46;
  int askW = aiL.W - 20 - 2 * sw - 12;
  int ux = 10 + askW + 6;
  int dx = ux + sw + 6;

  lcd.fillRoundRect(10, aiL.by, askW, aiL.bh, 6, TFT_DARKGREEN);
  lcd.drawRoundRect(10, aiL.by, askW, aiL.bh, 6, TFT_WHITE);
  ctext("SORU SOR", 10 + askW / 2, aiL.by + (aiL.bh - 16) / 2, 2, TFT_WHITE, TFT_DARKGREEN);

  int cy = aiL.by + aiL.bh / 2;
  lcd.fillRoundRect(ux, aiL.by, sw, aiL.bh, 6, TFT_NAVY);
  lcd.drawRoundRect(ux, aiL.by, sw, aiL.bh, 6, TFT_WHITE);
  lcd.fillTriangle(ux + sw / 2, cy - 8, ux + sw / 2 - 9, cy + 6, ux + sw / 2 + 9, cy + 6, TFT_WHITE);

  lcd.fillRoundRect(dx, aiL.by, sw, aiL.bh, 6, TFT_NAVY);
  lcd.drawRoundRect(dx, aiL.by, sw, aiL.bh, 6, TFT_WHITE);
  lcd.fillTriangle(dx + sw / 2, cy + 8, dx + sw / 2 - 9, cy - 6, dx + sw / 2 + 9, cy - 6, TFT_WHITE);

  aiDrawAnswerBox();
}

void aiDrawInputBox() {
  int W = lcd.width();
  bool p = W < lcd.height();
  int bx = 10, by = 36, bw = W - 20, bh = p ? 80 : 34;
  uint16_t bg = C565(20, 20, 25);

  lcd.fillRoundRect(bx, by, bw, bh, 4, bg);
  lcd.drawRoundRect(bx, by, bw, bh, 4, TFT_LIGHTGREY);
  lcd.setTextSize(1);

  int cols = (bw - 12) / 6;
  int lines = (bh - 8) / 10;
  int n = strlen(aiInputBuffer);

  if (n == 0) {
    lcd.setTextColor(TFT_LIGHTGREY, bg);
    lcd.setCursor(bx + 6, by + 6);
    lcd.print("Sorunu buraya yaz..._");
    return;
  }

  lcd.setTextColor(TFT_WHITE, bg);
  char tmp[64];
  for (int l = 0; l < lines; l++) {
    int s = l * cols;
    if (s > n) break;
    int len = n - s;
    if (len > cols) len = cols;
    if (len > 60) len = 60;
    memcpy(tmp, aiInputBuffer + s, len);
    tmp[len] = 0;
    lcd.setCursor(bx + 6, by + 4 + l * 10);
    lcd.print(tmp);
    if (s + len == n) {          // imlec
      lcd.print("_");
      break;
    }
  }
}

void aiDrawKey(int x, int y, int w, int h, const char* label, uint16_t bg) {
  lcd.fillRoundRect(x, y, w, h, 4, bg);
  lcd.drawRoundRect(x, y, w, h, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, bg);
  lcd.setCursor(x + (w - (int)strlen(label) * 6) / 2, y + (h - 8) / 2);
  lcd.print(label);
}

void aiDrawKeyboard() {
  aiKbCalc();
  for (int r = 0; r < 4; r++) {
    int n = strlen(AI_ROWS[r]);
    for (int c = 0; c < n; c++) {
      char lbl[2] = { AI_ROWS[r][c], 0 };
      if (capsLock && lbl[0] >= 'a' && lbl[0] <= 'z') lbl[0] -= 32;
      int x = aiK.x0 + c * (aiK.kw + aiK.gap) + (r == 2 ? (aiK.kw + aiK.gap) / 2 : 0);
      int y = aiK.y0 + r * (aiK.kh + aiK.gap);
      aiDrawKey(x, y, aiK.kw, aiK.kh, lbl, C565(70, 70, 80));
    }
  }

  // alt satir: CAPS | BOSLUK | SIL | GONDER
  int by = aiK.y0 + 4 * (aiK.kh + aiK.gap);
  int tw = 10 * aiK.kw + 9 * aiK.gap;
  int avail = tw - 3 * aiK.gap;
  int wCaps = avail * 17 / 100;
  int wSp   = avail * 38 / 100;
  int wDel  = avail * 20 / 100;
  int wSend = avail - wCaps - wSp - wDel;
  int x = aiK.x0;
  aiDrawKey(x, by, wCaps, aiK.kh, "BUYUK", capsLock ? TFT_DARKGREEN : C565(90, 90, 100));
  x += wCaps + aiK.gap;
  aiDrawKey(x, by, wSp, aiK.kh, "BOSLUK", C565(80, 80, 90));
  x += wSp + aiK.gap;
  aiDrawKey(x, by, wDel, aiK.kh, "SIL", TFT_NAVY);
  x += wDel + aiK.gap;
  aiDrawKey(x, by, wSend, aiK.kh, "GONDER", TFT_DARKGREEN);
}

// Doner: 0..255 -> karakter | 1000 CAPS | 1001 BOSLUK | 1002 SIL | 1003 GONDER | -1 yok
int aiKeyHit(int x, int y) {
  aiKbCalc();
  for (int r = 0; r < 4; r++) {
    int n = strlen(AI_ROWS[r]);
    for (int c = 0; c < n; c++) {
      int kx = aiK.x0 + c * (aiK.kw + aiK.gap) + (r == 2 ? (aiK.kw + aiK.gap) / 2 : 0);
      int ky = aiK.y0 + r * (aiK.kh + aiK.gap);
      if (inRect(x, y, kx, ky, aiK.kw, aiK.kh)) return (unsigned char)AI_ROWS[r][c];
    }
  }
  int by = aiK.y0 + 4 * (aiK.kh + aiK.gap);
  int tw = 10 * aiK.kw + 9 * aiK.gap;
  int avail = tw - 3 * aiK.gap;
  int wCaps = avail * 17 / 100;
  int wSp   = avail * 38 / 100;
  int wDel  = avail * 20 / 100;
  int wSend = avail - wCaps - wSp - wDel;
  int kx = aiK.x0;
  if (inRect(x, y, kx, by, wCaps, aiK.kh)) return 1000;
  kx += wCaps + aiK.gap;
  if (inRect(x, y, kx, by, wSp, aiK.kh)) return 1001;
  kx += wSp + aiK.gap;
  if (inRect(x, y, kx, by, wDel, aiK.kh)) return 1002;
  kx += wDel + aiK.gap;
  if (inRect(x, y, kx, by, wSend, aiK.kh)) return 1003;
  return -1;
}

void aiAppend(char ch) {
  int n = strlen(aiInputBuffer);
  if (n >= AI_INPUT_MAX) return;
  if (capsLock && ch >= 'a' && ch <= 'z') ch -= 32;
  aiInputBuffer[n] = ch;
  aiInputBuffer[n + 1] = 0;
  aiDrawInputBox();
}

// ---- Acilis / ekran / dokunma ----
void showTechnoAI() {
  state = ST_TECHNO_AI;
  aiKbOpen = false;
  aiScroll = 0;
  aiInputBuffer[0] = 0;
  aiLastQ[0] = 0;
  strcpy(aiAnswer, "Merhaba! Ben Tekno YZ. Soru sormak icin SORU SOR tusuna dokun.");
  drawTechnoAIScreen();
}

void drawTechnoAIScreen() {
  lcd.fillScreen(C565(25, 25, 35));
  aiDrawHeader();
  if (aiKbOpen) {
    aiDrawInputBox();
    aiDrawKeyboard();
  } else {
    aiDrawChatView();
  }
}

void handleTechnoAITouch(int x, int y) {
  if (!aiKbOpen) {
    aiLayCalc();
    int sw = 46;
    int askW = aiL.W - 20 - 2 * sw - 12;
    int ux = 10 + askW + 6;
    int dx = ux + sw + 6;
    int step = aiL.rows / 2;
    if (step < 1) step = 1;

    if (inRect(x, y, aiL.qx, aiL.qy, aiL.qw, aiL.qh) || inRect(x, y, 10, aiL.by, askW, aiL.bh)) {
      aiKbOpen = true;
      drawTechnoAIScreen();
    }
    else if (inRect(x, y, ux, aiL.by, sw, aiL.bh)) {
      aiScroll -= step;
      aiDrawAnswerBox();
    }
    else if (inRect(x, y, dx, aiL.by, sw, aiL.bh)) {
      aiScroll += step;
      aiDrawAnswerBox();
    }
    return;
  }

  // ---- klavye gorunumu ----
  int k = aiKeyHit(x, y);
  if (k < 0) return;

  if (k < 256) {
    aiAppend((char)k);
  }
  else if (k == 1000) {
    capsLock = !capsLock;
    aiDrawKeyboard();
  }
  else if (k == 1001) {
    aiAppend(' ');
  }
  else if (k == 1002) {
    int len = strlen(aiInputBuffer);
    if (len > 0) {
      aiInputBuffer[len - 1] = 0;
      aiDrawInputBox();
    }
  }
  else if (k == 1003) {
    if (strlen(aiInputBuffer) > 0) aiAsk();
  }
}

// ================= NOTLAR =================
void showNotesApp() {
  applyUserRotation();  // Ayarlardaki dikey/yatay tercihini uygula.
  state = ST_NOTES;
  drawNotesScreen();
}

void drawNotesScreen() {
  if (isPortrait()) {
    const int W = lcd.width();
    const uint16_t bg = C565(35, 35, 45);
    const uint16_t panel = C565(20, 20, 25);
    const uint16_t key = C565(70, 70, 80);
    lcd.fillScreen(bg);
    lcd.fillRect(0, 0, W, 32, C565(60, 60, 70));
    ctext("METIN YAZMA", W / 2, 8, 1, TFT_YELLOW, C565(60, 60, 70));

    lcd.fillRoundRect(8, 4, 52, 24, 4, TFT_MAROON);
    lcd.drawRoundRect(8, 4, 52, 24, 4, TFT_WHITE);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
    lcd.setCursor(16, 10); lcd.print("GERI");

    lcd.fillRoundRect(8, 40, W - 16, 42, 4, panel);
    lcd.drawRoundRect(8, 40, W - 16, 42, 4, TFT_LIGHTGREY);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, panel);
    // Alan disina tasma olmasin; uzun notlarda son karakterler gorunsun.
    char shown[37];
    size_t n = strlen(noteBuffer);
    const char* view = noteBuffer;
    if (n > 35) view = noteBuffer + (n - 35);
    strncpy(shown, view, 35); shown[35] = '\0';
    lcd.setCursor(14, 56); lcd.print(shown);

    const char* row1[10] = {"q","w","e","r","t","y","u","i","o","p"};
    const char* row2[9]  = {"a","s","d","f","g","h","j","k","l"};
    const char* row3[7]  = {"z","x","c","v","b","n","m"};
    const char* row4[5]  = {".",",",":","?","!"};
    auto drawKey = [&](int x, int y, int w, int h, const char* label, bool upper) {
      lcd.fillRoundRect(x, y, w, h, 4, key);
      lcd.drawRoundRect(x, y, w, h, 4, TFT_WHITE);
      lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, key);
      int labelW = (int)strlen(label) * 6;
      lcd.setCursor(x + (w - labelW) / 2, y + (h - 8) / 2);
      if (upper && strlen(label) == 1) {
        char c[2] = {(char)toupper(label[0]), 0}; lcd.print(c);
      } else lcd.print(label);
    };
    // Dikey klavye: 10 / 9 / 7 / 5 tuslu dort satir.
    for (int c = 0; c < 10; c++) drawKey(8 + c * 22, 92, 21, 34, row1[c], capsLock);
    for (int c = 0; c < 9; c++)  drawKey(12 + c * 24, 130, 23, 34, row2[c], capsLock);
    for (int c = 0; c < 7; c++)  drawKey(22 + c * 28, 168, 26, 34, row3[c], capsLock);
    for (int c = 0; c < 5; c++)  drawKey(38 + c * 31, 206, 29, 34, row4[c], false);

    const int by = 252, bh = 44;
    auto drawAction = [&](int x, int w, uint16_t color, const char* label) {
      lcd.fillRoundRect(x, by, w, bh, 4, color);
      lcd.drawRoundRect(x, by, w, bh, 4, TFT_WHITE);
      lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, color);
      lcd.setCursor(x + (w - (int)strlen(label) * 6) / 2, by + 18);
      lcd.print(label);
    };
    drawAction(7, 48, capsLock ? TFT_DARKGREEN : C565(90,90,100), "BUYUK");
    drawAction(58, 75, C565(80,80,90), "BOSLUK");
    drawAction(136, 43, TFT_NAVY, "SIL");
    drawAction(182, 51, TFT_MAROON, "TEMIZLE");
    return;
  }

  lcd.fillScreen(C565(35, 35, 45));

  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("METIN YAZMA", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.fillRoundRect(10, 38, 300, 32, 4, C565(20, 20, 25));
  lcd.drawRoundRect(10, 38, 300, 32, 4, TFT_LIGHTGREY);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, C565(20, 20, 25));
  lcd.setCursor(18, 48);
  lcd.print(noteBuffer);

  const char* row1[10] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
  const char* row2[9]  = {"a", "s", "d", "f", "g", "h", "j", "k", "l"};
  const char* row3[12] = {"z", "x", "c", "v", "b", "n", "m", ".", ",", ":", "?", "!"};

  int startY = 75;
  int btnH = 26;
  int gap = 3;

  for (int c = 0; c < 10; c++) {
    int btnW = 27;
    int bx = 10 + c * (btnW + gap);
    int by = startY;

    lcd.fillRoundRect(bx, by, btnW, btnH, 4, C565(70, 70, 80));
    lcd.drawRoundRect(bx, by, btnW, btnH, 4, TFT_WHITE);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, C565(70, 70, 80));
    lcd.setCursor(bx + 9, by + 8);
   
    char displayChar[2];
    strcpy(displayChar, row1[c]);
    if (capsLock) displayChar[0] = toupper(displayChar[0]);
    lcd.print(displayChar);
  }

  for (int c = 0; c < 9; c++) {
    int btnW = 31;
    int bx = 10 + c * (btnW + gap);
    int by = startY + btnH + gap;

    lcd.fillRoundRect(bx, by, btnW, btnH, 4, C565(70, 70, 80));
    lcd.drawRoundRect(bx, by, btnW, btnH, 4, TFT_WHITE);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, C565(70, 70, 80));
    lcd.setCursor(bx + 11, by + 8);
   
    char displayChar[2];
    strcpy(displayChar, row2[c]);
    if (capsLock) displayChar[0] = toupper(displayChar[0]);
    lcd.print(displayChar);
  }

  for (int c = 0; c < 12; c++) {
    int btnW = 22;
    int bx = 10 + c * (btnW + gap);
    int by = startY + (btnH + gap) * 2;

    lcd.fillRoundRect(bx, by, btnW, btnH, 4, C565(70, 70, 80));
    lcd.drawRoundRect(bx, by, btnW, btnH, 4, TFT_WHITE);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, C565(70, 70, 80));
    lcd.setCursor(bx + 7, by + 8);
   
    char displayChar[2];
    strcpy(displayChar, row3[c]);
    if (capsLock && c < 7) displayChar[0] = toupper(displayChar[0]);
    lcd.print(displayChar);
  }

  int bottomY = startY + (btnH + gap) * 3;
 
  lcd.fillRoundRect(10, bottomY, 50, 26, 4, capsLock ? TFT_DARKGREEN : C565(90, 90, 100));
  lcd.drawRoundRect(10, bottomY, 50, 26, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, capsLock ? TFT_DARKGREEN : C565(90, 90, 100));
  lcd.setCursor(20, bottomY + 9);
  lcd.print("BUYUK");

  lcd.fillRoundRect(65, bottomY, 85, 26, 4, C565(80, 80, 90));
  lcd.drawRoundRect(65, bottomY, 85, 26, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, C565(80, 80, 90));
  lcd.setCursor(85, bottomY + 9);
  lcd.print("BOSLUK");

  lcd.fillRoundRect(155, bottomY, 70, 26, 4, TFT_NAVY);
  lcd.drawRoundRect(155, bottomY, 70, 26, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(180, bottomY + 9);
  lcd.print("SIL");

  lcd.fillRoundRect(230, bottomY, 80, 26, 4, TFT_MAROON);
  lcd.drawRoundRect(230, bottomY, 80, 26, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(248, bottomY + 9);
  lcd.print("TEMIZLE");
}

void handleNotesTouch(int x, int y) {
  if (isPortrait()) {
    const char* row1[10] = {"q","w","e","r","t","y","u","i","o","p"};
    const char* row2[9]  = {"a","s","d","f","g","h","j","k","l"};
    const char* row3[7]  = {"z","x","c","v","b","n","m"};
    const char* row4[5]  = {".",",",":","?","!"};
    auto addChar = [&](const char* src, bool allowCaps) {
      if (strlen(noteBuffer) < 60) {
        char ch[2] = {src[0], 0};
        if (capsLock && allowCaps) ch[0] = (char)toupper(ch[0]);
        strcat(noteBuffer, ch);
        drawNotesScreen();
      }
    };
    for (int c = 0; c < 10; c++) {
      if (inRect(x, y, 8 + c * 22, 92, 21, 34)) { addChar(row1[c], true); return; }
    }
    for (int c = 0; c < 9; c++) {
      if (inRect(x, y, 12 + c * 24, 130, 23, 34)) { addChar(row2[c], true); return; }
    }
    for (int c = 0; c < 7; c++) {
      if (inRect(x, y, 22 + c * 28, 168, 26, 34)) { addChar(row3[c], true); return; }
    }
    for (int c = 0; c < 5; c++) {
      if (inRect(x, y, 38 + c * 31, 206, 29, 34)) { addChar(row4[c], false); return; }
    }
    if (inRect(x, y, 7, 252, 48, 44)) { capsLock = !capsLock; drawNotesScreen(); }
    else if (inRect(x, y, 58, 252, 75, 44)) {
      if (strlen(noteBuffer) < 60) { strcat(noteBuffer, " "); drawNotesScreen(); }
    }
    else if (inRect(x, y, 136, 252, 43, 44)) {
      size_t len = strlen(noteBuffer); if (len) noteBuffer[len - 1] = '\0'; drawNotesScreen();
    }
    else if (inRect(x, y, 182, 252, 51, 44)) { strcpy(noteBuffer, ""); drawNotesScreen(); }
    return;
  }

  const char* row1[10] = {"q", "w", "e", "r", "t", "y", "u", "i", "o", "p"};
  const char* row2[9]  = {"a", "s", "d", "f", "g", "h", "j", "k", "l"};
  const char* row3[12] = {"z", "x", "c", "v", "b", "n", "m", ".", ",", ":", "?", "!"};

  int startY = 75;
  int btnH = 26;
  int gap = 3;

  for (int c = 0; c < 10; c++) {
    int btnW = 27;
    int bx = 10 + c * (btnW + gap);
    int by = startY;
    if (inRect(x, y, bx, by, btnW, btnH)) {
      if (strlen(noteBuffer) < 60) {
        char ch[2];
        strcpy(ch, row1[c]);
        if (capsLock) ch[0] = toupper(ch[0]);
        strcat(noteBuffer, ch);
        drawNotesScreen();
      }
      return;
    }
  }

  for (int c = 0; c < 9; c++) {
    int btnW = 31;
    int bx = 10 + c * (btnW + gap);
    int by = startY + btnH + gap;
    if (inRect(x, y, bx, by, btnW, btnH)) {
      if (strlen(noteBuffer) < 60) {
        char ch[2];
        strcpy(ch, row2[c]);
        if (capsLock) ch[0] = toupper(ch[0]);
        strcat(noteBuffer, ch);
        drawNotesScreen();
      }
      return;
    }
  }

  for (int c = 0; c < 12; c++) {
    int btnW = 22;
    int bx = 10 + c * (btnW + gap);
    int by = startY + (btnH + gap) * 2;
    if (inRect(x, y, bx, by, btnW, btnH)) {
      if (strlen(noteBuffer) < 60) {
        char ch[2];
        strcpy(ch, row3[c]);
        if (capsLock && c < 7) ch[0] = toupper(ch[0]);
        strcat(noteBuffer, ch);
        drawNotesScreen();
      }
      return;
    }
  }

  int bottomY = startY + (btnH + gap) * 3;

  if (inRect(x, y, 10, bottomY, 50, 26)) {
    capsLock = !capsLock;
    drawNotesScreen();
  }
  else if (inRect(x, y, 65, bottomY, 85, 26)) {
    if (strlen(noteBuffer) < 60) {
      strcat(noteBuffer, " ");
      drawNotesScreen();
    }
  }
  else if (inRect(x, y, 155, bottomY, 70, 26)) {
    int len = strlen(noteBuffer);
    if (len > 0) {
      noteBuffer[len - 1] = '\0';
      drawNotesScreen();
    }
  }
  else if (inRect(x, y, 230, bottomY, 80, 26)) {
    strcpy(noteBuffer, "");
    drawNotesScreen();
  }
}

// ================= KRONOMETRE =================
void showStopwatchApp() {
  state = ST_STOPWATCH;
  lcd.fillScreen(C565(15, 15, 20));
 
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("KRONOMETRE", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.fillRoundRect(35, 150, 115, 45, 6, stopwatchRunning ? TFT_RED : TFT_DARKGREEN);
  lcd.drawRoundRect(35, 150, 115, 45, 6, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, stopwatchRunning ? TFT_RED : TFT_DARKGREEN);
  lcd.setCursor(65, 168);
  lcd.print(stopwatchRunning ? "DURDUR" : "BASLAT");

  lcd.fillRoundRect(170, 150, 115, 45, 6, TFT_NAVY);
  lcd.drawRoundRect(170, 150, 115, 45, 6, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_NAVY);
  lcd.setCursor(205, 168);
  lcd.print("SIFIRLA");

  drawStopwatchScreen();
}

void drawStopwatchScreen() {
  unsigned long currentMillisTotal = stopwatchElapsed;
  if (stopwatchRunning) {
    currentMillisTotal += (millis() - stopwatchStart);
  }

  unsigned long totalSecs = currentMillisTotal / 1000;
  unsigned long mins = totalSecs / 60;
  unsigned long secs = totalSecs % 60;
  unsigned long millisecs = (currentMillisTotal % 1000) / 10;

  lcd.fillRoundRect(25, 60, 270, 60, 8, C565(30, 30, 40));
  lcd.drawRoundRect(25, 60, 270, 60, 8, TFT_CYAN);

  char timeStr[32];
  snprintf(timeStr, sizeof(timeStr), "%02lu:%02lu.%02lu", mins, secs, millisecs);
  lcd.setTextSize(3);
  lcd.setTextColor(TFT_GREEN, C565(30, 30, 40));
  lcd.setCursor(65, 78);
  lcd.print(timeStr);
}

void handleStopwatchTouch(int x, int y) {
  if (inRect(x, y, 35, 150, 115, 45)) {
    if (stopwatchRunning) {
      stopwatchElapsed += (millis() - stopwatchStart);
      stopwatchRunning = false;
    } else {
      stopwatchStart = millis();
      stopwatchRunning = true;
    }
    showStopwatchApp();
  }
  else if (inRect(x, y, 170, 150, 115, 45)) {
    stopwatchRunning = false;
    stopwatchElapsed = 0;
    showStopwatchApp();
  }
}

// ================= YILAN OYUNU =================
// Oyun tahtasi ve yon tuslari icin ortak yerlesim hesabi.
// Dikeyde tahta ustte, tuslar altta; yatayda tahta solda, tuslar sagda.
// Boylece tuslar oyun alaninin ustune cizilmez ve dokunma alanlariyla
// gorunen tuslar her zaman ayni koordinatlari kullanir.
void getSnakeLayout(int &cs, int &sx, int &sy,
                    int &bw, int &bh, int &x1, int &x2,
                    int &y1, int &y2) {
  const int W = lcd.width();
  const int H = lcd.height();

  if (isPortrait()) {
    // DIKEY: 15x15 tahta, alt kisimda iki satir yon tusu.
    bw = 98;
    if (bw > (W - 36) / 2) bw = (W - 36) / 2;
    if (bw < 52) bw = 52;
    bh = 32;
    x1 = 12;
    x2 = W - 12 - bw;
    y1 = H - 82;
    y2 = H - 42;

    int boardMaxW = W - 20;
    int boardMaxH = y1 - 10 - 36;
    int cellByW = boardMaxW / 15;
    int cellByH = boardMaxH / 15;
    cs = cellByW < cellByH ? cellByW : cellByH;
    if (cs > 13) cs = 13;
    if (cs < 5) cs = 5;

    int board = 15 * cs;
    sx = (W - board) / 2;
    sy = 36 + (boardMaxH - board) / 2;
  } else {
    // YATAY: tahta solda, sag tarafta cakismayan yon tuslari.
    bw = 70;
    bh = 42;
    x1 = W - 160;
    x2 = W - 80;
    y1 = 66;
    y2 = 124;

    int boardMaxW = x1 - 18;
    int boardMaxH = H - 50;
    int cellByW = boardMaxW / 15;
    int cellByH = boardMaxH / 15;
    cs = cellByW < cellByH ? cellByW : cellByH;
    if (cs > 11) cs = 11;
    if (cs < 5) cs = 5;

    int board = 15 * cs;
    sx = 10;
    sy = 36 + (boardMaxH - board) / 2;
  }
}

void showSnakeGame() {
  state = ST_SNAKE;
  snakeLen=3; snakeX[0]=5; snakeY[0]=5; snakeX[1]=4; snakeY[1]=5; snakeX[2]=3; snakeY[2]=5;
  snakeDir=1; snakeScore=0; foodX=random(1,14); foodY=random(1,14); lastSnakeTick=millis();
  drawSnakeScreen();
}

void drawSnakeScreen() {
  const int W = lcd.width();
  int cs, sx, sy, bw, bh, x1, x2, y1, y2;
  getSnakeLayout(cs, sx, sy, bw, bh, x1, x2, y1, y2);

  uint16_t bg = C565(20,20,25);
  uint16_t head = C565(60,60,70);
  lcd.fillScreen(bg);
  lcd.fillRect(0,0,W,32,head);
  ctext("YILAN OYUNU",W/2,8,1,TFT_YELLOW,head);

  lcd.fillRoundRect(10,4,55,24,4,TFT_MAROON);
  lcd.drawRoundRect(10,4,55,24,4,TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE,TFT_MAROON);
  lcd.setCursor(20,10);
  lcd.print("GERI");
  lcd.setTextColor(TFT_WHITE,head);
  lcd.setCursor(W-82,10);
  lcd.printf("Skor:%d",snakeScore);

  // Once oyun tahtasi cizilir.
  int board = 15 * cs;
  lcd.fillRect(sx,sy,board,board,TFT_BLACK);
  lcd.drawRect(sx,sy,board,board,TFT_WHITE);
  lcd.fillRect(sx+foodX*cs,sy+foodY*cs,cs-1,cs-1,TFT_RED);
  for(int i=0;i<snakeLen;i++) {
    lcd.fillRect(sx+snakeX[i]*cs,sy+snakeY[i]*cs,
                 cs-1,cs-1,i==0?TFT_GREEN:TFT_DARKGREEN);
  }

  // Yon tuslari en son cizilir; tahta alanina girmezler.
  const char *labels[4] = {"< SOL", "SAG >", "YUKARI", "ASAGI"};
  uint16_t colors[4] = {TFT_DARKGREY,TFT_DARKGREY,TFT_NAVY,TFT_MAROON};
  int bx[4] = {x1,x2,x1,x2};
  int by[4] = {y1,y1,y2,y2};
  for(int i=0;i<4;i++) {
    lcd.fillRoundRect(bx[i],by[i],bw,bh,5,colors[i]);
    lcd.drawRoundRect(bx[i],by[i],bw,bh,5,TFT_WHITE);
    ctext(labels[i],bx[i]+bw/2,by[i]+(bh-10)/2,1,TFT_WHITE,colors[i]);
  }
}

void drawSnakeBoardOnly() {
  int cs, sx, sy, bw, bh, x1, x2, y1, y2;
  getSnakeLayout(cs, sx, sy, bw, bh, x1, x2, y1, y2);
  int board = 15 * cs;
  lcd.fillRect(sx,sy,board,board,TFT_BLACK);
  lcd.drawRect(sx,sy,board,board,TFT_WHITE);
  lcd.fillRect(sx+foodX*cs,sy+foodY*cs,cs-1,cs-1,TFT_RED);
  for(int i=0;i<snakeLen;i++) {
    lcd.fillRect(sx+snakeX[i]*cs,sy+snakeY[i]*cs,
                 cs-1,cs-1,i==0?TFT_GREEN:TFT_DARKGREEN);
  }
}

void handleSnakeTouch(int x, int y) {
  int cs, sx, sy, bw, bh, x1, x2, y1, y2;
  getSnakeLayout(cs, sx, sy, bw, bh, x1, x2, y1, y2);

  if(inRect(x,y,x1,y1,bw,bh) && snakeDir!=1) snakeDir=3;
  else if(inRect(x,y,x2,y1,bw,bh) && snakeDir!=3) snakeDir=1;
  else if(inRect(x,y,x1,y2,bw,bh) && snakeDir!=2) snakeDir=0;
  else if(inRect(x,y,x2,y2,bw,bh) && snakeDir!=0) snakeDir=2;
}

void snakeTick() {
  int nx=snakeX[0], ny=snakeY[0];
  if(snakeDir==0) ny--; else if(snakeDir==1) nx++; else if(snakeDir==2) ny++; else if(snakeDir==3) nx--;
  if(nx<0||nx>=15||ny<0||ny>=15){showSnakeGame();return;}
  for(int i=0;i<snakeLen;i++) if(snakeX[i]==nx&&snakeY[i]==ny){showSnakeGame();return;}
  if(nx==foodX&&ny==foodY){snakeScore+=10;if(snakeLen<SNAKE_MAX_LEN)snakeLen++;foodX=random(0,15);foodY=random(0,15);}
  for(int i=snakeLen-1;i>0;i--){snakeX[i]=snakeX[i-1];snakeY[i]=snakeY[i-1];}
  snakeX[0]=nx;snakeY[0]=ny;
  lcd.fillRect(lcd.width()-88,4,86,24,C565(60,60,70));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE,C565(60,60,70));
  lcd.setCursor(lcd.width()-82,10);
  lcd.printf("Skor:%d",snakeScore);
  drawSnakeBoardOnly();
}

// ================= MOD SEÇİMİ =================
void showMcModeSelect() {
  state = ST_MC_MODE;
  lcd.fillScreen(darkMode ? C565(30, 30, 35) : C565(240, 245, 250));

  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("OYUN MODU SEC", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.fillRoundRect(40, 50, 240, 50, 8, C565(60, 120, 180));
  lcd.drawRoundRect(40, 50, 240, 50, 8, TFT_WHITE);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, C565(60, 120, 180));
  lcd.setCursor(85, 66);
  lcd.print("YARATICI MOD");

  lcd.fillRoundRect(40, 120, 240, 50, 8, C565(180, 80, 60));
  lcd.drawRoundRect(40, 120, 240, 50, 8, TFT_WHITE);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, C565(180, 80, 60));
  lcd.setCursor(65, 136);
  lcd.print("HAYATTA KALMA");
}

// ================= AYARLAR =================
void showSettings() {
  state = ST_SETTINGS;
  drawSettingsScreen();
}

// Yerlesim: yatayda sekmeler solda dikey, dikeyde ustte yatay
int stTabX[5], stTabY[5], stTabW, stTabH;
int stPX, stPY, stPW, stPH;

void settingsLayout() {
  if (isPortrait()) {
    stTabW = 44; stTabH = 30;
    for (int i = 0; i < 5; i++) { stTabX[i] = 8 + i * 48; stTabY[i] = 38; }
    stPX = 8; stPY = 74; stPW = lcd.width() - 16; stPH = lcd.height() - 74 - 8;
  } else {
    stTabW = 80; stTabH = 34;
    for (int i = 0; i < 5; i++) { stTabX[i] = 10; stTabY[i] = 30 + i * 39; }
    stPX = 100; stPY = 38; stPW = 210; stPH = 190;
  }
}

void drawSettingsScreen() {
  settingsLayout();
  int W = lcd.width();
  uint16_t bgColor = darkMode ? C565(30, 30, 35) : C565(240, 245, 250);
  lcd.fillScreen(bgColor);

  lcd.fillRect(0, 0, W, 32, C565(60, 60, 70));
  ctext("AYARLAR", (65 + W) / 2, 8, 1, TFT_YELLOW, C565(60, 60, 70));

  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10); lcd.print("GERI");

  const char* tabs[5] = {"Ekran", "Islemci", "Yon/Uyku", "Hakkinda", "PIN"};
  for (int i = 0; i < 5; i++) {
    bool active = (settingTab == i);
    uint16_t tc = active ? C565(100, 120, 180) : C565(70, 70, 80);
    lcd.fillRoundRect(stTabX[i], stTabY[i], stTabW, stTabH, 6, tc);
    lcd.drawRoundRect(stTabX[i], stTabY[i], stTabW, stTabH, 6, TFT_WHITE);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, tc);
    lcd.setCursor(stTabX[i] + (stTabW - (int)strlen(tabs[i]) * 6) / 2, stTabY[i] + (stTabH - 8) / 2);
    lcd.print(tabs[i]);
  }

  uint16_t panelBg = darkMode ? C565(45, 45, 50) : C565(220, 225, 230);
  lcd.fillRoundRect(stPX, stPY, stPW, stPH, 6, panelBg);
  lcd.drawRoundRect(stPX, stPY, stPW, stPH, 6, TFT_LIGHTGREY);

  uint16_t textColor = darkMode ? TFT_WHITE : C565(30, 30, 35);
  int ox = stPX + 15;       // icerik sol kenari
  int oy = stPY;            // panel ustu
  int bw = stPW - 40;       // cubuk / buton genisligi

  if (settingTab == 0) {
    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 10);
    lcd.printf("Parlaklik: %d", brightness);
    lcd.fillRect(ox, oy + 24, bw, 12, C565(80, 80, 90));
    lcd.fillRect(ox, oy + 24, map(brightness, 50, 255, 0, bw), 12, TFT_CYAN);
    lcd.drawRect(ox, oy + 24, bw, 12, TFT_WHITE);

    lcd.setCursor(ox, oy + 54);
    lcd.printf("Canlilik: %d%%", saturation);
    lcd.fillRect(ox, oy + 68, bw, 12, C565(80, 80, 90));
    lcd.fillRect(ox, oy + 68, map(saturation, 0, 100, 0, bw), 12, TFT_MAGENTA);
    lcd.drawRect(ox, oy + 68, bw, 12, TFT_WHITE);

    lcd.setCursor(ox, oy + 98);
    lcd.printf("Sicaklik: %s", colorTemp == 0 ? "Soguk" : (colorTemp == 1 ? "Normal" : "Sicak"));
    lcd.fillRoundRect(ox, oy + 112, bw, 26, 4, C565(100, 100, 120));
    lcd.setTextColor(TFT_WHITE, C565(100, 100, 120));
    lcd.setCursor(ox + (bw - 48) / 2, oy + 121);
    lcd.print("Degistir");

    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 152);
    lcd.printf("Tema: %s", darkMode ? "Koyu" : "Acik");
    lcd.fillRoundRect(stPX + stPW - 90, oy + 142, 65, 28, 4, TFT_DARKGREEN);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setCursor(stPX + stPW - 78, oy + 152);
    lcd.print("Degis");
  }
  else if (settingTab == 1) {
    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 17);
    lcd.printf("Islemci: %d MHz", cpuMhz);
    lcd.setCursor(ox, oy + 37);
    lcd.print(cpuMhz < 130 ? "(Kare hizi: 15 - Tasarruf)" : "(Kare hizi: 60 - Normal)");

    lcd.fillRect(ox, oy + 62, bw, 16, C565(80, 80, 90));
    lcd.fillRect(ox, oy + 62, map(cpuMhz, 100, 200, 0, bw), 16, TFT_ORANGE);
    lcd.drawRect(ox, oy + 62, bw, 16, TFT_WHITE);

    lcd.fillRoundRect(ox, oy + 102, 80, 32, 4, TFT_MAROON);
    lcd.setTextColor(TFT_WHITE, TFT_MAROON);
    lcd.setCursor(ox + 15, oy + 114);
    lcd.print("100 MHz");

    lcd.fillRoundRect(ox + 90, oy + 102, 80, 32, 4, TFT_DARKGREEN);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setCursor(ox + 105, oy + 114);
    lcd.print("200 MHz");
  }
  else if (settingTab == 2) {
    // ---- YON / UYKU ----
    int hw = (bw - 8) / 2;
    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 12);
    lcd.print("Ekran yonu:");

    uint16_t cH = !portraitMode ? TFT_DARKGREEN : C565(70, 70, 80);
    uint16_t cV =  portraitMode ? TFT_DARKGREEN : C565(70, 70, 80);

    lcd.fillRoundRect(ox, oy + 28, hw, 34, 4, cH);
    lcd.drawRoundRect(ox, oy + 28, hw, 34, 4, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, cH);
    lcd.setCursor(ox + (hw - 30) / 2, oy + 41);
    lcd.print("YATAY");

    lcd.fillRoundRect(ox + hw + 8, oy + 28, hw, 34, 4, cV);
    lcd.drawRoundRect(ox + hw + 8, oy + 28, hw, 34, 4, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, cV);
    lcd.setCursor(ox + hw + 8 + (hw - 30) / 2, oy + 41);
    lcd.print("DIKEY");

    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 72);
    lcd.print("Ana menu, Ayarlar ve Tekno YZ");
    lcd.setCursor(ox, oy + 84);
    lcd.print("dikey calisir. Oyunlar ve");
    lcd.setCursor(ox, oy + 96);
    lcd.print("diger uygulamalar yatay acilir");

    lcd.setCursor(ox, oy + 120);
    lcd.printf("Otomatik kararma: %s", sleepEnabled ? "ACIK" : "KAPALI");
    int halfW = (bw - 8) / 2;
    uint16_t cS = sleepEnabled ? TFT_DARKGREEN : TFT_MAROON;
    lcd.fillRoundRect(ox, oy + 136, halfW, 34, 4, cS);
    lcd.drawRoundRect(ox, oy + 136, halfW, 34, 4, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, cS);
    const char* sl = sleepEnabled ? "KARARMA ACIK" : "KARARMA KAPALI";
    lcd.setCursor(ox + (halfW - (int)strlen(sl) * 6) / 2, oy + 149);
    lcd.print(sl);

    int offX = ox + halfW + 8;
    int offW = bw - halfW - 8;
    lcd.fillRoundRect(offX, oy + 136, offW, 34, 4, C565(150, 45, 45));
    lcd.drawRoundRect(offX, oy + 136, offW, 34, 4, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, C565(150, 45, 45));
    lcd.setCursor(offX + (offW - 30) / 2, oy + 149);
    lcd.print("KAPAT");
  }
  else if (settingTab == 3) {
    int hx = stPX + 12;
    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(hx, oy + 12);
    lcd.print("ISLETIM SISTEMI:");

    lcd.setTextSize(2);
    lcd.setTextColor(TFT_CYAN, panelBg);
    lcd.setCursor(hx, oy + 30);
    lcd.print("CAAY OS 0.9.3 KIVI");

    lcd.setTextSize(1);
    lcd.setTextColor(C565(130, 210, 95), panelBg);
    lcd.setCursor(hx, oy + 55);
    lcd.print("KIVI");

    lcd.setTextColor(TFT_GREEN, panelBg);
    lcd.setCursor(hx, oy + 78);
    lcd.print("Yaziliminiz guncel");

    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(hx, oy + 102);
    lcd.printf("- Islemci: %d MHz", cpuMhz);
    lcd.setCursor(hx, oy + 122);
    lcd.printf("- RAM: %d KB", ramKb);
    lcd.setCursor(hx, oy + 142);
    lcd.print("- Yapay zeka: Tekno YZ Yerel");
  }
  else if (settingTab == 4) {
    lcd.setTextSize(1);
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 12); lcd.print("TELEFON EKRAN KILIDI");
    lcd.setCursor(ox, oy + 34); lcd.printf("Durum: %s", pinEnabled ? "ACIK" : "KAPALI");
    lcd.fillRoundRect(ox, oy + 54, bw, 34, 5, pinEnabled ? TFT_MAROON : TFT_DARKGREEN);
    lcd.setTextColor(TFT_WHITE, pinEnabled ? TFT_MAROON : TFT_DARKGREEN);
    lcd.setCursor(ox + 12, oy + 67);
    lcd.print(pinEnabled ? "PIN KILIDINI KAPAT" : "4 HANELI PIN OLUSTUR");
    lcd.setTextColor(textColor, panelBg);
    lcd.setCursor(ox, oy + 105); lcd.print("2 sn sonra PIN istenir.");
    lcd.setCursor(ox, oy + 121); lcd.print("PIN icin yukari kaydirin.");
    lcd.setCursor(ox, oy + 145); lcd.print("PIN: ****");
  }
}

void handleSettingsTouch(int x, int y) {
  settingsLayout();

  // sekmeler (PIN Kilidi dahil)
  for (int i = 0; i < 5; i++) {
    if (inRect(x, y, stTabX[i], stTabY[i], stTabW, stTabH)) {
      settingTab = i;
      drawSettingsScreen();
      return;
    }
  }

  if (!inRect(x, y, stPX, stPY, stPW, stPH)) return;

  int ox = stPX + 15;
  int oy = stPY;
  int bw = stPW - 40;

  if (settingTab == 0) {
    if (inRect(x, y, ox, oy + 17, bw, 26)) {
      brightness = constrain(map(x, ox, ox + bw, 50, 255), 50, 255);
      lcd.setBrightness(brightness);
      lastAppliedBrightness = brightness;
      preferences.putInt("brightness", brightness);
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox, oy + 57, bw, 26)) {
      saturation = constrain(map(x, ox, ox + bw, 0, 100), 0, 100);
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox, oy + 112, bw, 26)) {
      colorTemp = (colorTemp + 1) % 3;
      drawSettingsScreen();
    }
    else if (inRect(x, y, stPX + stPW - 90, oy + 142, 65, 28)) {
      darkMode = !darkMode;
      drawSettingsScreen();
    }
  }
  else if (settingTab == 1) {
    if (inRect(x, y, ox, oy + 57, bw, 26)) {
      cpuMhz = constrain(map(x, ox, ox + bw, 100, 200), 100, 200);
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox, oy + 102, 80, 32)) {
      cpuMhz = 100;
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox + 90, oy + 102, 80, 32)) {
      cpuMhz = 200;
      drawSettingsScreen();
    }
  }
  else if (settingTab == 2) {
    int hw = (bw - 8) / 2;
    if (inRect(x, y, ox, oy + 28, hw, 34)) {                 // YATAY
      if (portraitMode) {
        portraitMode = false;
        preferences.putBool("portrait", false);
        applyUserRotation();
      }
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox + hw + 8, oy + 28, hw, 34)) {   // DIKEY
      if (!portraitMode) {
        portraitMode = true;
        preferences.putBool("portrait", true);
        applyUserRotation();
      }
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox, oy + 136, (bw - 8) / 2, 34)) { // otomatik 30+5 sn kararma
      sleepEnabled = !sleepEnabled;
      preferences.putBool("sleep", sleepEnabled);
      lastActivity = millis();
      drawSettingsScreen();
    }
    else if (inRect(x, y, ox + (bw - 8) / 2 + 8, oy + 136, bw - (bw - 8) / 2 - 8, 34)) { // manuel ekran kapat
      manualScreenLock = true;
      lockHoldActive = false;
      lockHoldStart = 0;
      screenOffAt = millis();
      resetAnimationSessionForPhoneOff();
      screenOff = true;
      lcd.fillScreen(TFT_BLACK);
      lcd.setBrightness(0);
      lastAppliedBrightness = 0;
      return;
    }
  }
  else if (settingTab == 3) {
    int hx = stPX + 12;
    if (inRect(x, y, hx - 4, oy + 26, 170, 38)) {
      if (millis() - versionTapAt > 900) versionTapCount = 0;
      versionTapAt = millis();
      versionTapCount++;
      if (versionTapCount >= 3) {
        versionTapCount = 0; kiviPeelProgress = 0; drawKiviPeelGame(); return;
      }
    }
  }
  else if (settingTab == 4) {
    if (inRect(x, y, ox, oy + 54, bw, 34)) {
      if (pinEnabled) showPinScreen(2); // mevcut PIN ile kapat
      else showPinScreen(1);            // yeni PIN belirle
      return;
    }
  }
}

// ================= TELEFON PIN KILIDI =================
void showPinScreen(int purpose) {
  pinPurpose = purpose;
  pinEntry = "";
  pinSwipeReady = (purpose != 0);
  applyUserRotation();
  state = ST_PIN;
  drawPinScreen();
}
void drawPinScreen() {
  int W = lcd.width(), H = lcd.height();
  const uint16_t bg = C565(18, 24, 38);
  const uint16_t pinPanel = C565(30, 43, 62);
  lcd.fillScreen(bg);

  if (pinPurpose == 0 && !pinSwipeReady) {
    int cx = W / 2;
    // Kaydirma ile PIN ekranini acmadan once kilit ekraninda saat ve tarih.
    struct tm lockTimeInfo;
    if (getLocalTime(&lockTimeInfo, 5)) {
      char lockTimeText[8];
      char lockDateText[16];
      strftime(lockTimeText, sizeof(lockTimeText), "%H:%M", &lockTimeInfo);
      strftime(lockDateText, sizeof(lockDateText), "%d/%m/%Y", &lockTimeInfo);
      ctext(lockTimeText, cx, 10, 3, TFT_WHITE, bg);
      ctext(lockDateText, cx, 39, 1, TFT_CYAN, bg);
    } else {
      ctext("--:--", cx, 10, 3, TFT_WHITE, bg);
      ctext("TARIH BEKLENIYOR", cx, 39, 1, TFT_CYAN, bg);
    }
    lcd.fillRoundRect(cx - 31, 62, 62, 98, 13, C565(38, 55, 78));
    lcd.drawRoundRect(cx - 31, 62, 62, 98, 13, TFT_CYAN);
    lcd.fillRoundRect(cx - 18, 75, 36, 57, 5, C565(18, 24, 38));
    lcd.fillCircle(cx, 145, 4, TFT_CYAN);
    ctext("TELEFON KILITLI", cx, H / 2 + 8, 2, TFT_WHITE, bg);
    ctext("PIN ICIN YUKARI KAYDIR", cx, H / 2 + 34, 1, TFT_CYAN, bg);
    lcd.fillTriangle(cx, H / 2 + 57, cx - 11, H / 2 + 72, cx + 11, H / 2 + 72, TFT_CYAN);
    return;
  }

  ctext(pinPurpose == 0 ? "PIN GIRIN" :
        (pinPurpose == 1 ? "YENI PIN OLUSTUR" : "PIN GIR"),
        W / 2, 18, 2, TFT_WHITE, bg);
  lcd.fillRoundRect(W / 2 - 66, 43, 132, 27, 5, pinPanel);
  lcd.drawRoundRect(W / 2 - 66, 43, 132, 27, 5, TFT_CYAN);
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_CYAN, pinPanel);
  lcd.setCursor(W / 2 - 53, 48);
  lcd.print("PIN: ");
  lcd.print(pinEntry);

  int bw = 58, bh = 34, gap = 8;
  int total = bw * 3 + gap * 2;
  int sx = (W - total) / 2, sy = 78;
  for (int n = 1; n <= 9; n++) {
    int col = (n - 1) % 3, row = (n - 1) / 3;
    int x = sx + col * (bw + gap), y = sy + row * (bh + gap);
    lcd.fillRoundRect(x, y, bw, bh, 5, C565(55, 75, 105));
    lcd.drawRoundRect(x, y, bw, bh, 5, TFT_WHITE);
    lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE, C565(55, 75, 105));
    lcd.setCursor(x + 25, y + 9); lcd.print(n);
  }
  int keyY = sy + 3 * (bh + gap);
  const char* keys[3] = {"SIL", "0", "OK"};
  for (int i = 0; i < 3; i++) {
    int x = sx + i * (bw + gap);
    uint16_t c = (i == 2) ? TFT_DARKGREEN : C565(55, 75, 105);
    lcd.fillRoundRect(x, keyY, bw, bh, 5, c);
    lcd.drawRoundRect(x, keyY, bw, bh, 5, TFT_WHITE);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, c);
    lcd.setCursor(x + 18, keyY + 13); lcd.print(keys[i]);
  }
  if (pinPurpose == 0) {
    lcd.setTextSize(1); lcd.setTextColor(TFT_YELLOW, bg);
    lcd.setCursor(12, H - 14); lcd.print("4 haneli PIN girin");
  }
}

void handlePinTouch(int x,int touchY) {
  int W=lcd.width(), bw=58,bh=34,gap=8,total=bw*3+gap*2,sx=(W-total)/2,sy=78;
  for(int n=1;n<=9;n++){
    int col=(n-1)%3,row=(n-1)/3,rx=sx+col*(bw+gap),ry=sy+row*(bh+gap);
    if(inRect(x,touchY,rx,ry,bw,bh)){ if(pinEntry.length()<4) pinEntry+=String(n); drawPinScreen(); return; }
  }
  int keyY=sy+3*(bh+gap);
  if(inRect(x,touchY,sx,keyY,bw,bh)){ pinEntry=""; drawPinScreen(); return; }
  if(inRect(x,touchY,sx+bw+gap,keyY,bw,bh)){ if(pinEntry.length()<4) pinEntry+="0"; drawPinScreen(); return; }
  if(inRect(x,touchY,sx+2*(bw+gap),keyY,bw,bh)){
    if(pinEntry.length()!=4){ drawPinScreen(); return; }
    if(pinPurpose==1){ phonePin=pinEntry; pinEnabled=true; preferences.putString("phonepin",phonePin); preferences.putBool("pinen",true); pinUnlocked=true; settingTab=4; showSettings(); }
    else if(pinPurpose==2){ if(pinEntry==phonePin){ pinEnabled=false; pinUnlocked=true; preferences.putBool("pinen",false); settingTab=4; showSettings(); } else { pinEntry=""; drawPinScreen(); } }
    else { if(pinEntry==phonePin){ pinUnlocked=true; homePage=0; showMenu(); } else { pinEntry=""; drawPinScreen(); } }
  }
}

// ================= HESAP MAKINESI =================
void showCalculator() {
  applyUserRotation();  // Ayarlardaki dikey/yatay tercihini uygula.
  state = ST_CALC;
  strcpy(calcInput, "0");
  strcpy(calcDisplay, "0");
  calcVal1 = 0;
  calcVal2 = 0;
  calcOp = 0;
  calcNewNum = true;
  drawCalcScreen();
}

void drawCalcScreen() {
  if (isPortrait()) {
    const int W = lcd.width();
    const uint16_t bg = darkMode ? C565(30,30,35) : C565(40,40,45);
    const uint16_t bar = C565(60,60,70);
    lcd.fillScreen(bg);
    lcd.fillRect(0, 0, W, 32, bar);
    ctext("HESAP MAKINESI", W / 2, 8, 1, TFT_YELLOW, bar);
    lcd.fillRoundRect(8, 4, 52, 24, 4, TFT_MAROON);
    lcd.drawRoundRect(8, 4, 52, 24, 4, TFT_WHITE);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
    lcd.setCursor(16, 10); lcd.print("GERI");

    lcd.fillRoundRect(8, 40, W - 16, 48, 5, C565(20,20,25));
    lcd.drawRoundRect(8, 40, W - 16, 48, 5, TFT_LIGHTGREY);
    lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE, C565(20,20,25));
    lcd.setCursor(14, 55);
    // Ekrana sigmayan uzun islemlerde son kisim gosterilir.
    if (strlen(calcDisplay) > 17) lcd.print(calcDisplay + strlen(calcDisplay) - 17);
    else lcd.print(calcDisplay);

    const char* keys[5][4] = {
      {"C", "DEL", "(", "/"}, {"7", "8", "9", "x"},
      {"4", "5", "6", "-"}, {"1", "2", "3", "+"},
      {"0", ".", ")", "="}
    };
    const int startX = 8, startY = 96, btnW = 51, btnH = 39, gapX = 5, gapY = 4;
    for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) {
      int bx = startX + c * (btnW + gapX), by = startY + r * (btnH + gapY);
      uint16_t color = (c == 3 || r == 4) ? C565(100,90,50) : C565(70,70,80);
      lcd.fillRoundRect(bx, by, btnW, btnH, 5, color);
      lcd.drawRoundRect(bx, by, btnW, btnH, 5, TFT_WHITE);
      lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE, color);
      int textW = (int)strlen(keys[r][c]) * 12;
      lcd.setCursor(bx + (btnW - textW) / 2, by + 11);
      lcd.print(keys[r][c]);
    }
    return;
  }

  lcd.fillScreen(darkMode ? C565(30, 30, 35) : C565(40, 40, 45));

  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("HESAP MAKINESI", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.fillRoundRect(10, 38, 300, 32, 4, C565(20, 20, 25));
  lcd.drawRoundRect(10, 38, 300, 32, 4, TFT_LIGHTGREY);
 
  lcd.setTextSize(2);
  lcd.setTextColor(TFT_WHITE, C565(20, 20, 25));
  lcd.setCursor(18, 47);
  lcd.print(calcDisplay);

  const char* keys[5][4] = {
    {"C", "DEL", "(", "/"},
    {"7", "8", "9", "x"},
    {"4", "5", "6", "-"},
    {"1", "2", "3", "+"},
    {"0", ".", ")", "="}
  };

  int startX = 10;
  int startY = 75;
  int btnW = 70;
  int btnH = 29;
  int gapX = 6;
  int gapY = 4;

  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 4; c++) {
      int bx = startX + c * (btnW + gapX);
      int by = startY + r * (btnH + gapY);

      uint16_t btnColor = C565(70, 70, 80);
      if (c == 3 || r == 4) btnColor = C565(100, 90, 50);

      lcd.fillRoundRect(bx, by, btnW, btnH, 4, btnColor);
      lcd.drawRoundRect(bx, by, btnW, btnH, 4, TFT_WHITE);

      lcd.setTextSize(2);
      lcd.setTextColor(TFT_WHITE, btnColor);
      lcd.setCursor(bx + (btnW / 2) - 6, by + 8);
      lcd.print(keys[r][c]);
    }
  }
}

void handleCalcTouch(int x, int y) {
  if (isPortrait()) {
    const char* keys[5][4] = {
      {"C", "DEL", "(", "/"}, {"7", "8", "9", "x"},
      {"4", "5", "6", "-"}, {"1", "2", "3", "+"},
      {"0", ".", ")", "="}
    };
    const int startX = 8, startY = 96, btnW = 51, btnH = 39, gapX = 5, gapY = 4;
    for (int r = 0; r < 5; r++) for (int c = 0; c < 4; c++) {
      int bx = startX + c * (btnW + gapX), by = startY + r * (btnH + gapY);
      if (inRect(x, y, bx, by, btnW, btnH)) {
        const char* k = keys[r][c];
        // Islem mantigi yatay surumle ayni tutulur.
        if (strcmp(k, "C") == 0) {
          strcpy(calcInput, "0"); strcpy(calcDisplay, "0");
          calcVal1 = 0; calcVal2 = 0; calcOp = 0; calcNewNum = true;
        } else if (strcmp(k, "DEL") == 0) {
          int len = strlen(calcInput);
          if (len > 1) calcInput[len - 1] = '\0';
          else { strcpy(calcInput, "0"); calcNewNum = true; }
          strcpy(calcDisplay, calcInput);
        } else if (strcmp(k, "+") == 0 || strcmp(k, "-") == 0 || strcmp(k, "x") == 0 || strcmp(k, "/") == 0) {
          calcVal1 = atof(calcInput); calcOp = k[0]; calcNewNum = true;
          snprintf(calcDisplay, sizeof(calcDisplay), "%s %c", calcInput, calcOp);
        } else if (strcmp(k, "=") == 0) {
          calcVal2 = atof(calcInput); double res = calcVal2;
          if (calcOp == '+') res = calcVal1 + calcVal2;
          else if (calcOp == '-') res = calcVal1 - calcVal2;
          else if (calcOp == 'x') res = calcVal1 * calcVal2;
          else if (calcOp == '/') res = (calcVal2 != 0) ? calcVal1 / calcVal2 : 0;
          if (res == (long)res) snprintf(calcInput, sizeof(calcInput), "%ld", (long)res);
          else snprintf(calcInput, sizeof(calcInput), "%.2f", res);
          strcpy(calcDisplay, calcInput); calcNewNum = true; calcOp = 0;
        } else {
          if (calcNewNum || strcmp(calcInput, "0") == 0) {
            if (strcmp(k, ".") == 0) strcpy(calcInput, "0.");
            else { strncpy(calcInput, k, 15); calcInput[15] = '\0'; }
            calcNewNum = false;
          } else if (strlen(calcInput) < 14) strncat(calcInput, k, 1);
          if (calcOp != 0) snprintf(calcDisplay, sizeof(calcDisplay), "%.0f %c %s", calcVal1, calcOp, calcInput);
          else strcpy(calcDisplay, calcInput);
        }
        drawCalcScreen(); return;
      }
    }
    return;
  }

  const char* keys[5][4] = {
    {"C", "DEL", "(", "/"},
    {"7", "8", "9", "x"},
    {"4", "5", "6", "-"},
    {"1", "2", "3", "+"},
    {"0", ".", ")", "="}
  };

  int startX = 10;
  int startY = 75;
  int btnW = 70;
  int btnH = 29;
  int gapX = 6;
  int gapY = 4;

  for (int r = 0; r < 5; r++) {
    for (int c = 0; c < 4; c++) {
      int bx = startX + c * (btnW + gapX);
      int by = startY + r * (btnH + gapY);

      if (inRect(x, y, bx, by, btnW, btnH)) {
        const char* k = keys[r][c];

        if (strcmp(k, "C") == 0) {
          strcpy(calcInput, "0");
          strcpy(calcDisplay, "0");
          calcVal1 = 0; calcVal2 = 0; calcOp = 0;
          calcNewNum = true;
        }
        else if (strcmp(k, "DEL") == 0) {
          int len = strlen(calcInput);
          if (len > 1) {
            calcInput[len - 1] = '\0';
          } else {
            strcpy(calcInput, "0");
            calcNewNum = true;
          }
          strcpy(calcDisplay, calcInput);
        }
        else if (strcmp(k, "+") == 0 || strcmp(k, "-") == 0 || strcmp(k, "x") == 0 || strcmp(k, "/") == 0) {
          calcVal1 = atof(calcInput);
          calcOp = k[0];
          calcNewNum = true;
          snprintf(calcDisplay, sizeof(calcDisplay), "%s %c", calcInput, calcOp);
        }
        else if (strcmp(k, "=") == 0) {
          calcVal2 = atof(calcInput);
          double res = 0;
          if (calcOp == '+') res = calcVal1 + calcVal2;
          else if (calcOp == '-') res = calcVal1 - calcVal2;
          else if (calcOp == 'x') res = calcVal1 * calcVal2;
          else if (calcOp == '/') {
            if (calcVal2 != 0) res = calcVal1 / calcVal2;
            else res = 0;
          } else {
            res = calcVal2;
          }

          if (res == (long)res) {
            snprintf(calcInput, sizeof(calcInput), "%ld", (long)res);
          } else {
            snprintf(calcInput, sizeof(calcInput), "%.2f", res);
          }
          strcpy(calcDisplay, calcInput);
          calcNewNum = true;
          calcOp = 0;
        }
        else {
          if (calcNewNum || strcmp(calcInput, "0") == 0) {
            if (strcmp(k, ".") == 0) {
              strcpy(calcInput, "0.");
            } else {
              strncpy(calcInput, k, 15);
              calcInput[15] = '\0';
            }
            calcNewNum = false;
          } else {
            if (strlen(calcInput) < 14) {
              strncat(calcInput, k, 1);
            }
          }
         
          if (calcOp != 0) {
            snprintf(calcDisplay, sizeof(calcDisplay), "%.0f %c %s", calcVal1, calcOp, calcInput);
          } else {
            strcpy(calcDisplay, calcInput);
          }
        }
        drawCalcScreen();
        return;
      }
    }
  }
}

// ================= TETRIS =================
const int tetrisShapes[5][4][2] = {
  {{0,0}, {0,1}, {0,2}, {0,3}},
  {{0,0}, {0,1}, {1,0}, {1,1}},
  {{0,0}, {0,1}, {0,2}, {1,1}},
  {{0,0}, {0,1}, {0,2}, {1,2}},
  {{0,1}, {0,2}, {1,0}, {1,1}}  
};

const uint16_t tetrisColors[5] = {TFT_CYAN, TFT_YELLOW, TFT_MAGENTA, TFT_ORANGE, TFT_GREEN};

void getPieceCoords(int shape, int rot, int px, int py, int outCoords[4][2]) {
  for (int i = 0; i < 4; i++) {
    int rx = tetrisShapes[shape][i][0];
    int ry = tetrisShapes[shape][i][1];
    for (int r = 0; r < rot; r++) {
      int temp = rx;
      rx = ry;
      ry = 3 - temp;
    }
    outCoords[i][0] = px + rx;
    outCoords[i][1] = py + ry;
  }
}

bool checkCollision(int shape, int rot, int px, int py) {
  int coords[4][2];
  getPieceCoords(shape, rot, px, py, coords);
  for (int i = 0; i < 4; i++) {
    int cx = coords[i][0];
    int cy = coords[i][1];
    if (cx < 0 || cx >= TETRIS_W || cy < 0 || cy >= TETRIS_H) return true;
    if (tetrisBoard[cy][cx] > 0) return true;
  }
  return false;
}

void showTetris() {
  state = ST_TETRIS;
  memset(tetrisBoard, 0, sizeof(tetrisBoard));
  tetrisScore = 0;
  curPieceX = 3;
  curPieceY = 0;
  curPieceShape = random(0, 5);
  curPieceRot = 0;
  lastTetrisDrop = millis();
  drawTetrisScreen();
}

void drawTetrisScreen() {
  int W = lcd.width();
  bool port = isPortrait();
  uint16_t head = C565(60,60,70);
  lcd.fillScreen(C565(20,20,25));
  lcd.fillRect(0,0,W,32,head);
  ctext("AKILLI TETRIS", W/2, 8, 1, TFT_YELLOW, head);
  lcd.fillRoundRect(10,4,55,24,4,TFT_MAROON);
  lcd.drawRoundRect(10,4,55,24,4,TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,TFT_MAROON);
  lcd.setCursor(20,10); lcd.print("GERI");
  lcd.setTextColor(TFT_WHITE,head); lcd.setCursor(W-82,10); lcd.printf("Skor:%d",tetrisScore);

  if (port) {
    const int bx = (W - TETRIS_W*10)/2, by = 38, cs = 10;
    const int bw = 98, bh = 38, x1 = 12, x2 = W-110, y1 = 207, y2 = 255;
    lcd.fillRoundRect(x1,y1,bw,bh,5,TFT_DARKGREY); lcd.drawRoundRect(x1,y1,bw,bh,5,TFT_WHITE); ctext("< SOL",x1+bw/2,y1+14,1,TFT_WHITE,TFT_DARKGREY);
    lcd.fillRoundRect(x2,y1,bw,bh,5,TFT_DARKGREY); lcd.drawRoundRect(x2,y1,bw,bh,5,TFT_WHITE); ctext("SAG >",x2+bw/2,y1+14,1,TFT_WHITE,TFT_DARKGREY);
    lcd.fillRoundRect(x1,y2,bw,bh,5,TFT_NAVY); lcd.drawRoundRect(x1,y2,bw,bh,5,TFT_WHITE); ctext("DON",x1+bw/2,y2+14,1,TFT_WHITE,TFT_NAVY);
    lcd.fillRoundRect(x2,y2,bw,bh,5,TFT_MAROON); lcd.drawRoundRect(x2,y2,bw,bh,5,TFT_WHITE); ctext("HIZLANDIR",x2+bw/2,y2+14,1,TFT_WHITE,TFT_MAROON);
  } else {
    lcd.fillRoundRect(140,115,80,45,6,TFT_DARKGREY); lcd.drawRoundRect(140,115,80,45,6,TFT_WHITE); ctext("< SOL",180,131,1,TFT_WHITE,TFT_DARKGREY);
    lcd.fillRoundRect(225,115,85,45,6,TFT_DARKGREY); lcd.drawRoundRect(225,115,85,45,6,TFT_WHITE); ctext("SAG >",267,131,1,TFT_WHITE,TFT_DARKGREY);
    lcd.fillRoundRect(140,168,80,45,6,TFT_NAVY); lcd.drawRoundRect(140,168,80,45,6,TFT_WHITE); ctext("DON",180,184,1,TFT_WHITE,TFT_NAVY);
    lcd.fillRoundRect(225,168,85,45,6,TFT_MAROON); lcd.drawRoundRect(225,168,85,45,6,TFT_WHITE); ctext("HIZLANDIR",267,184,1,TFT_WHITE,TFT_MAROON);
  }
  updateTetrisBoardArea();
}

void updateTetrisBoardArea() {
  if (state != ST_TETRIS) return;
  bool port = isPortrait();
  int startX = port ? (lcd.width()-TETRIS_W*10)/2 : 15;
  int startY =  port ? 38 : 40;
  int cellSize = port ? 10 : 11;
  lcd.fillRect(startX,startY,TETRIS_W*cellSize,TETRIS_H*cellSize,TFT_BLACK);
  lcd.drawRect(startX,startY,TETRIS_W*cellSize,TETRIS_H*cellSize,TFT_WHITE);
  for (int r=0;r<TETRIS_H;r++) for (int c=0;c<TETRIS_W;c++) {
    if (tetrisBoard[r][c] > 0) lcd.fillRect(startX+c*cellSize,startY+r*cellSize,cellSize-1,cellSize-1,TFT_BLUE);
  }
  int coords[4][2];
  getPieceCoords(curPieceShape,curPieceRot,curPieceX,curPieceY,coords);
  for (int i=0;i<4;i++) {
    int cx=coords[i][0], cy=coords[i][1];
    if (cy>=0 && cy<TETRIS_H && cx>=0 && cx<TETRIS_W)
      lcd.fillRect(startX+cx*cellSize,startY+cy*cellSize,cellSize-1,cellSize-1,tetrisColors[curPieceShape]);
  }
}

void handleTetrisTouch(int x, int y) {
  bool port = isPortrait();
  bool moved = false;
  if (port) {
    int bw=98, x1=12, x2=lcd.width()-110, y1=207, y2=255, bh=38;
    if (inRect(x,y,x1,y1,bw,bh)) {
      if (!checkCollision(curPieceShape,curPieceRot,curPieceX-1,curPieceY)) { curPieceX--; moved=true; }
    } else if (inRect(x,y,x2,y1,bw,bh)) {
      if (!checkCollision(curPieceShape,curPieceRot,curPieceX+1,curPieceY)) { curPieceX++; moved=true; }
    } else if (inRect(x,y,x1,y2,bw,bh)) {
      int nr=(curPieceRot+1)%4; if (!checkCollision(curPieceShape,nr,curPieceX,curPieceY)) { curPieceRot=nr; moved=true; }
    } else if (inRect(x,y,x2,y2,bw,bh)) {
      if (!checkCollision(curPieceShape,curPieceRot,curPieceX,curPieceY+1)) { curPieceY++; moved=true; }
    }
  } else {
    if (inRect(x,y,140,115,80,45)) { if(!checkCollision(curPieceShape,curPieceRot,curPieceX-1,curPieceY)){curPieceX--;moved=true;} }
    else if (inRect(x,y,225,115,85,45)) { if(!checkCollision(curPieceShape,curPieceRot,curPieceX+1,curPieceY)){curPieceX++;moved=true;} }
    else if (inRect(x,y,140,168,80,45)) { int nr=(curPieceRot+1)%4; if(!checkCollision(curPieceShape,nr,curPieceX,curPieceY)){curPieceRot=nr;moved=true;} }
    else if (inRect(x,y,225,168,85,45)) { if(!checkCollision(curPieceShape,curPieceRot,curPieceX,curPieceY+1)){curPieceY++;moved=true;} }
  }
  if (moved) updateTetrisBoardArea();
}

void tetrisTick() {
  if (state != ST_TETRIS) return;
  if (!checkCollision(curPieceShape,curPieceRot,curPieceX,curPieceY+1)) {
    curPieceY++;
  } else {
    int coords[4][2];
    getPieceCoords(curPieceShape,curPieceRot,curPieceX,curPieceY,coords);
    for (int i=0;i<4;i++) {
      int cx=coords[i][0], cy=coords[i][1];
      if (cy>=0 && cy<TETRIS_H && cx>=0 && cx<TETRIS_W) tetrisBoard[cy][cx]=1;
    }
    tetrisScore += 50;

    // Yatay sira tamamen dolunca o sirayi sil ve usttekileri asagi kaydir.
    int cleared = 0;
    for (int r=TETRIS_H-1; r>=0; ) {
      bool full = true;
      for (int c=0;c<TETRIS_W;c++) if (!tetrisBoard[r][c]) { full=false; break; }
      if (full) {
        cleared++;
        for (int rr=r; rr>0; rr--) for (int c=0;c<TETRIS_W;c++) tetrisBoard[rr][c]=tetrisBoard[rr-1][c];
        for (int c=0;c<TETRIS_W;c++) tetrisBoard[0][c]=0;
      } else r--;
    }
    if (cleared) tetrisScore += cleared * 100 * cleared;

    curPieceShape=random(0,5); curPieceRot=0; curPieceX=3; curPieceY=0;
    if (checkCollision(curPieceShape,curPieceRot,curPieceX,curPieceY)) {
      memset(tetrisBoard,0,sizeof(tetrisBoard)); tetrisScore=0; drawTetrisScreen(); return;
    }
  }
  // Skor bolgesini de guncelle.
  lcd.fillRect(lcd.width()-88,4,86,24,C565(60,60,70));
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,C565(60,60,70)); lcd.setCursor(lcd.width()-82,10); lcd.printf("Skor:%d",tetrisScore);
  updateTetrisBoardArea();
}

// ================= ANIMASYON STÜDYOSU =================
static const char *ANIM_WORK_FILE = "/animwork.bin";

bool loadAnimFrame(int index) {
  if (!storageReady || index < 0) return false;
  File f = LittleFS.open(ANIM_WORK_FILE, "r");
  if (!f || f.size() < (uint32_t)((index + 1) * ANIM_FRAME_BYTES)) { if (f) f.close(); return false; }
  if (!f.seek((uint32_t)index * ANIM_FRAME_BYTES, SeekSet)) { f.close(); return false; }
  uint8_t bits[ANIM_FRAME_BYTES];
  size_t n = f.read(bits, ANIM_FRAME_BYTES);
  f.close();
  if (n != ANIM_FRAME_BYTES) return false;
  for (int i = 0; i < 144; i++) animCanvas[i / 12][i % 12] = (bits[i >> 3] >> (i & 7)) & 1;
  return true;
}

bool saveAnimFrame(int index) {
  if (!storageReady || index < 0) return false;
  uint8_t bits[ANIM_FRAME_BYTES] = {0};
  for (int i = 0; i < 144; i++) if (animCanvas[i / 12][i % 12]) bits[i >> 3] |= (uint8_t)(1U << (i & 7));
  File f = LittleFS.open(ANIM_WORK_FILE, "r+");
  if (!f) f = LittleFS.open(ANIM_WORK_FILE, "w+");
  if (!f) return false;
  uint32_t frameCount = (uint32_t)(f.size() / ANIM_FRAME_BYTES);
  bool positioned = false;
  if ((uint32_t)index == frameCount) positioned = f.seek(0, SeekEnd);
  else if ((uint32_t)index < frameCount) positioned = f.seek((uint32_t)index * ANIM_FRAME_BYTES, SeekSet);
  uint32_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
  bool enough = ((uint32_t)index < frameCount) || (total > used && (total - used) >= ANIM_FRAME_BYTES);
  bool ok = positioned && enough && f.write(bits, ANIM_FRAME_BYTES) == ANIM_FRAME_BYTES;
  f.flush(); f.close();
  return ok;
}

void saveAnimationToGallery() {
  // CAAY OS istegi: animasyonlar galeriye kaydedilmez.
  return;
}

void resetAnimationSessionForPhoneOff() {
  // Telefon ekran kapandiginda oynatimi durdur ve studyo oturumunu ilk kareye al.
  // LittleFS'teki kullanici cizimleri silinmez; kayitli animasyon korunur.
  isPlayingAnim = false;
  lastAnimFrameTime = millis();
  currentAnimFrame = 0;
  animScrollOffset = 0;
  if (!loadAnimFrame(0)) memset(animCanvas, 0, sizeof(animCanvas));
}

void showAnimStudio() {
  state = ST_ANIM;
  currentAnimFrame = 0;
  animScrollOffset = 0;
  isPlayingAnim = false;
  if (storageReady) {
    if (!LittleFS.exists(ANIM_WORK_FILE)) {
      File f = LittleFS.open(ANIM_WORK_FILE, "w");
      uint8_t blank[ANIM_FRAME_BYTES] = {0};
      if (f) { for (int i = 0; i < 3; i++) f.write(blank, sizeof(blank)); f.close(); }
    }
    File f = LittleFS.open(ANIM_WORK_FILE, "r");
    totalAnimFrames = f ? (int)(f.size() / ANIM_FRAME_BYTES) : 0;
    if (f) f.close();
  } else totalAnimFrames = 0;
  if (totalAnimFrames < 1) totalAnimFrames = 1;
  loadAnimFrame(0);
  drawAnimScreen();
}

void drawAnimScreen() {
  uint16_t bgCol = darkMode ? C565(30, 30, 35) : C565(240, 245, 250);
  lcd.fillScreen(bgCol);
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("ANIMASYON", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10); lcd.print("GERI");

  int startX = 95, startY = 42, cellSize = 13;
  for (int r = 0; r < 12; r++) for (int c = 0; c < 12; c++) {
    uint16_t col = animCanvas[r][c] ? TFT_CYAN : C565(55, 55, 65);
    lcd.fillRect(startX + c * cellSize, startY + r * cellSize, cellSize, cellSize, col);
  }
  for (int i = 0; i < 5; i++) {
    int idx = i + animScrollOffset, by = 42 + i * 32;
    if (idx < totalAnimFrames) {
      bool active = currentAnimFrame == idx;
      lcd.fillRoundRect(10, by, 50, 28, 4, active ? TFT_DARKGREEN : TFT_DARKGREY);
      lcd.drawRoundRect(10, by, 50, 28, 4, TFT_WHITE);
      lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, active ? TFT_DARKGREEN : TFT_DARKGREY);
      lcd.setCursor(18, by + 9); lcd.printf("Kare %d", idx + 1);
    } else if (idx == totalAnimFrames) {
      lcd.fillRoundRect(10, by, 50, 26, 4, TFT_NAVY);
      lcd.drawRoundRect(10, by, 50, 26, 4, TFT_WHITE);
      lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_NAVY);
      lcd.setCursor(28, by + 8); lcd.print("+");
    }
  }
  if (animScrollOffset > 0) lcd.fillTriangle(35, 34, 25, 40, 45, 40, TFT_YELLOW);
  if (animScrollOffset + 5 <= totalAnimFrames) lcd.fillTriangle(35, 206, 25, 200, 45, 200, TFT_YELLOW);

  lcd.fillRoundRect(235, 70, 75, 36, 6, C565(45, 95, 145));
  lcd.drawRoundRect(235, 70, 75, 36, 6, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(45, 95, 145)); lcd.setCursor(252, 84); lcd.print("CIKIS");
  lcd.fillRoundRect(235, 120, 75, 38, 6, isPlayingAnim ? TFT_RED : TFT_DARKGREEN);
  lcd.drawRoundRect(235, 120, 75, 38, 6, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, isPlayingAnim ? TFT_RED : TFT_DARKGREEN); lcd.setCursor(252, 134); lcd.print(isPlayingAnim ? "DURDUR" : "OYNAT");
  lcd.fillRoundRect(235, 170, 75, 38, 6, TFT_MAROON);
  lcd.drawRoundRect(235, 170, 75, 38, 6, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON); lcd.setCursor(252, 184); lcd.print("TEMIZLE");
  if (!storageReady) { lcd.setTextColor(TFT_RED, bgCol); lcd.setCursor(220, 215); lcd.print("HAFIZA YOK"); }
  else { uint32_t total=LittleFS.totalBytes(), used=LittleFS.usedBytes(); lcd.setTextSize(1); lcd.setTextColor(TFT_DARKGREY,bgCol); lcd.setCursor(90,215); lcd.printf("Kare:%d Bos:%uKB",totalAnimFrames,(unsigned)((total>used?total-used:0)/1024)); }
}

void handleAnimTouch(int x, int y) {
  int startX = 95, startY = 42, cellSize = 13;
  if (inRect(x, y, startX, startY, 12 * cellSize, 12 * cellSize)) {
    int c = (x - startX) / cellSize, r = (y - startY) / cellSize;
    if (c >= 0 && c < 12 && r >= 0 && r < 12) { animCanvas[r][c] = !animCanvas[r][c]; saveAnimFrame(currentAnimFrame); drawAnimScreen(); }
    return;
  }
  if (inRect(x, y, 15, 30, 40, 15) && animScrollOffset > 0) { animScrollOffset--; drawAnimScreen(); return; }
  if (inRect(x, y, 15, 195, 40, 15) && animScrollOffset + 5 < totalAnimFrames + 1) { animScrollOffset++; drawAnimScreen(); return; }
  for (int i = 0; i < 5; i++) {
    int idx = i + animScrollOffset, by = 42 + i * 32;
    if (inRect(x, y, 10, by, 50, 28)) {
      if (idx < totalAnimFrames) { currentAnimFrame = idx; loadAnimFrame(currentAnimFrame); drawAnimScreen(); return; }
      if (idx == totalAnimFrames && storageReady) {
        memset(animCanvas, 0, sizeof(animCanvas));
        currentAnimFrame = totalAnimFrames;
        if (saveAnimFrame(currentAnimFrame)) { totalAnimFrames++; drawAnimScreen(); }
        return;
      }
    }
  }
  if (inRect(x, y, 235, 70, 75, 36)) { homePage = 1; showMenu(); return; }
  if (inRect(x, y, 235, 120, 75, 38)) { isPlayingAnim = !isPlayingAnim; drawAnimScreen(); return; }
  if (inRect(x, y, 235, 170, 75, 38)) { memset(animCanvas, 0, sizeof(animCanvas)); saveAnimFrame(currentAnimFrame); drawAnimScreen(); return; }
}

// ================= MINECRAFT & OYUN MANTIĞI =================
void updateMobs() {
  bool changed = false;
  for (int x = 1; x < WORLD_W - 1; x++) {
    for (int y = 0; y < WORLD_H; y++) {
      uint8_t b = world[y][x];
      if (b == M_COW || b == M_VILLAGER) {
        int dir = random(0, 3);
        if (dir > 0) {
          int nx = x + (dir == 1 ? -1 : 1);
          if (nx > 0 && nx < WORLD_W && world[y][nx] == B_AIR) {
            world[y][nx] = b;
            world[y][x] = B_AIR;
            changed = true;
          }
        }
      }
    }
  }
  if (changed && state == ST_PLAY) render();
}

void updateFallingBlocks() {
  bool changed = false;
  for (int x = 0; x < WORLD_W; x++) {
    for (int y = WORLD_H - 2; y >= 0; y--) {
      if (world[y][x] == B_SAND && world[y + 1][x] == B_AIR) {
        world[y + 1][x] = B_SAND;
        world[y][x] = B_AIR;
        changed = true;
      }
    }
  }
  if (changed && state == ST_PLAY) render();
}

bool inRect(int x, int y, int rx, int ry, int rw, int rh) {
  return x >= rx && x <= rx + rw && y >= ry && y <= ry + rh;
}

void ctext(const char* s, int cx, int y, int size, uint16_t fg, uint16_t bg) {
  lcd.setTextSize(size);
  lcd.setTextColor(fg, bg);
  lcd.setCursor(cx - (int)strlen(s) * 3 * size, y);
  lcd.print(s);
}

const char* getItemName(uint8_t b) {
  switch (b) {
    case B_DIRT:      return "Toprak";
    case B_STONE:     return "Tas";
    case B_WOOD:      return "Odun";
    case B_PLANKS:    return "Tahta";
    case B_SAND:      return "Kum";
    case B_COAL:      return "Komur";
    case B_IRON:      return "Demir";
    case B_DIAMOND:   return "Elmas";
    default:          return "Esya";
  }
}

void updateActiveItems() {
  activeItemCount = 0;
  for (int i = 0; i < 17; i++) {
    uint8_t item = allItems[i];
    if (creative || inv[item] > 0) {
      activeItems[activeItemCount++] = item;
    }
  }
  if (activeItemCount == 0) {
    activeItems[0] = B_WOOD;
    activeItemCount = 1;
  }
  if (sel >= activeItemCount) sel = activeItemCount - 1;
}

void startGame(bool cr) {
  creative = cr;
  flying = false;
  COL_SKY = C565(135, 206, 250);
  hp = 10;
  mode = 0;
  sel = 0;
  jumpLeft = 0;
  fallCount = 0;
  lastJumpTap = 0;
  mineX = mineY = -1;
  mineHits = 0;

  for (int i = 0; i < 35; i++) inv[i] = 0;
  if (creative) {
    for (int i = 0; i < 35; i++) inv[i] = 99;
  } else {
    inv[B_WOOD] = 5;
  }

  world = overworldData;
  generateWorld();
  px = overworldX;
  py = overworldY;

  state = ST_PLAY;
  camX = camY = -1;
  lastTick = lastRegen = millis();

  lcd.fillScreen(TFT_BLACK);
  drawButtons();
  drawHotbar();
  render();
}

void generateWorld() {
  world = overworldData;
  int h = 42;

  for (int x = 0; x < WORLD_W; x++) {
    int r = random(0, 6);
    if (r == 0) h--;
    else if (r == 1) h++;
    h = constrain(h, 36, 46);

    bool sandy = (h >= 45);

    for (int y = 0; y < WORLD_H; y++) {
      if (y < h) {
        world[y][x] = B_AIR;
      } else if (y == WORLD_H - 1) {
        world[y][x] = B_BEDROCK;
      } else if (y == h) {
        world[y][x] = sandy ? B_SAND : B_GRASS;
      } else if (y < h + 4) {
        world[y][x] = sandy ? B_SAND : B_DIRT;
      } else {
        int oreRand = random(0, 15);
        if (oreRand == 0 && y > h + 10) world[y][x] = B_DIAMOND;
        else if (oreRand <= 2 && y > h + 6) world[y][x] = B_IRON;
        else if (oreRand <= 4) world[y][x] = B_COAL;
        else world[y][x] = B_STONE;
      }
    }
  }

  for (int x = 6; x < WORLD_W - 6; x += 8) {
    int groundY = 0;
    while (groundY < WORLD_H && world[groundY][x] != B_GRASS) {
      groundY++;
    }

    if (groundY > 5 && groundY < WORLD_H - 10) {
      for (int i = 1; i <= 4; i++) {
        world[groundY - i][x] = B_WOOD;
      }
      for (int lx = x - 2; lx <= x + 2; lx++) {
        for (int ly = groundY - 7; ly <= groundY - 5; ly++) {
          if (lx >= 0 && lx < WORLD_W && ly >= 0 && world[ly][lx] == B_AIR) {
            world[ly][lx] = B_LEAVES;
          }
        }
      }
    }
  }

  overworldX = WORLD_W / 2;
  overworldY = 0;
  while (overworldY + 2 < WORLD_H && !solid(overworldX, overworldY + 2)) overworldY++;
  px = overworldX;
  py = overworldY;
}

bool solid(int x, int y) {
  if (x < 0 || x >= WORLD_W) return true;
  if (y < 0) return true;
  if (y >= WORLD_H) return true;
  uint8_t b = world[y][x];
  return (b != B_AIR && b != B_DOOR_OPEN && b != M_COW && b != M_VILLAGER);
}

bool freeCell(int x, int y) {
  return !solid(x, y);
}

void movePlayer(int dir) {
  int nx = px + dir;
  if (freeCell(nx, py) && freeCell(nx, py + 1)) {
    px = nx;
  }
  else if (!flying && freeCell(nx, py - 1) && freeCell(nx, py) && freeCell(px, py - 1)) {
    px = nx;
    py--;
  }
  else return;
  render();
}

void flyMove(int dy) {
  if (dy < 0) {
    if (!freeCell(px, py - 1)) return;
    py--;
  } else {
    if (!freeCell(px, py + 2)) return;
    py++;
  }
  render();
}

void physicsTick() {
  if (creative && flying) {
    fallCount = 0;
    jumpLeft = 0;
    return;
  }
  bool changed = false;
  if (jumpLeft > 0) {
    if (freeCell(px, py - 1)) {
      py--;
      changed = true;
    }
    jumpLeft--;
    fallCount = 0;
  }
  else if (freeCell(px, py + 2)) {
    py++;
    fallCount++;
    changed = true;
  }
  else {
    if (fallCount > 3) damage(fallCount - 3);
    fallCount = 0;
  }
  if (changed && state == ST_PLAY) render();
}

void damage(int n) {
  if (creative) return;
  hp -= n;
  lastRegen = millis();
  if (hp <= 0) {
    hp = 0;
    die();
  } else if (state == ST_PLAY) drawHud();
}

void die() {
  state = ST_DEAD;
  deadTime = millis();
  lcd.fillRoundRect(40, 70, 240, 90, 10, TFT_RED);
  lcd.drawRoundRect(40, 70, 240, 90, 10, TFT_WHITE);
  ctext("OLDUN!", 160, 85, 3, TFT_WHITE, TFT_RED);
  ctext("Devam icin dokun", 160, 125, 2, TFT_WHITE, TFT_RED);
}

void collect(uint8_t b) {
  if (creative) return;
  switch (b) {
    case B_GRASS:
    case B_DIRT:       if (inv[B_DIRT] < 99) inv[B_DIRT]++; break;
    case B_STONE:      if (inv[B_STONE] < 99) inv[B_STONE]++; break;
    case B_SAND:       if (inv[B_SAND] < 99) inv[B_SAND]++; break;
    case B_COAL:       if (inv[B_COAL] < 99) inv[B_COAL]++; break;
    case B_IRON:       if (inv[B_IRON] < 99) inv[B_IRON]++; break;
    case B_DIAMOND:    if (inv[B_DIAMOND] < 99) inv[B_DIAMOND]++; break;
    default: break;
  }
}

void worldTap(int x, int y) {
  int tx = camX + x / TS;
  int ty = camY + y / TS;
  if (tx < 0 || tx >= WORLD_W || ty < 0 || ty >= WORLD_H) return;
  if (abs(tx - px) > 4 || abs(ty - py) > 4) return;

  if (world[ty][tx] == B_CRAFT) {
    showCraftingMenu();
    return;
  }

  if (mode == 1 && (world[ty][tx] == B_DOOR || world[ty][tx] == B_DOOR_OPEN)) {
    if (world[ty][tx] == B_DOOR) world[ty][tx] = B_DOOR_OPEN;
    else world[ty][tx] = B_DOOR;
    render();
    return;
  }

  if (mode == 0) {
    uint8_t b = world[ty][tx];
    if (b == B_AIR || b == B_BEDROCK || b == M_COW || b == M_VILLAGER) return;
    if (creative) {
      world[ty][tx] = B_AIR;
    } else {
      if (mineX == tx && mineY == ty) mineHits++;
      else { mineX = tx; mineY = ty; mineHits = 1; }
      if (mineHits >= hardness[b]) {
        collect(b);
        world[ty][tx] = B_AIR;
        mineX = mineY = -1;
        mineHits = 0;
      }
    }
  } else {
    int b = activeItems[sel];
    if (b == 0 || world[ty][tx] != B_AIR) return;
    if (tx == px && (ty == py || ty == py + 1)) return;
    if (!creative && inv[b] == 0) return;
    world[ty][tx] = b;
    if (!creative) inv[b]--;
  }
  drawHotbar();
  render();
}

void drawTile(int code, int x, int y) {
  int hits = code / 100;
  int base = code % 100;

  switch (base) {
    case B_AIR:
      lcd.fillRect(x, y, TS, TS, COL_SKY);
      break;

    case B_GRASS:
      lcd.fillRect(x, y, TS, TS, C565(120, 85, 55));
      fr(x, y, 0, 0, 16, 5, C565(115, 185, 65));
      fr(x, y, 2, 5, 3, 2, C565(115, 185, 65));
      fr(x, y, 9, 5, 4, 2, C565(115, 185, 65));
      break;

    case B_DIRT:
      lcd.fillRect(x, y, TS, TS, C565(120, 85, 55));
      fr(x, y, 2, 3, 3, 3, C565(95, 65, 40));
      fr(x, y, 9, 9, 4, 3, C565(140, 100, 70));
      break;

    case B_STONE:
      lcd.fillRect(x, y, TS, TS, C565(125, 125, 125));
      fr(x, y, 1, 2, 4, 3, C565(100, 100, 100));
      fr(x, y, 10, 8, 4, 4, C565(150, 150, 150));
      break;

    case B_WOOD:
      lcd.fillRect(x, y, TS, TS, C565(95, 70, 42));
      fr(x, y, 3, 0, 3, 16, C565(65, 45, 25));
      fr(x, y, 10, 0, 3, 16, C565(65, 45, 25));
      break;

    case B_LEAVES:
      lcd.fillRect(x, y, TS, TS, C565(45, 105, 45));
      fr(x, y, 2, 2, 4, 4, C565(30, 80, 30));
      fr(x, y, 9, 8, 5, 4, C565(65, 140, 65));
      break;

    case B_PLANKS:
    case B_VILLAGE:
      lcd.fillRect(x, y, TS, TS, C565(175, 138, 88));
      fr(x, y, 0, 7, 16, 1, C565(120, 92, 55));
      break;

    case B_SAND:
      lcd.fillRect(x, y, TS, TS, C565(210, 200, 145));
      fr(x, y, 3, 4, 3, 3, C565(180, 170, 120));
      break;

    case B_GLASS:
      lcd.fillRect(x, y, TS, TS, C565(210, 235, 245));
      lcd.drawRect(x, y, TS, TS, TFT_WHITE);
      break;

    case B_COAL:
      lcd.fillRect(x, y, TS, TS, C565(125, 125, 125));
      fr(x, y, 3, 3, 10, 10, TFT_BLACK);
      break;

    case B_IRON:
      lcd.fillRect(x, y, TS, TS, C565(125, 125, 125));
      fr(x, y, 3, 3, 10, 10, C565(190, 155, 120));
      break;

    case B_DIAMOND:
      lcd.fillRect(x, y, TS, TS, C565(125, 125, 125));
      fr(x, y, 4, 4, 8, 8, C565(0, 200, 200));
      break;

    case B_BEDROCK:
      lcd.fillRect(x, y, TS, TS, C565(30, 30, 30));
      fr(x, y, 2, 2, 4, 4, C565(50, 50, 50));
      break;

    case P_HEAD:
      lcd.fillRect(x, y, TS, TS, COL_SKY);
      fr(x, y, 3, 2, 10, 12, C565(215, 160, 120));
      fr(x, y, 3, 2, 10, 3, C565(75, 45, 20));    
      fr(x, y, 5, 7, 2, 2, TFT_BLACK);              
      fr(x, y, 9, 7, 2, 2, TFT_BLACK);
      break;

    case P_BODY:
      lcd.fillRect(x, y, TS, TS, COL_SKY);
      fr(x, y, 3, 0, 10, 9, C565(0, 120, 175));    
      fr(x, y, 3, 9, 4, 7, C565(45, 45, 115));    
      fr(x, y, 9, 9, 4, 7, C565(45, 45, 115));
      break;

    case M_COW:
      lcd.fillRect(x, y, TS, TS, COL_SKY);
      fr(x, y, 2, 4, 12, 10, C565(90, 60, 40));    
      fr(x, y, 4, 6, 4, 3, TFT_WHITE);              
      fr(x, y, 10, 9, 3, 3, TFT_WHITE);            
      fr(x, y, 6, 3, 4, 3, C565(210, 180, 140));    
      break;

    case M_VILLAGER:
      lcd.fillRect(x, y, TS, TS, COL_SKY);
      fr(x, y, 4, 2, 8, 14, C565(100, 70, 40));    
      fr(x, y, 6, 5, 4, 5, C565(220, 180, 140));  
      fr(x, y, 7, 7, 2, 3, C565(180, 140, 100));  
      break;
  }

  if (hits > 0) {
    if (hits == 1) {
      lcd.drawPixel(x + 8, y + 8, TFT_BLACK);
      lcd.drawPixel(x + 9, y + 9, TFT_BLACK);
    }
    else if (hits == 2) {
      lcd.drawLine(x + 4, y + 4, x + 20, y + 20, TFT_BLACK);
      lcd.drawPixel(x + 6, y + 14, TFT_BLACK);
    }
    else if (hits >= 3) {
      lcd.drawLine(x + 2, y + 2, x + 24, y + 24, TFT_BLACK);
      lcd.drawLine(x + 24, y + 2, x + 2, y + 24, TFT_BLACK);
      lcd.drawRect(x + 8, y + 8, 12, 12, TFT_BLACK);
    }
  }
}

void drawItemIcon(int code, int x, int y, int boxSize) {
  lcd.fillRect(x, y, boxSize, boxSize, C565(50, 50, 60));
  int s8= boxSize / 8;

  switch (code) {
    case B_DIRT:      lcd.fillRect(x, y, boxSize, boxSize, C565(120, 85, 55)); break;
    case B_STONE:     lcd.fillRect(x, y, boxSize, boxSize, C565(125, 125, 125)); break;
    case B_WOOD:      lcd.fillRect(x, y, boxSize, boxSize, C565(95, 70, 42)); break;
    case B_PLANKS:    lcd.fillRect(x, y, boxSize, boxSize, C565(175, 138, 88)); break;
    case B_SAND:      lcd.fillRect(x, y, boxSize, boxSize, C565(210, 200, 145)); break;
    case B_COAL:      lcd.fillRect(x + s8, y + s8, s8*6, s8*6, TFT_BLACK); break;
    case B_IRON:      lcd.fillRect(x + s8, y + s8, s8*6, s8*6, C565(190, 155, 120)); break;
    case B_DIAMOND:   lcd.fillRect(x + s8, y + s8, s8*6, s8*6, C565(0, 200, 200)); break;
    case B_GOLD_BLOCK:lcd.fillRect(x, y, boxSize, boxSize, C565(255, 215, 0)); break;
    case B_DIAMOND_BLK: lcd.fillRect(x, y, boxSize, boxSize, C565(0, 220, 220)); break;
    case B_BOOKSHELF: lcd.fillRect(x, y, boxSize, boxSize, C565(110, 75, 35)); break;
    case B_CHEST:     lcd.fillRect(x, y, boxSize, boxSize, C565(130, 95, 50)); break;
    case B_TORCH:     lcd.fillRect(x + s8*3, y + s8*2, s8*2, s8*5, TFT_YELLOW); break;
    case B_CRAFT:     lcd.fillRect(x, y, boxSize, boxSize, C565(175, 138, 88)); break;
    case B_PICKAXE:
      lcd.fillRect(x + s8, y + s8, s8*6, s8*2, C565(125, 125, 125));
      break;
    case B_SWORD:    
      lcd.fillRect(x + s8*3, y + s8, s8*2, s8*5, TFT_LIGHTGREY);
      lcd.fillRect(x + s8*2, y + s8*5, s8*4, s8, C565(120, 80, 45));
      break;
    case B_GLASS:     lcd.fillRect(x, y, boxSize, boxSize, C565(210, 235, 245)); break;
    case B_DOOR:      lcd.fillRect(x + s8*2, y, s8*4, boxSize, C565(120, 80, 45)); break;
    default: break;
  }
  lcd.drawRect(x, y, boxSize, boxSize, TFT_WHITE);
}

int cellCode(int wx, int wy) {
  if (wx == px && wy == py) return P_HEAD;
  if (wx == px && wy == py + 1) return P_BODY;
  int c = world[wy][wx];
  if (c != B_AIR && wx == mineX && wy == mineY && mineHits > 0) c += 100 * mineHits;
  return c;
}

void render() {
  int newCamX = constrain(px - VW / 2, 0, WORLD_W - VW);
  int newCamY = constrain(py - VH / 2, 0, WORLD_H - VH);
  if (newCamX != camX || newCamY != camY) {
    camX = newCamX;
    camY = newCamY;
    for (int r = 0; r < VH; r++)
      for (int c = 0; c < VW; c++)
        shown[r][c] = -1;
  }
  lcd.startWrite();
  for (int r = 0; r < VH; r++) {
    for (int c = 0; c < VW; c++) {
      int code = cellCode(camX + c, camY + r);
      if (code != shown[r][c]) {
        shown[r][c] = code;
        drawTile(code, c * TS, r * TS);
      }
    }
  }
  lcd.endWrite();
  drawHud();
}

void drawHud() {
  lcd.fillRoundRect(2, 2, 55, 14, 3, TFT_MAROON);
  lcd.drawRoundRect(2, 2, 55, 14, 3, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(6, 5);
  lcd.print("MENU");

  if (creative) {
    lcd.fillRoundRect(60, 2, 60, 14, 3, TFT_BLACK);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_GREEN, TFT_BLACK);
    lcd.setCursor(62, 5);
    lcd.print("YARATICI");
  } else {
    lcd.fillRoundRect(60, 2, 45, 14, 3, TFT_DARKGREEN);
    lcd.drawRoundRect(60, 2, 45, 14, 3, TFT_WHITE);
    lcd.setTextSize(1);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
    lcd.setCursor(64, 5);
    lcd.print("CRAFT");

    for (int i = 0; i < 10; i++) {
      uint16_t col = (i < hp) ? TFT_RED : TFT_DARKGREY;
      lcd.fillRect(108 + i * 8, 5, 6, 8, col);
      lcd.drawRect(108 + i * 8, 5, 6, 8, TFT_BLACK);
    }
  }

  lcd.fillRect(190, 2, 85, 14, TFT_BLACK);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, TFT_BLACK);
  lcd.setCursor(195, 5);
  if (activeItemCount > 0 && sel < activeItemCount) {
    lcd.print(getItemName(activeItems[sel]));
  } else {
    lcd.print("Bos");
  }
}

void drawHotbar() {
  updateActiveItems();
  lcd.startWrite();
  for (int i = 0; i < 10; i++) {
    int y = (int)(i * HB_H);
    bool s = (i == sel);
    uint16_t bg = s ? TFT_DARKGREEN : C565(50, 50, 60);

    lcd.fillRect(HB_X, y, HB_W, (int)HB_H, bg);
    lcd.drawRect(HB_X, y, HB_W, (int)HB_H, TFT_BLACK);

    if (i < activeItemCount) {
      if (s) {
        lcd.drawRect(HB_X + 1, y + 1, HB_W - 2, (int)HB_H - 2, TFT_YELLOW);
      }
      int b = activeItems[i];
      drawItemIcon(b, HB_X + 2, y + 2, 15);

      lcd.setTextSize(1);
      lcd.setTextColor(TFT_WHITE, bg);
      if (creative) {
        lcd.setCursor(HB_X + 20, y + 5);
        lcd.print("INF");
      } else {
        char buf[8];
        snprintf(buf, sizeof(buf), "%d", (int)inv[b]);
        lcd.setCursor(HB_X + 20, y + 5);
        lcd.print(buf);
      }
    }
  }
  lcd.endWrite();
  drawHud();
}

void showCraftingMenu() {
  state = ST_CRAFT;
  lcd.fillScreen(C565(30, 30, 35));
 
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("CRAFTING MASASI", 190, 8, 1, TFT_YELLOW, C565(60, 60, 70));
 
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  drawCraftingScreen();
}

void drawCraftingScreen() {
  lcd.fillRoundRect(40, 50, 240, 140, 8, C565(45, 45, 55));
  lcd.drawRoundRect(40, 50, 240, 140, 8, TFT_WHITE);

  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, C565(45, 45, 55));
  lcd.setCursor(60, 70);
  lcd.print("Odun -> 4 Tahta Donustur");

  lcd.fillRoundRect(70, 105, 180, 40, 6, TFT_DARKGREEN);
  lcd.drawRoundRect(70, 105, 180, 40, 6, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN);
  lcd.setCursor(95, 120);
  lcd.print("URET (1 Odun -> 4 Tahta)");
}

int numButtons() { return (creative && flying) ? 5 : 4; }
int slotId(int slot) {
  if (creative && flying) {
    const int ids[5] = {BTN_LEFT, BTN_RIGHT, BTN_JUMP, BTN_DOWN, BTN_MODE};
    return ids[slot];
  }
  const int ids[4] = {BTN_LEFT, BTN_RIGHT, BTN_JUMP, BTN_MODE};
  return ids[slot];
}
int slotW() { return (creative && flying) ? 60 : 72; }
int slotX(int slot) { return 4 + slot * ((creative && flying) ? 63 : 79); }
int hitButton(int x, int y) {
  if (y < UI_Y - 2) return -1;
  for (int s = 0; s < numButtons(); s++) {
    if (x >= slotX(s) - 3 && x <= slotX(s) + slotW() + 3) return slotId(s);
  }
  return -1;
}

void drawButton(int slot) {
  int id = slotId(slot);
  int x = slotX(slot), y = UI_Y + 2, w = slotW(), h = 40;
  uint16_t bg = TFT_DARKGREY;
  if (id == BTN_MODE) bg = (mode == 0) ? TFT_MAROON : TFT_DARKGREEN;
  if (creative && flying && (id == BTN_JUMP || id == BTN_DOWN)) bg = TFT_BLUE;

  lcd.fillRoundRect(x, y, w, h, 6, bg);
  lcd.drawRoundRect(x, y, w, h, 6, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, bg);

  if (id == BTN_MODE) {
    lcd.setTextSize(2);
    lcd.setCursor(x + (w - 36) / 2, y + 12);
    lcd.print(mode == 0 ? "KAZ" : "KOY");
  } else if (creative && flying && id == BTN_DOWN) {
    lcd.setTextSize(3);
    lcd.setCursor(x + (w - 18) / 2, y + 8);
    lcd.print("v");
  } else {
    lcd.setTextSize(3);
    lcd.setCursor(x + (w - 18) / 2, y + 8);
    lcd.print(id == BTN_RIGHT ? ">" : (id == BTN_JUMP ? "^" : "<"));
  }
}

void drawButtons() {
  lcd.fillRect(0, UI_Y - 1, 320, 240 - (UI_Y - 1), TFT_BLACK);
  for (int s = 0; s < numButtons(); s++) drawButton(s);
}

// ============================================================
// AMONG US (GEMIDEKI SAHTEKAR) - INTERAKTIF GOREVLI ESP32 ENGINE
// ============================================================
#define AU_NP   8
#define AU_NT   4
#define AU_CAF  5
#define AU_MY   20
#define AU_VIS  420

#define AU_SCALE_NUM 5
#define AU_SCALE_DEN 9

#define AX(v)       ((int)(((int)(v) - (int)au[0].x) * AU_SCALE_NUM / AU_SCALE_DEN) + 160)
#define AY_SPR(v)   ((int)(((int)(v) - (int)au[0].y) * AU_SCALE_NUM / AU_SCALE_DEN) + 80)
#define AW(v)       ((int)((int)(v) * AU_SCALE_NUM / AU_SCALE_DEN))

struct AuRect { int16_t x, y, w, h; };
struct AuP {
  float x, y, cool, wait, rep;
  bool alive, imp, doing;
  int8_t face, tgt;
  uint8_t pn, pp;
  int16_t pathX[14], pathY[14];
};
struct AuBody { float x, y; uint8_t who, sus; bool act; };

static const int16_t AU_X0[4] = {100, 900, 1700, 2500};
static const int16_t AU_Y0[3] = {100, 640, 1180};
static const uint8_t AU_LINK[16][2] = {{0,1},{1,2},{2,3},{4,5},{5,6},{6,7},{8,9},{9,10},{10,11},{0,4},{1,5},{2,6},{3,7},{5,9},{6,10},{7,11}};
static const char* const AU_RN[12] = {"Elektrik","Navigasyon","Silahlar","Kalkanlar","Depo","Kafeterya","Yonetim","Oksijen","Alt Motor","Reaktor","Guvenlik","Revir"};
static const char* const AU_RS[12] = {"ELEK","NAV","SILA","KALK","DEPO","KAFE","YONE","OKSI","MOTR","REAK","GUV","REVI"};
static const char* const AU_NAME[AU_NP] = {"Kirmizi","Mavi","Yesil","Pembe","Turuncu","Sari","Siyah","Beyaz"};
static const uint16_t AU_COL[AU_NP] = {
  C565(197,17,17), C565(19,46,209), C565(17,127,45), C565(237,84,186),
  C565(239,125,14), C565(245,245,87), C565(63,71,78), C565(214,224,240)
};

AuRect auR[28];
uint8_t auAdj[12][4], auAdjN[12];
AuP au[AU_NP];
AuBody auBody[AU_NP];

static LGFX_Sprite auSpr(&lcd);
static bool auSprInited = false;
static bool auSprReady = false;

int auBodyN = 0;
uint8_t auTaskRoom[AU_NP][AU_NT];
bool auTaskDone[AU_NP][AU_NT];
int auSub = 0;                
bool auEm = true;
int auDoing = -1;
float auTaskT = 0;
unsigned long auLast = 0, auEndT = 0, auToastUntil = 0;
char auToastBuf[40];
int auDx = 0, auDy = 0;
uint16_t auBtnSig = 0xFFFF;
int auTopSig = -1;
int8_t auVote[AU_NP];
bool auVotedMe = false;
int auMeetRep = 0, auMeetBodyRoom = -1, auEjected = -1, auLastSec = -1;
uint8_t auMeetSus = 0;
unsigned long auMeetEnd = 0, auResolveAt = 0, auSayAt = 0, auRevealAt = 0, auBackAt = 0, auDeadAt = 0;
int auSayOrd[AU_NP], auSayI = 0, auSayN = 0;
char auHdr[48];
char auLog[4][56];
uint8_t auLogWho[4];

// INTERAKTIF GOREV DEGISKENLERI
int auTaskType = 0;
int auWireSelected = -1;
bool auWireDone[4] = {false};
uint8_t auWireRightMap[4] = {2, 0, 3, 1}; // Kablo eslesme haritasi
static const uint16_t AU_WIRE_COL[4] = {TFT_RED, TFT_BLUE, TFT_YELLOW, TFT_GREEN};

char auKeypadCode[5] = "0000";
char auKeypadInput[5] = "";
int auKeypadLen = 0;

float auDownloadProgress = 0.0f;

void auInitSprite() {
  // Among Us sprite'i Paint framebuffer'inden tamamen bagimsizdir.
  // RGB565 ayirma basarisizsa once olasi kismi tahsisi temizle, sonra 8-bit dene.
  if (auSprReady) return;
  auSprReady = false;
  auSpr.setColorDepth(16);
  auSprReady = (auSpr.createSprite(320, 160) != nullptr);
  if (!auSprReady) {
    auSpr.deleteSprite();
    auSpr.setColorDepth(8);
    auSprReady = (auSpr.createSprite(320, 160) != nullptr);
  }
  if (!auSprReady) auSpr.deleteSprite();
  auSprInited = true;
}

static inline int auCX(int i) { return AU_X0[i % 4] + 260; }
static inline int auCY(int i) { return AU_Y0[i / 4] + 160; }
static inline int auStX(int i) { return auCX(i) + 170; }
static inline int auStY(int i) { return auCY(i) - 90; }
static inline float auDist(float ax, float ay, float bx, float by) {
  return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
}

void auInitMap() {
  for (int i = 0; i < 12; i++) {
    auR[i].x = AU_X0[i % 4]; auR[i].y = AU_Y0[i / 4]; auR[i].w = 520; auR[i].h = 320;
    auAdjN[i] = 0;
  }
  for (int l = 0; l < 16; l++) {
    int a = AU_LINK[l][0], b = AU_LINK[l][1];
    auAdj[a][auAdjN[a]++] = b;
    auAdj[b][auAdjN[b]++] = a;
    if (auCY(a) == auCY(b)) {
      auR[12 + l].x = auCX(a); auR[12 + l].y = auCY(a) - 60;
      auR[12 + l].w = auCX(b) - auCX(a); auR[12 + l].h = 120;
    } else {
      auR[12 + l].x = auCX(a) - 60; auR[12 + l].y = auCY(a);
      auR[12 + l].w = 120; auR[12 + l].h = auCY(b) - auCY(a);
    }
  }
}

bool auFree(float x, float y) {
  static const int8_t o[4][2] = {{-12, 14}, {12, 14}, {-12, -4}, {12, -4}};
  for (int k = 0; k < 4; k++) {
    float qx = x + o[k][0], qy = y + o[k][1];
    bool ok = false;
    for (int r = 0; r < 28 && !ok; r++)
      if (qx >= auR[r].x && qx <= auR[r].x + auR[r].w && qy >= auR[r].y && qy <= auR[r].y + auR[r].h) ok = true;
    if (!ok) return false;
  }
  return true;
}

int auCurRoom(float x, float y) {
  int b = 0; float d = 1e9;
  for (int i = 0; i < 12; i++) {
    float e = auDist(auCX(i), auCY(i), x, y);
    if (e < d) { d = e; b = i; }
  }
  return b;
}

void auRoute(int i, int room, bool useFin, int fx, int fy) {
  AuP &p = au[i];
  int a = auCurRoom(p.x, p.y);
  int prev[12];
  for (int k = 0; k < 12; k++) prev[k] = -2;
  prev[a] = -1;
  int q[12], qh = 0, qt = 0;
  q[qt++] = a;
  while (qh < qt) {
    int u = q[qh++];
    if (u == room) break;
    for (int k = 0; k < auAdjN[u]; k++) {
      int v = auAdj[u][k];
      if (prev[v] == -2) { prev[v] = u; q[qt++] = v; }
    }
  }
  int tmp[13], n = 0;
  for (int u = room; u >= 0 && n < 13; u = prev[u]) tmp[n++] = u;
  p.pn = 0; p.pp = 0;
  for (int k = n - 1; k >= 0; k--) {
    p.pathX[p.pn] = auCX(tmp[k]); p.pathY[p.pn] = auCY(tmp[k]); p.pn++;
  }
  if (!useFin) { fx = auCX(room) + random(-150, 151); fy = auCY(room) + random(-60, 91); }
  p.pathX[p.pn] = fx; p.pathY[p.pn] = fy; p.pn++;
}

void auTasks(int &done, int &total) {
  done = 0; total = 0;
  for (int i = 0; i < AU_NP; i++) {
    if (au[i].imp) continue;
    for (int k = 0; k < AU_NT; k++) { total++; if (auTaskDone[i][k]) done++; }
  }
}

bool auSeen(float x, float y) {
  return !au[0].alive || auDist(x, y, au[0].x, au[0].y) < AU_VIS;
}
bool auPOn(int i) { return i == 0 || (au[i].alive && auSeen(au[i].x, au[i].y)); }
bool auBOn(int j) { return j < auBodyN && auBody[j].act && auSeen(auBody[j].x, auBody[j].y); }

void auToast(const char* m, int ms) {
  strncpy(auToastBuf, m, 39); auToastBuf[39] = 0;
  auToastUntil = millis() + ms;
}

// HARITA VE ENTITY RENDERING
void auPaintMap() {
  auSpr.fillScreen(TFT_BLACK);
  for (int i = 12; i < 28; i++) {
    int rx = AX(auR[i].x), ry = AY_SPR(auR[i].y), rw = AW(auR[i].w) + 1, rh = AW(auR[i].h) + 1;
    if (rx + rw < 0 || rx > 320 || ry + rh < 0 || ry > 160) continue;
    auSpr.fillRect(rx, ry, rw, rh, C565(60, 66, 78));
  }
  for (int i = 0; i < 12; i++) {
    int rx = AX(auR[i].x), ry = AY_SPR(auR[i].y), rw = AW(auR[i].w), rh = AW(auR[i].h);
    if (rx + rw < 0 || rx > 320 || ry + rh < 0 || ry > 160) continue;
   
    uint16_t c = C565(78 + (i * 9) % 30, 86 + (i * 5) % 24, 100 + (i * 7) % 30);
    auSpr.fillRect(rx, ry, rw, rh, c);
    auSpr.setTextSize(1);
    auSpr.setTextColor(C565(210, 215, 225), c);
    auSpr.setCursor(rx + 5, ry + 5);
    auSpr.print(AU_RS[i]);
  }
  int cx = AX(auCX(AU_CAF)), cy = AY_SPR(auCY(AU_CAF));
  if (cx >= -15 && cx <= 335 && cy >= -15 && cy <= 175) {
    auSpr.fillCircle(cx, cy, 6, TFT_RED);
    auSpr.drawCircle(cx, cy, 6, TFT_BLACK);
  }
  for (int t = 0; t < AU_NT; t++) {
    if (auTaskDone[0][t] || au[0].imp) continue;
    int r = auTaskRoom[0][t];
    int sx = AX(auStX(r)), sy = AY_SPR(auStY(r));
    if (sx >= -5 && sx <= 325 && sy >= -5 && sy <= 165) {
      auSpr.fillRect(sx - 3, sy - 5, 6, 8, TFT_YELLOW);
      auSpr.drawPixel(sx, sy + 4, TFT_YELLOW);
    }
  }
}

void auDrawPlayer(int i) {
  int sx = AX(au[i].x), sy = AY_SPR(au[i].y);
  if (sx < -25 || sx > 345 || sy < -25 || sy > 185) return;
 
  uint16_t color = AU_COL[i];
  int f = au[i].face;

  int bx = (f > 0) ? (sx - 11) : (sx + 5);
  auSpr.fillRoundRect(bx, sy - 7, 6, 12, 2, color);
  auSpr.drawRoundRect(bx, sy - 7, 6, 12, 2, TFT_BLACK);

  auSpr.fillRect(sx - 6, sy + 5, 5, 7, color);
  auSpr.fillRect(sx + 1, sy + 5, 5, 7, color);
  auSpr.drawRect(sx - 6, sy + 5, 5, 7, TFT_BLACK);
  auSpr.drawRect(sx + 1, sy + 5, 5, 7, TFT_BLACK);

  auSpr.fillRoundRect(sx - 8, sy - 10, 16, 16, 5, color);
  auSpr.drawRoundRect(sx - 8, sy - 10, 16, 16, 5, TFT_BLACK);

  int vx = (f > 0) ? (sx - 1) : (sx - 9);
  auSpr.fillRoundRect(vx, sy - 8, 10, 7, 3, C565(170, 230, 242));
  auSpr.drawRoundRect(vx, sy - 8, 10, 7, 3, TFT_BLACK);
  auSpr.drawPixel(vx + 2, sy - 7, TFT_WHITE);

  if (i == 0) {
    auSpr.fillTriangle(sx, sy - 16, sx - 4, sy - 21, sx + 4, sy - 21, TFT_WHITE);
  } else if (au[0].imp && au[i].imp) {
    auSpr.fillTriangle(sx, sy - 16, sx - 4, sy - 21, sx + 4, sy - 21, TFT_RED);
  }
}

void auDrawBody(int j) {
  int sx = AX(auBody[j].x), sy = AY_SPR(auBody[j].y);
  if (sx < -25 || sx > 345 || sy < -25 || sy > 185) return;
  uint16_t col = AU_COL[auBody[j].who];
  auSpr.fillRoundRect(sx - 10, sy, 20, 8, 3, col);
  auSpr.drawRoundRect(sx - 10, sy, 20, 8, 3, TFT_BLACK);
  auSpr.fillRect(sx - 2, sy - 7, 5, 7, TFT_WHITE);
  auSpr.drawRect(sx - 2, sy - 7, 5, 7, TFT_BLACK);
  auSpr.fillCircle(sx - 2, sy - 7, 2, TFT_WHITE);
  auSpr.fillCircle(sx + 2, sy - 7, 2, TFT_WHITE);
}

void auDrawEnts() {
  for (int j = 0; j < AU_NP; j++) if (auBOn(j)) auDrawBody(j);
  for (int i = 1; i < AU_NP; i++) if (auPOn(i)) auDrawPlayer(i);
  auDrawPlayer(0);
}

void auDrawTop(int done, int total) {
  uint16_t bg = C565(40, 42, 52);
  lcd.fillRect(0, 0, 320, AU_MY, bg);
  lcd.fillRoundRect(2, 2, 40, 16, 3, TFT_MAROON);
  lcd.drawRoundRect(2, 2, 40, 16, 3, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(8, 6);
  lcd.print("GERI");
  if (millis() < auToastUntil) {
    lcd.setTextColor(TFT_YELLOW, bg); lcd.setCursor(48, 6); lcd.print(auToastBuf);
  } else if (auDoing >= 0) {
    lcd.setTextColor(TFT_WHITE, bg); lcd.setCursor(48, 6); lcd.print("GOREV YAPILIYOR...");
  } else {
    lcd.setTextColor(au[0].imp ? TFT_RED : TFT_CYAN, bg);
    lcd.setCursor(48, 6);
    lcd.print(au[0].imp ? "SAHTEKAR" : "MURETTEBAT");
    if (!au[0].alive) lcd.print(" (HAYALET)");
  }
  lcd.drawRect(222, 5, 94, 10, TFT_WHITE);
  int w = total ? (int)(92L * done / total) : 0;
  lcd.fillRect(223, 6, w, 8, TFT_GREEN);
}

int auNearTask() {
  if (au[0].imp) return -1;
  for (int k = 0; k < AU_NT; k++) {
    if (auTaskDone[0][k]) continue;
    int r = auTaskRoom[0][k];
    if (auDist(auStX(r), auStY(r), au[0].x, au[0].y) < 90) return k;
  }
  return -1;
}
bool auNearEm() {
  return au[0].alive && auEm && auDist(auCX(AU_CAF), auCY(AU_CAF), au[0].x, au[0].y) < 130;
}
int auNearBody() {
  for (int j = 0; j < auBodyN; j++)
    if (auBody[j].act && auDist(auBody[j].x, auBody[j].y, au[0].x, au[0].y) < 130) return j;
  return -1;
}
int auNearVic() {
  int best = -1; float bd = 100;
  for (int i = 1; i < AU_NP; i++) {
    if (!au[i].alive || au[i].imp) continue;
    float d = auDist(au[i].x, au[i].y, au[0].x, au[0].y);
    if (d < bd) { bd = d; best = i; }
  }
  return best;
}

uint16_t auBtnSigNow() {
  AuP &m = au[0];
  uint16_t s = 0;
  int nt = auNearTask();
  bool em = (nt < 0) && auNearEm();
  if (nt >= 0 || em) s |= 1;
  if (em) s |= 2;
  if (m.alive && auNearBody() >= 0) s |= 4;
  if (m.imp) {
    s |= 16;
    if (m.alive && m.cool <= 0 && auNearVic() > 0) s |= 8;
    int c = m.cool > 0 ? (int)ceilf(m.cool) : 0;
    if (c > 63) c = 63;
    s |= (c << 5);
  }
  return s;
}

void auActBtn(int x, const char* l1, const char* l2, bool en, uint16_t col) {
  uint16_t bg = en ? col : C565(48, 50, 58);
  lcd.fillRoundRect(x, 180, 42, 56, 6, bg);
  lcd.drawRoundRect(x, 180, 42, 56, 6, en ? TFT_WHITE : TFT_DARKGREY);
  lcd.setTextSize(1);
  lcd.setTextColor(en ? TFT_WHITE : TFT_LIGHTGREY, bg);
  lcd.setCursor(x + 21 - (int)strlen(l1) * 3, 198);
  lcd.print(l1);
  if (l2[0]) { lcd.setCursor(x + 21 - (int)strlen(l2) * 3, 210); lcd.print(l2); }
}

void auDrawActs(uint16_t s) {
  bool emg = s & 2;
  auActBtn(178, emg ? "ACIL" : "KULLAN", emg ? "TOPL." : "", s & 1, C565(40, 160, 80));
  auActBtn(223, "BILDIR", "", s & 4, C565(220, 140, 30));
  if (s & 16) {
    char b[8]; int c = (s >> 5) & 63;
    if (c > 0) snprintf(b, sizeof(b), "%ds", c); else b[0] = 0;
    auActBtn(268, "OLDUR", b, s & 8, C565(200, 40, 40));
  } else {
    auActBtn(268, "", "", false, TFT_BLACK);
  }
}

void auDrawBtns() {
  lcd.fillRect(0, 178, 320, 62, TFT_BLACK);
  const char* sym[4] = {"<", "^", "v", ">"};
  int mx[4] = {4, 48, 92, 136};
  for (int k = 0; k < 4; k++) {
    uint16_t bg = C565(60, 64, 80);
    lcd.fillRoundRect(mx[k], 180, 40, 56, 6, bg);
    lcd.drawRoundRect(mx[k], 180, 40, 56, 6, TFT_WHITE);
    ctext(sym[k], mx[k] + 20, 196, 3, TFT_WHITE, bg);
  }
  auBtnSig = auBtnSigNow();
  auDrawActs(auBtnSig);
}

void auFullRedraw() {
  lcd.fillScreen(TFT_BLACK);
  if (!auSprReady) {
    // Visible diagnostic instead of a completely black Among Us screen.
    lcd.fillRect(0, 0, 320, 240, C565(18, 22, 32));
    ctext("AMONG US", 160, 55, 2, TFT_WHITE, C565(18, 22, 32));
    ctext("GRAFIK BELLEGI AYRILAMADI", 160, 100, 1, TFT_YELLOW, C565(18, 22, 32));
    ctext("GERI: ustteki tus", 160, 130, 1, TFT_LIGHTGREY, C565(18, 22, 32));
    lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
    lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
    lcd.setCursor(20, 10); lcd.print("GERI");
    return;
  }
  auPaintMap();
  auDrawEnts();
  auSpr.pushSprite(0, AU_MY);
  int d, t; auTasks(d, t);
  auTopSig = -1;
  auDrawTop(d, t);
  auDrawBtns();
}

// ============================================================
// INTERAKTIF GOREV EKRANLARI & MANTIĞI
// ============================================================
void auStartTaskMiniGame(int taskIdx) {
  auDoing = taskIdx;
  auTaskType = taskIdx % 3; // 3 Farklı mini oyun
  auSub = 6; // Gorev Mini-Game Sub-State
 
  if (auTaskType == 0) { // KABLO BAGLAMA
    auWireSelected = -1;
    for (int i = 0; i < 4; i++) auWireDone[i] = false;
    // Sag kablolari benzersiz karistir (Fisher-Yates).
    // Boylece her renk sag tarafta tam olarak bir kez bulunur.
    for (int i = 0; i < 4; i++) {
      auWireRightMap[i] = i;
    }
    for (int i = 3; i > 0; i--) {
      int j = random(i + 1); // 0..i
      uint8_t temp = auWireRightMap[i];
      auWireRightMap[i] = auWireRightMap[j];
      auWireRightMap[j] = temp;
    }
  } else if (auTaskType == 1) { // SIFRE GIRME
    for (int i = 0; i < 4; i++) auKeypadCode[i] = '0' + random(1, 10);
    auKeypadCode[4] = 0;
    auKeypadInput[0] = 0;
    auKeypadLen = 0;
  } else if (auTaskType == 2) { // VERI INDIRME
    auDownloadProgress = 0.0f;
  }
}

void auDrawTaskUI() {
  lcd.fillScreen(C565(20, 24, 35));
  // Ust Baslik
  lcd.fillRect(0, 0, 320, 28, C565(40, 48, 65));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, C565(40, 48, 65));
  lcd.setCursor(10, 10);
 
  // Cıkıs Butonu
  lcd.fillRoundRect(260, 3, 55, 22, 4, TFT_MAROON);
  lcd.drawRoundRect(260, 3, 55, 22, 4, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(272, 10);
  lcd.print("KAPAT");

  if (auTaskType == 0) { // KABLOLAR UI
    lcd.setTextColor(TFT_YELLOW, C565(40, 48, 65));
    lcd.setCursor(10, 10); lcd.print("GOREV: KABLOLARI BAGLA");

    for (int i = 0; i < 4; i++) {
      int y = 45 + i * 45;
      // Sol Soketler
      uint16_t c1 = AU_WIRE_COL[i];
      lcd.fillRoundRect(15, y, 40, 28, 4, c1);
      lcd.drawRoundRect(15, y, 40, 28, 4, (auWireSelected == i) ? TFT_WHITE : TFT_BLACK);

      // Sag Soketler
      uint16_t c2 = AU_WIRE_COL[auWireRightMap[i]];
      lcd.fillRoundRect(265, y, 40, 28, 4, c2);
      lcd.drawRoundRect(265, y, 40, 28, 4, TFT_BLACK);

      // Tamamlanmıs Kablo Çizgileri
      if (auWireDone[i]) {
        int ry = 45;
        for (int r = 0; r < 4; r++) if (auWireRightMap[r] == i) ry += r * 45;
        lcd.drawLine(55, y + 14, 265, ry + 14, c1);
        lcd.drawLine(55, y + 15, 265, ry + 15, c1);
      }
    }
  } else if (auTaskType == 1) { // SIFRE UI
    lcd.setTextColor(TFT_YELLOW, C565(40, 48, 65));
    lcd.setCursor(10, 10); lcd.print("GOREV: SIFREYI GIR");

    // Sifre Ekranı
    lcd.fillRect(80, 36, 160, 32, TFT_BLACK);
    lcd.drawRect(80, 36, 160, 32, TFT_GREEN);
    lcd.setTextSize(2);
    lcd.setTextColor(TFT_RED, TFT_BLACK);
    lcd.setCursor(90, 44); lcd.print("KOD:");
    lcd.setTextColor(TFT_GREEN, TFT_BLACK);
    lcd.print(auKeypadCode);

    // Girilen Sifre
    lcd.setCursor(190, 44);
    lcd.setTextColor(TFT_CYAN, TFT_BLACK);
    lcd.print(auKeypadInput);

    // Tuş Takımı (1-9)
    lcd.setTextSize(2);
    for (int i = 0; i < 9; i++) {
      int bx = 95 + (i % 3) * 45;
      int by = 78 + (i / 3) * 48;
      lcd.fillRoundRect(bx, by, 40, 42, 5, C565(60, 70, 90));
      lcd.drawRoundRect(bx, by, 40, 42, 5, TFT_WHITE);
      lcd.setTextColor(TFT_WHITE, C565(60, 70, 90));
      lcd.setCursor(bx + 14, by + 12);
      lcd.print(i + 1);
    }
  } else if (auTaskType == 2) { // INDIRME UI
    lcd.setTextColor(TFT_YELLOW, C565(40, 48, 65));
    lcd.setCursor(10, 10); lcd.print("GOREV: VERI YUKLEME");

    // Yükleme Butonu
    lcd.fillRoundRect(80, 50, 160, 60, 10, C565(0, 120, 220));
    lcd.drawRoundRect(80, 50, 160, 60, 10, TFT_WHITE);
    ctext("BASILI TUT", 160, 75, 2, TFT_WHITE, C565(0, 120, 220));

    // Progress Bar
    lcd.drawRect(30, 145, 260, 25, TFT_WHITE);
    int pw = (int)(256.0f * (auDownloadProgress / 100.0f));
    if (pw > 256) pw = 256;
    lcd.fillRect(32, 147, pw, 21, TFT_GREEN);

    char pb[16]; snprintf(pb, sizeof(pb), "%%%d", (int)auDownloadProgress);
    ctext(pb, 160, 185, 2, TFT_YELLOW, C565(20, 24, 35));
  }
}

void auTaskLoop(bool touching, bool newPress, int x, int y) {
  // Kapat / Çıkış
  if (newPress && inRect(x, y, 260, 3, 55, 22)) {
    auDoing = -1;
    auSub = 1;
    auFullRedraw();
    return;
  }

  bool completed = false;

  if (auTaskType == 0) { // KABLOLAR MANTIK
    if (newPress) {
      // Sol Kablo Secimi
      for (int i = 0; i < 4; i++) {
        if (inRect(x, y, 15, 45 + i * 45, 40, 28)) {
          auWireSelected = i;
          auDrawTaskUI();
          break;
        }
      }
      // Sag Kablo Secimi VE Baglama
      if (auWireSelected >= 0) {
        for (int j = 0; j < 4; j++) {
          if (inRect(x, y, 265, 45 + j * 45, 40, 28)) {
            if (auWireRightMap[j] == auWireSelected) {
              auWireDone[auWireSelected] = true;
              auWireSelected = -1;
              auDrawTaskUI();
            }
            break;
          }
        }
      }
    }
    // Hepsini kontrol et
    completed = auWireDone[0] && auWireDone[1] && auWireDone[2] && auWireDone[3];

  } else if (auTaskType == 1) { // SIFRE MANTIK
    if (newPress) {
      for (int i = 0; i < 9; i++) {
        int bx = 95 + (i % 3) * 45;
        int by = 78 + (i / 3) * 48;
        if (inRect(x, y, bx, by, 40, 42)) {
          if (auKeypadLen < 4) {
            auKeypadInput[auKeypadLen++] = '1' + i;
            auKeypadInput[auKeypadLen] = 0;
            auDrawTaskUI();
            if (auKeypadLen == 4) {
              if (strcmp(auKeypadInput, auKeypadCode) == 0) {
                completed = true;
              } else {
                auKeypadLen = 0;
                auKeypadInput[0] = 0;
                auToast("HATALI KOD!", 1000);
                auDrawTaskUI();
              }
            }
          }
          break;
        }
      }
    }
  } else if (auTaskType == 2) { // INDIRME MANTIK
    if (touching && inRect(x, y, 80, 50, 160, 60)) {
      auDownloadProgress += 2.5f;
      if (auDownloadProgress >= 100.0f) {
        auDownloadProgress = 100.0f;
        completed = true;
      }
      auDrawTaskUI();
    }
  }

  // Gorev Bittiğinde
  if (completed) {
    auTaskDone[0][auDoing] = true;
    auDoing = -1;
    auSub = 1;
    auToast("Gorev Tamamlandi!", 2000);
    auCheckWin();
    if (auSub == 1) auFullRedraw();
  }
}

// ---------- OYUN MANTIĞI ----------
void auEnd(int w) {
  if (auSub == 5) return;
  auSub = 5; auEndT = millis(); auDoing = -1;
  bool win = (w == 1) != au[0].imp;
  lcd.fillScreen(C565(10, 12, 20));
  ctext(win ? "ZAFER" : "YENILGI", 160, 40, 4, win ? TFT_CYAN : TFT_RED, C565(10, 12, 20));
  ctext(w == 1 ? "Murettebat kazandi!" : "Sahtekarlar kazandi!", 160, 100, 2, TFT_WHITE, C565(10, 12, 20));
  char b[64]; strcpy(b, "Sahtekarlar: ");
  bool first = true;
  for (int i = 0; i < AU_NP; i++) if (au[i].imp) {
    if (!first) strcat(b, ", ");
    strcat(b, AU_NAME[i]); first = false;
  }
  ctext(b, 160, 140, 1, TFT_RED, C565(10, 12, 20));
  ctext("Devam icin dokun", 160, 200, 1, TFT_LIGHTGREY, C565(10, 12, 20));
}

void auCheckWin() {
  if (auSub == 5) return;
  int c = 0, im = 0;
  for (int i = 0; i < AU_NP; i++) if (au[i].alive) { if (au[i].imp) im++; else c++; }
  int d, t; auTasks(d, t);
  if (im == 0) auEnd(1);
  else if (im >= c) auEnd(2);
  else if (d >= t) auEnd(1);
}

void auKill(int k, int v) {
  AuP &V = au[v];
  V.alive = false; V.pn = V.pp = 0;
  AuBody &b = auBody[auBodyN++];
  b.x = V.x; b.y = V.y; b.who = v; b.act = true; b.sus = 0;
  for (int o = 0; o < AU_NP; o++)
    if (o != v && au[o].alive && auDist(au[o].x, au[o].y, V.x, V.y) < 340) b.sus |= (1 << o);
  au[k].x = V.x; au[k].y = V.y; au[k].cool = 22; au[k].pn = au[k].pp = 0;
  if (v == 0) { auToast("OLDURULDUN! Hayaletsin", 3000); auDoing = -1; }
  auCheckWin();
}

void auTryKill(int k) {
  AuP &K = au[k];
  int v = -1;
  for (int o = 0; o < AU_NP; o++)
    if (o != k && au[o].alive && !au[o].imp && auDist(au[o].x, au[o].y, K.x, K.y) < 90) { v = o; break; }
  if (v < 0) return;
  for (int o = 0; o < AU_NP; o++)
    if (o != k && o != v && au[o].alive && auDist(au[o].x, au[o].y, K.x, K.y) < 300) return;
  auKill(k, v);
}

void auStep(int i, float dt) {
  AuP &p = au[i];
  float tx = p.pathX[p.pp], ty = p.pathY[p.pp], dx = tx - p.x, dy = ty - p.y;
  float d = sqrtf(dx * dx + dy * dy), s = 200 * dt;
  if (d <= s) {
    p.x = tx; p.y = ty; p.pp++;
    if (p.pp >= p.pn && p.tgt < 0) p.wait = random(10, 31) / 10.0f;
  } else {
    p.x += dx / d * s; p.y += dy / d * s;
    if (fabsf(dx) > 2) p.face = dx > 0 ? 1 : -1;
  }
}

void auThink(int i) {
  AuP &p = au[i];
  if (!p.imp) {
    int t = -1;
    for (int k = 0; k < AU_NT; k++) if (!auTaskDone[i][k]) { t = k; break; }
    if (t >= 0) {
      if (p.tgt == t) { p.doing = true; p.wait = random(20, 41) / 10.0f; return; }
      p.tgt = t;
      int r = auTaskRoom[i][t];
      auRoute(i, r, true, auStX(r), auStY(r));
      return;
    }
  } else if (p.cool <= 0 && random(100) < 60) {
    int list[AU_NP], n = 0;
    for (int o = 0; o < AU_NP; o++) if (au[o].alive && !au[o].imp) list[n++] = o;
    if (n > 0) {
      int v = list[random(n)];
      auRoute(i, auCurRoom(au[v].x, au[v].y), false, 0, 0);
      return;
    }
  }
  auRoute(i, random(12), false, 0, 0);
}

// ---------- TOPLANTI ----------
void auDrawLog() {
  uint16_t bg = C565(18, 20, 30);
  lcd.fillRect(0, 166, 320, 74, bg);
  lcd.setTextSize(1);
  for (int k = 0; k < 4; k++) {
    if (!auLog[k][0]) continue;
    lcd.fillRect(2, 170 + k * 12, 3, 8, AU_COL[auLogWho[k]]);
    lcd.setTextColor(TFT_WHITE, bg);
    lcd.setCursor(8, 170 + k * 12);
    lcd.print(auLog[k]);
  }
  lcd.setTextColor(TFT_YELLOW, bg);
  lcd.setCursor(6, 226);
  if (auSub == 2 && au[0].alive && !auVotedMe) lcd.print("Birine dokun = OY VER");
  else if (auSub == 2 && au[0].alive) lcd.print("Oyun verildi, bekleniyor...");
  else if (auSub == 3) lcd.print("Oylar sayildi...");
}

void auSay(int who, const char* msg) {
  for (int k = 0; k < 3; k++) { strcpy(auLog[k], auLog[k + 1]); auLogWho[k] = auLogWho[k + 1]; }
  snprintf(auLog[3], sizeof(auLog[3]), "%s: %s", AU_NAME[who], msg);
  auLogWho[3] = who;
  auDrawLog();
}

void auDrawMeeting(bool reveal) {
  uint16_t bg = C565(18, 20, 30);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, 320, 22, C565(60, 60, 70));
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_YELLOW, C565(60, 60, 70));
  lcd.setCursor(6, 7);
  lcd.print(reveal ? "Oylar sayildi" : auHdr);
  int cnt[9] = {0};
  if (reveal) for (int i = 0; i < AU_NP; i++) {
    if (auVote[i] >= 0) cnt[auVote[i]]++;
    else if (auVote[i] == -1) cnt[8]++;
  }
  for (int i = 0; i < 9; i++) {
    int x = 8 + (i % 3) * 104, y = 26 + (i / 3) * 46;
    bool al = (i == 8) ? true : au[i].alive;
    uint16_t cbg = (i == 8) ? TFT_NAVY : (al ? C565(45, 48, 62) : C565(28, 28, 34));
    bool mine = auVotedMe && ((i < 8 && auVote[0] == i) || (i == 8 && auVote[0] == -1));
    lcd.fillRoundRect(x, y, 100, 42, 5, cbg);
    lcd.drawRoundRect(x, y, 100, 42, 5, mine ? TFT_YELLOW : TFT_DARKGREY);
    lcd.setTextSize(1);
    if (i < 8) {
      lcd.fillRect(x + 6, y + 8, 14, 14, AU_COL[i]);
      lcd.drawRect(x + 6, y + 8, 14, 14, TFT_BLACK);
      lcd.setTextColor(al ? TFT_WHITE : TFT_DARKGREY, cbg);
      lcd.setCursor(x + 26, y + 6);
      lcd.print(AU_NAME[i]);
      lcd.setCursor(x + 26, y + 18);
      if (!al) lcd.print("OLU");
      else if (i == 0) lcd.print("(Sen)");
    } else {
      lcd.setTextColor(TFT_WHITE, cbg);
      lcd.setCursor(x + 22, y + 6);
      lcd.print("PAS GEC");
    }
    if (reveal && al) {
      lcd.setTextColor(TFT_GREEN, cbg);
      lcd.setCursor(x + 26, y + 31);
      lcd.printf("Oy:%d", cnt[i]);
    }
  }
  auDrawLog();
}

void auBotSay(int i) {
  char buf[56];
  int r = random(100);
  if (i == auMeetRep && auMeetBodyRoom >= 0) {
    snprintf(buf, sizeof(buf), "Cesedi %s odasinda buldum!", AU_RN[auMeetBodyRoom]);
  } else if (au[i].imp) {
    int list[AU_NP], n = 0;
    for (int o = 0; o < AU_NP; o++) if (o != i && au[o].alive && !au[o].imp) list[n++] = o;
    int v = n ? list[random(n)] : 0;
    if (r < 40) snprintf(buf, sizeof(buf), "%s supheli, bana kacamak baktu.", AU_NAME[v]);
    else if (r < 75) snprintf(buf, sizeof(buf), "Ben %s'daydim, gorev yapiyordum.", AU_RN[random(12)]);
    else snprintf(buf, sizeof(buf), "%s sahtekar bence!", AU_NAME[v]);
  } else {
    int sl[AU_NP], sn = 0, ol[AU_NP], on = 0;
    for (int o = 0; o < AU_NP; o++) {
      if (o == i || !au[o].alive) continue;
      ol[on++] = o;
      if (auMeetSus & (1 << o)) sl[sn++] = o;
    }
    if (sn > 0 && r < 60) snprintf(buf, sizeof(buf), "Cesedin yakininda %s vardi!", AU_NAME[sl[random(sn)]]);
    else if (r < 75) snprintf(buf, sizeof(buf), "Kimseyi gormedim.");
    else if (r < 90) snprintf(buf, sizeof(buf), "Ben %s'daydim, gorev yapiyordum.", AU_RN[random(12)]);
    else snprintf(buf, sizeof(buf), "%s bana supheli geldi.", on ? AU_NAME[ol[random(on)]] : "Kimse");
  }
  auSay(i, buf);
}

void auStartMeeting(int rep, int bi) {
  auMeetRep = rep;
  auMeetSus = bi >= 0 ? auBody[bi].sus : 0;
  auMeetBodyRoom = bi >= 0 ? auCurRoom(auBody[bi].x, auBody[bi].y) : -1;
  if (bi >= 0) snprintf(auHdr, sizeof(auHdr), "%s cesedi buldu!", AU_NAME[rep]);
  else snprintf(auHdr, sizeof(auHdr), "ACIL TOPLANTI - %s", AU_NAME[rep]);
  auSub = 2; auDoing = -1; auDx = auDy = 0;
  for (int i = 0; i < AU_NP; i++) {
    AuP &p = au[i];
    float a = i * 6.2832f / AU_NP;
    p.x = auCX(AU_CAF) + cosf(a) * 90; p.y = auCY(AU_CAF) + sinf(a) * 55;
    p.pn = p.pp = 0; p.wait = 0; p.tgt = -1; p.doing = false; p.rep = 0;
    if (p.cool < 10) p.cool = 10;
    auVote[i] = -2;
    auBody[i].act = false;
  }
  auBodyN = 0;
  auVotedMe = false; auResolveAt = 0;
  unsigned long now = millis();
  auMeetEnd = now + 25000; auDeadAt = now + 6000; auSayAt = now + 900; auSayI = 0; auLastSec = -1;
  int n = 0;
  for (int i = 1; i < AU_NP; i++) if (au[i].alive) auSayOrd[n++] = i;
  for (int i = n - 1; i > 0; i--) { int j = random(i + 1); int t = auSayOrd[i]; auSayOrd[i] = auSayOrd[j]; auSayOrd[j] = t; }
  auSayN = n < 4 ? n : 4;
  if (rep > 0) {
    for (int i = 0; i < n; i++) if (auSayOrd[i] == rep) { int t = auSayOrd[0]; auSayOrd[0] = rep; auSayOrd[i] = t; break; }
    if (auSayN == 0) auSayN = 1;
  }
  for (int k = 0; k < 4; k++) auLog[k][0] = 0;
  auDrawMeeting(false);
}

void auResolve() {
  auSub = 3; auRevealAt = millis() + 3500;
  for (int i = 1; i < AU_NP; i++) {
    if (!au[i].alive) { auVote[i] = -3; continue; }
    int c = -1, r = random(100);
    int list[AU_NP], n = 0;
    if (au[i].imp) {
      if (r < 70) { for (int o = 0; o < AU_NP; o++) if (au[o].alive && !au[o].imp) list[n++] = o; if (n) c = list[random(n)]; }
    } else {
      if (auMeetSus && r < 55) {
        for (int o = 0; o < AU_NP; o++) if (o != i && au[o].alive && (auMeetSus & (1 << o))) list[n++] = o;
        if (n) c = list[random(n)];
      } else if (r > 80) {
        for (int o = 0; o < AU_NP; o++) if (o != i && au[o].alive) list[n++] = o;
        if (n) c = list[random(n)];
      }
    }
    auVote[i] = c;
  }
  if (!au[0].alive) auVote[0] = -3;
  else if (!auVotedMe) { auVote[0] = -1; }
  int cnt[9] = {0};
  for (int i = 0; i < AU_NP; i++) {
    if (auVote[i] >= 0) cnt[auVote[i]]++;
    else if (auVote[i] == -1) cnt[8]++;
  }
  int best = -1, bc = 0, ties = 0;
  for (int k = 0; k < 9; k++) {
    if (cnt[k] > bc) { bc = cnt[k]; best = k; ties = 0; }
    else if (cnt[k] == bc && bc > 0) ties++;
  }
  auEjected = (!ties && best >= 0 && best < 8) ? best : -1;
  auDrawMeeting(true);
}

void auShowEject() {
  auSub = 4; auBackAt = millis() + 3500;
  uint16_t bg = TFT_BLACK;
  lcd.fillScreen(bg);
  if (auEjected >= 0) {
    au[auEjected].alive = false;
    ctext(AU_NAME[auEjected], 160, 60, 3, AU_COL[auEjected] == C565(63,71,78) ? TFT_LIGHTGREY : AU_COL[auEjected], bg);
    ctext(au[auEjected].imp ? "sahtekardi." : "sahtekar degildi.", 160, 110, 2, TFT_WHITE, bg);
    int left = 0;
    for (int i = 0; i < AU_NP; i++) if (au[i].alive && au[i].imp) left++;
    char b[32]; snprintf(b, sizeof(b), "%d sahtekar kaldi", left);
    ctext(b, 160, 160, 1, TFT_LIGHTGREY, bg);
  } else {
    ctext("Kimse atilmadi.", 160, 100, 2, TFT_WHITE, bg);
  }
}

void auBackToPlay() {
  auSub = 1; auLast = millis();
  auFullRedraw();
  auCheckWin();
}

void auUpdBot(int i, float dt) {
  AuP &p = au[i];
  if (!p.alive) return;
  p.cool -= dt;
  if (p.wait > 0) {
    p.wait -= dt;
    if (p.wait <= 0 && p.doing) {
      auTaskDone[i][p.tgt >= 0 ? p.tgt : 0] = true;
      p.doing = false; p.tgt = -1;
      auCheckWin();
      if (auSub != 1) return;
    }
  }
  else if (p.pp < p.pn) auStep(i, dt);
  else auThink(i);
  if (!p.imp) {
    int b = -1;
    for (int j = 0; j < auBodyN; j++)
      if (auBody[j].act && auDist(auBody[j].x, auBody[j].y, p.x, p.y) < 210) { b = j; break; }
    if (b >= 0) { p.rep += dt; if (p.rep > 0.8f) { auStartMeeting(i, b); return; } }
    else p.rep = 0;
  } else if (p.cool <= 0) auTryKill(i);
}

// OYUN DÖNGÜSÜ
void auFrame(float dt) {
  AuP &m = au[0];
  m.cool -= dt;
  for (int i = 1; i < AU_NP; i++) { auUpdBot(i, dt); if (auSub != 1) return; }
 
  if (auDx || auDy) {
    float l = sqrtf((float)(auDx * auDx + auDy * auDy));
    float dx = auDx / l, dy = auDy / l, s = (m.alive ? 230.0f : 280.0f) * dt;
    if (auFree(m.x + dx * s, m.y)) m.x += dx * s;
    if (auFree(m.x, m.y + dy * s)) m.y += dy * s;
    if (dx != 0) m.face = dx > 0 ? 1 : -1;
  }
 
  auPaintMap();
  auDrawEnts();
  auSpr.pushSprite(0, AU_MY);
 
  int d, t; auTasks(d, t);
  int sig = d * 1000 + ((millis() < auToastUntil) ? 1 : 0);
  if (sig != auTopSig) { auTopSig = sig; auDrawTop(d, t); }
  uint16_t bs = auBtnSigNow();
  if (bs != auBtnSig) { auBtnSig = bs; auDrawActs(bs); }
}

void auNewGame(int choice) {
  for (int i = 0; i < AU_NP; i++) {
    AuP &p = au[i];
    float a = i * 6.2832f / AU_NP;
    p.x = auCX(AU_CAF) + cosf(a) * 90; p.y = auCY(AU_CAF) + sinf(a) * 55;
    p.alive = true; p.imp = false; p.face = 1; p.cool = 15; p.wait = random(0, 20) / 10.0f; p.rep = 0;
    p.pn = p.pp = 0; p.tgt = -1; p.doing = false;
    int rl[12];
    for (int k = 0; k < 12; k++) rl[k] = k;
    for (int k = 11; k > 0; k--) { int j = random(k + 1); int t = rl[k]; rl[k] = rl[j]; rl[j] = t; }
    for (int k = 0; k < AU_NT; k++) { auTaskRoom[i][k] = rl[k]; auTaskDone[i][k] = false; }
  }
  int ord[AU_NP];
  for (int i = 0; i < AU_NP; i++) ord[i] = i;
  for (int i = AU_NP - 1; i > 0; i--) { int j = random(i + 1); int t = ord[i]; ord[i] = ord[j]; ord[j] = t; }
  int idx = 0;
  for (int i = 0; i < AU_NP; i++) if (ord[i] == 0) idx = i;
  if (choice == 1) { int t = ord[0]; ord[0] = ord[idx]; ord[idx] = t; }
  else if (choice == 2 && idx < 2) { int t = ord[2]; ord[2] = ord[idx]; ord[idx] = t; }
  au[ord[0]].imp = true; au[ord[1]].imp = true;
  auBodyN = 0;
  for (int j = 0; j < AU_NP; j++) auBody[j].act = false;
  auEm = true; auDoing = -1; auDx = auDy = 0; auSub = 1; auToastUntil = 0;
  auFullRedraw();
  auToast(au[0].imp ? "Sen SAHTEKARSIN!" : "Sen MURETTEBATSIN", 3500);
  auLast = millis();
}

void auShowSelect() {
  auSub = 0;
  uint16_t bg = C565(10, 12, 20);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("GEMIDEKI SAHTEKAR", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");
  const char* l[3] = {"RASTGELE ROL", "SAHTEKAR OL", "MURETTEBAT OL"};
  uint16_t c[3] = {C565(60, 120, 180), C565(180, 40, 40), C565(40, 140, 90)};
  for (int i = 0; i < 3; i++) {
    lcd.fillRoundRect(40, 50 + i * 55, 240, 44, 8, c[i]);
    lcd.drawRoundRect(40, 50 + i * 55, 240, 44, 8, TFT_WHITE);
    ctext(l[i], 160, 66 + i * 55, 2, TFT_WHITE, c[i]);
  }
}

void showAmongUs() {
  state = ST_AMONG;
  auInitSprite();
  auInitMap();
  auShowSelect();
}

void amongLoop(bool touching, bool newPress, int x, int y) {
  unsigned long now = millis();
  if (auSub == 1 && !auSprReady) {
    if (newPress && inRect(x, y, 10, 4, 55, 24)) auShowSelect();
    return;
  }
  if (auSub == 0) {
    if (newPress) {
      if (inRect(x, y, 10, 4, 55, 24)) { homePage = 1; showMenu(); return; }
      for (int i = 0; i < 3; i++) if (inRect(x, y, 40, 50 + i * 55, 240, 44)) { auNewGame(i); return; }
    }
    return;
  }
  if (auSub == 5) {
    if (newPress && now - auEndT > 700) auShowSelect();
    return;
  }
  if (auSub == 6) { // Gorev Mini-Game Modu
    auTaskLoop(touching, newPress, x, y);
    return;
  }
  if (auSub == 2) {
    if (newPress && au[0].alive && !auVotedMe) {
      for (int i = 0; i < 9; i++) {
        if (i < 8 && !au[i].alive) continue;
        if (inRect(x, y, 8 + (i % 3) * 104, 26 + (i / 3) * 46, 100, 42)) {
          auVote[0] = (i == 8) ? -1 : i;
          auVotedMe = true; auResolveAt = now + 2200;
          auDrawMeeting(false);
          break;
        }
      }
    }
    if (now >= auSayAt && auSayI < auSayN) { auBotSay(auSayOrd[auSayI++]); auSayAt = now + 1700; }
    int sec = (auMeetEnd > now) ? (int)((auMeetEnd - now) / 1000) : 0;
    if (sec != auLastSec) {
      auLastSec = sec;
      lcd.fillRect(250, 0, 70, 22, C565(60, 60, 70));
      lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(60, 60, 70));
      lcd.setCursor(256, 7); lcd.printf("Sure:%d", sec);
    }
    if ((auVotedMe && now >= auResolveAt) || now >= auMeetEnd || (!au[0].alive && now >= auDeadAt)) auResolve();
    return;
  }
  if (auSub == 3) { if (now >= auRevealAt) auShowEject(); return; }
  if (auSub == 4) { if (now >= auBackAt) auBackToPlay(); return; }

  // ---- OYUN İÇİ DOKUNMA ----
  if (newPress) {
    if (inRect(x, y, 2, 2, 40, 16)) { homePage = 1; showMenu(); return; }
    if (y >= 176) {
      if (x >= 176 && x < 221) {
        int t = auNearTask();
        if (t >= 0) {
          auStartTaskMiniGame(t);
          auDrawTaskUI();
          return;
        } else if (auNearEm()) {
          auEm = false;
          auStartMeeting(0, -1);
          return;
        }
      } else if (x >= 221 && x < 266) {
        int b = auNearBody();
        if (au[0].alive && b >= 0) { auStartMeeting(0, b); return; }
      } else if (x >= 266) {
        if (au[0].imp && au[0].alive && au[0].cool <= 0) {
          int v = auNearVic();
          if (v > 0) { auKill(0, v); if (auSub != 1) return; }
        }
      }
    }
  }
  auDx = auDy = 0;
  if (touching && y >= 176) {
    if (x < 46) auDx = -1;
    else if (x < 90) auDy = -1;
    else if (x < 134) auDy = 1;
    else if (x < 176) auDx = 1;
  }
  if (now - auLast < 30) return;
  float dt = (now - auLast) / 1000.0f;
  if (dt > 0.1f) dt = 0.1f;
  auLast = now;
  auFrame(dt);
}
// ============================================================
// GOOGLE DINOZOR
// ============================================================
#define DN_GY  190
#define DN_X   40
#define DN_BG  0xFFFF
#define DN_FG  C565(83, 83, 83)

struct DnObs { float x; int w, h; bool act; };
DnObs dnObs[3];
float dnY = 0, dnV = 0, dnSpeed = 230, dnDist = 0, dnNextGap = 300, dnScoreF = 0;
int dnScore = 0, dnHi = 0, dnPrevTop = 0, dnShownScore = -1;
bool dnOver = false;
unsigned long dnLast = 0, dnOverT = 0;

void dnDrawDino(int x, int t, int legs, bool air) {
  uint16_t c = DN_FG;
  lcd.fillRect(x + 10, t, 12, 10, c);
  lcd.fillRect(x + 17, t + 2, 2, 2, DN_BG);
  lcd.fillRect(x + 4, t + 9, 14, 10, c);
  lcd.fillRect(x, t + 10, 5, 5, c);
  lcd.fillRect(x + 17, t + 14, 4, 2, c);
  int lh = air ? 5 : (legs ? 5 : 2), rh = air ? 5 : (legs ? 2 : 5);
  lcd.fillRect(x + 6, t + 19, 4, lh, c);
  lcd.fillRect(x + 12, t + 19, 4, rh, c);
}

void dnCactus(int x, int h, int n) {
  uint16_t c = C565(60, 110, 60);
  int top = DN_GY - h;
  for (int k = 0; k < n; k++) {
    int cx = x + k * 16;
    lcd.fillRect(cx + 5, top, 6, h, c);
    lcd.fillRect(cx + 1, top + h / 2, 5, 3, c);
    lcd.fillRect(cx + 1, top + h / 2 - 6, 3, 9, c);
    lcd.fillRect(cx + 10, top + h / 3, 5, 3, c);
    lcd.fillRect(cx + 12, top + h / 3 - 6, 3, 9, c);
  }
}

void dnDrawScore() {
  lcd.fillRect(150, 40, 170, 20, DN_BG);
  lcd.setTextSize(2);
  lcd.setTextColor(DN_FG, DN_BG);
  lcd.setCursor(150, 44);
  lcd.printf("HI %05d %05d", dnHi, dnScore);
  dnShownScore = dnScore;
}

void dnReset() {
  dnY = 0; dnV = 0; dnSpeed = 230; dnDist = 0; dnNextGap = 300; dnScoreF = 0;
  dnScore = 0; dnOver = false;
  for (int i = 0; i < 3; i++) dnObs[i].act = false;
  lcd.fillScreen(DN_BG);
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("DINOZOR", 195, 8, 1, TFT_YELLOW, C565(60, 60, 70));
  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");
  lcd.drawFastHLine(0, DN_GY, 320, DN_FG);
  dnPrevTop = DN_GY - 24;
  dnDrawDino(DN_X, dnPrevTop, 0, false);
  dnDrawScore();
  dnLast = millis();
}

void showDino() {
  state = ST_DINO;
  dnHi = preferences.getInt("dnhi", 0);
  dnReset();
}

void dinoLoop(bool touching, bool newPress, int x, int y) {
  if (newPress && inRect(x, y, 10, 4, 55, 24)) { homePage = 1; showMenu(); return; }
  if (dnOver) {
    if (newPress && millis() - dnOverT > 400) dnReset();
    return;
  }
  if (touching && y > 32 && dnY <= 0.0f && dnV <= 0.0f) dnV = 640;

  unsigned long now = millis();
  if (now - dnLast < 20) return;
  float dt = (now - dnLast) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f;
  dnLast = now;

  dnSpeed += 6 * dt; if (dnSpeed > 520) dnSpeed = 520;
  dnScoreF += dnSpeed * dt / 12.0f;
  dnScore = (int)dnScoreF;
  if (dnY > 0 || dnV > 0) {
    dnV -= 2300 * dt; dnY += dnV * dt;
    if (dnY <= 0) { dnY = 0; dnV = 0; }
  }

  // eskileri sil
  lcd.fillRect(DN_X - 2, dnPrevTop - 1, 28, 26, DN_BG);
  for (int i = 0; i < 3; i++) if (dnObs[i].act)
    lcd.fillRect((int)dnObs[i].x - 1, DN_GY - dnObs[i].h - 1, dnObs[i].w + 2, dnObs[i].h + 1, DN_BG);

  // engelleri hareket ettir
  dnDist += dnSpeed * dt;
  for (int i = 0; i < 3; i++) if (dnObs[i].act) {
    dnObs[i].x -= dnSpeed * dt;
    if (dnObs[i].x + dnObs[i].w < 0) dnObs[i].act = false;
  }
  if (dnDist >= dnNextGap) {
    for (int i = 0; i < 3; i++) if (!dnObs[i].act) {
      int n = random(1, 4);
      dnObs[i].x = 320; dnObs[i].w = n * 16; dnObs[i].h = random(24, 37); dnObs[i].act = true;
      dnDist = 0; dnNextGap = random(260, 480) + dnSpeed * 0.35f;
      break;
    }
  }

  // ciz
  for (int i = 0; i < 3; i++) if (dnObs[i].act) dnCactus((int)dnObs[i].x, dnObs[i].h, dnObs[i].w / 16);
  int top = DN_GY - 24 - (int)dnY;
  dnDrawDino(DN_X, top, (now / 100) % 2, dnY > 0);
  dnPrevTop = top;
  lcd.drawFastHLine(0, DN_GY, 320, DN_FG);

  // carpisma
  int dx0 = DN_X + 4, dx1 = DN_X + 20, dyT = top + 3, dyB = top + 24;
  for (int i = 0; i < 3; i++) if (dnObs[i].act) {
    int ox0 = (int)dnObs[i].x + 2, ox1 = (int)dnObs[i].x + dnObs[i].w - 2;
    int oyT = DN_GY - dnObs[i].h + 2, oyB = DN_GY;
    if (dx1 > ox0 && dx0 < ox1 && dyB > oyT && dyT < oyB) {
      dnOver = true; dnOverT = millis();
      if (dnScore > dnHi) { dnHi = dnScore; preferences.putInt("dnhi", dnHi); }
      dnDrawScore();
      lcd.fillRoundRect(70, 90, 180, 60, 8, C565(60, 60, 70));
      lcd.drawRoundRect(70, 90, 180, 60, 8, DN_FG);
      ctext("GAME OVER", 160, 100, 2, TFT_WHITE, C565(60, 60, 70));
      ctext("Tekrar icin dokun", 160, 130, 1, TFT_LIGHTGREY, C565(60, 60, 70));
      return;
    }
  }
  if (dnScore != dnShownScore) dnDrawScore();
}// ============================================================
// SISE CEVIRME (BOTTLE FLIP)
// ============================================================
int btlState = 0; // 0: Su Ayari, 1: Guc Ayari, 2: Havada, 3: Yerde
float btlWater = 0.0f; // 0'dan baslar (0-100)
float btlPower = 0.0f; // 0'dan baslar (0-100)
float btlX = 160.0f, btlY = 160.0f;
float btlVx = 0, btlVy = 0, btlVa = 0;
float btlAngle = 0;
int btlScore = 0;
unsigned long btlLast = 0;
LGFX_Sprite btlSpr(&lcd);
bool btlSprInited = false;
bool btlPowerDir = true; // Guc artiyor mu azaliyor mu?

void initBtlSpr() {
  if (!btlSprInited) {
    btlSpr.setColorDepth(16);
    btlSpr.createSprite(40, 90);
    btlSpr.setPivot(20, 45); // Tam ortadan donme merkezi
    btlSprInited = true;
  }
}

void updateBtlSpr() {
  btlSpr.fillSprite(TFT_BLACK); // Siyah transparan renk
  // Kapak
  btlSpr.fillRoundRect(13, 2, 14, 8, 2, TFT_RED);
  // Bogaz
  btlSpr.fillRect(16, 10, 8, 10, C565(180, 200, 220));
  // Sise Govdesi Disi
  btlSpr.fillRoundRect(5, 20, 30, 68, 6, C565(180, 200, 220));
  btlSpr.drawRoundRect(5, 20, 30, 68, 6, TFT_WHITE);
  // Icerisindeki Su (Miktara gore)
  if (btlWater > 0) {
    int wH = (int)(64.0f * (btlWater / 100.0f));
    btlSpr.fillRoundRect(7, 86 - wH, 26, wH, 4, TFT_BLUE);
  }
}

void drawBottleUI() {
  lcd.fillScreen(C565(40, 50, 60));
  lcd.fillRect(0, 0, 320, 32, C565(60, 60, 70));
  ctext("SISE CEVIRME", 160, 8, 1, TFT_YELLOW, C565(60, 60, 70));

  lcd.fillRoundRect(10, 4, 55, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(10, 4, 55, 24, 4, TFT_WHITE);
  lcd.setTextSize(1);
  lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(20, 10);
  lcd.print("GERI");

  lcd.setTextColor(TFT_GREEN, C565(60, 60, 70));
  lcd.setCursor(250, 10);
  lcd.printf("Skor: %d", btlScore);

  // Zemin Cizgisi
  lcd.drawFastHLine(0, 205, 320, TFT_WHITE);
  lcd.fillRect(0, 206, 320, 34, C565(80, 60, 40));

  if (btlState == 0 || btlState == 1) {
    // AYAR BUTONLARI VE BAR
    lcd.fillRoundRect(20, 40, 130, 45, 8, TFT_DARKGREEN);
    lcd.drawRoundRect(20, 40, 130, 45, 8, TFT_WHITE);
    ctext("BASILI TUT", 85, 48, 1, TFT_WHITE, TFT_DARKGREEN);
    ctext(btlState == 0 ? "SU KOY" : "GUC VER", 85, 65, 2, TFT_WHITE, TFT_DARKGREEN);

    lcd.fillRoundRect(170, 40, 130, 45, 8, btlState == 0 ? TFT_NAVY : TFT_RED);
    lcd.drawRoundRect(170, 40, 130, 45, 8, TFT_WHITE);
    ctext(btlState == 0 ? "TMM" : "FIRLAT", 235, 55, 2, TFT_WHITE, btlState == 0 ? TFT_NAVY : TFT_RED);
  } 
  else if (btlState == 3) {
    // YERDE (SONUC)
    lcd.setTextSize(2);
    if (btlAngle == 0) {
      lcd.setTextColor(TFT_GREEN, C565(40, 50, 60));
      lcd.setCursor(100, 80);
      lcd.print("MUKEMMEL!");
    } else {
      lcd.setTextColor(TFT_RED, C565(40, 50, 60));
      lcd.setCursor(120, 80);
      lcd.print("DUSTU!");
    }
    lcd.fillRoundRect(100, 120, 120, 40, 6, TFT_NAVY);
    lcd.drawRoundRect(100, 120, 120, 40, 6, TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, TFT_NAVY);
    lcd.setCursor(115, 132);
    lcd.print("YENIDEN");
  }

  // Sise Durumları (Ayarlarken veya Yerde)
  if (btlState == 0 || btlState == 1 || btlState == 3) {
    updateBtlSpr();
    btlSpr.pushRotateZoom(btlX, btlY, btlAngle, 1.0, 1.0, TFT_BLACK);
  }
}

void showBottleFlip() {
  state = ST_BOTTLE;
  btlState = 0;
  btlWater = 0.0f; // Sifirdan basliyor
  btlPower = 0.0f;
  btlPowerDir = true;
  btlAngle = 0;
  btlX = 160.0f;
  btlY = 160.0f;
  initBtlSpr();
  drawBottleUI();
  btlLast = millis();
}

void handleBottleTouch(int x, int y) {
  // Sadece Geri butonu (Diger touch'lar bottleTick'te bagimsiz yakalaniyor)
  if (inRect(x, y, 10, 4, 55, 24)) {
    homePage = 1;
    showMenu();
  }
}

void bottleTick() {
  if (state != ST_BOTTLE) return;
  unsigned long now = millis();
  float dt = (now - btlLast) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f; // fps sinirlama
  btlLast = now;

  // -- Bagimsiz Hassas Dokunmatik Okuma --
  uint16_t tx, ty;
  bool raw = lcd.getTouch(&tx, &ty);
  int lx = tx, ly = ty;
  if (raw) {
#if TOUCH_FLIP_X
    lx = 319 - tx;
#endif
#if TOUCH_FLIP_Y
    ly = 239 - ty;
#endif
  }
  static bool btlWasTouched = false;
  bool newPress = raw && !btlWasTouched;
  btlWasTouched = raw;

  // -- DURUM 0: SU DOLDURMA (Basili Tut) --
  if (btlState == 0) {
    if (raw && inRect(lx, ly, 20, 40, 130, 45)) { // BASILI TUT BUTONU
      btlWater += 40.0f * dt; // Dolma hizi
      if (btlWater > 100.0f) btlWater = 100.0f;
      
      // Sise Alanini Temizle ve Guncelle
      lcd.fillRect(160 - 30, 160 - 50, 60, 100, C565(40, 50, 60));
      updateBtlSpr();
      btlSpr.pushRotateZoom(160, 160, 0, 1.0, 1.0, TFT_BLACK);
      
      // Yuzde Gosterimi
      lcd.fillRect(65, 95, 50, 20, C565(40, 50, 60));
      lcd.setTextSize(2);
      lcd.setTextColor(TFT_CYAN, C565(40, 50, 60));
      lcd.setCursor(65, 95);
      lcd.printf("%%%d", (int)btlWater);
    }
    if (newPress && inRect(lx, ly, 170, 40, 130, 45)) { // TMM BUTONU
      btlState = 1;
      btlPower = 0.0f;
      drawBottleUI();
    }
  }
  
  // -- DURUM 1: GUC AYARI (Basili Tut) --
  else if (btlState == 1) {
    if (raw && inRect(lx, ly, 20, 40, 130, 45)) { // GUC VER BUTONU
      // Guc surekli artip azalir (Ping-Pong mekanigi)
      if (btlPowerDir) {
        btlPower += 150.0f * dt;
        if (btlPower >= 100.0f) { btlPower = 100.0f; btlPowerDir = false; }
      } else {
        btlPower -= 150.0f * dt;
        if (btlPower <= 0.0f) { btlPower = 0.0f; btlPowerDir = true; }
      }
      
      // Guc Cubugu Gosterimi
      lcd.fillRoundRect(60, 95, 200, 16, 8, TFT_DARKGREY);
      int w = (int)(200.0f * (btlPower / 100.0f));
      if (w > 0) lcd.fillRoundRect(60, 95, w, 16, 8, TFT_ORANGE);
    }
    
    if (newPress && inRect(lx, ly, 170, 40, 130, 45)) { // FIRLAT BUTONU
      btlState = 2; // Ucusa gec
      btlVx = 0;
      btlVy = -(btlPower * 7.0f + 200.0f); // Guc ne kadar coksa o kadar yukari zıplar
      btlVa = (btlPower * 6.0f + 150.0f) * (1.0f - (btlWater / 150.0f)); // Donme hizi, cok suda yavaslar
      
      // Ekrandaki UI'yi temizle
      lcd.fillScreen(C565(40, 50, 60));
      lcd.drawFastHLine(0, 205, 320, TFT_WHITE);
      lcd.fillRect(0, 206, 320, 34, C565(80, 60, 40));
    }
  }
  
  // -- DURUM 2: HAVADA UCUS --
  else if (btlState == 2) {
    // Eski sprite'i sil
    lcd.fillRect(btlX - 60, btlY - 60, 120, 120, C565(40, 50, 60));
    
    // Zemin silinirse yenile
    if (btlY + 60 > 205) {
      lcd.drawFastHLine(0, 205, 320, TFT_WHITE);
      lcd.fillRect(0, 206, 320, 34, C565(80, 60, 40));
    }

    // Fizik hareketleri (Parabolik)
    btlVy += 900.0f * dt; // Yercekimi
    btlX += btlVx * dt;
    btlY += btlVy * dt;
    btlAngle += btlVa * dt; // Takla atma

    // Yere Carpma Kontrolu
    if (btlY >= 160.0f) {
      btlY = 160.0f;
      btlState = 3;
      
      int ang = ((int)btlAngle % 360 + 360) % 360;
      if (ang < 35 || ang > 325) { // Dik durma toleransi
        btlAngle = 0; 
        btlScore++; 
      } else { 
        btlAngle = 90; 
        btlScore = 0; 
      }
      drawBottleUI();
      return;
    }
    
    updateBtlSpr();
    btlSpr.pushRotateZoom(btlX, btlY, btlAngle, 1.0, 1.0, TFT_BLACK);
  }
  
  // -- DURUM 3: YERDE (SONUC) --
  else if (btlState == 3) {
    if (newPress && inRect(lx, ly, 100, 120, 120, 40)) {
      btlState = 0;
      btlWater = 0.0f;
      btlPower = 0.0f;
      btlAngle = 0;
      btlX = 160.0f; btlY = 160.0f;
      drawBottleUI();
    }
  }
}

// ============================================================
// PAINT + KALICI GALERI
// ============================================================
static const int PAINT_W = 312, PAINT_H = 169;
// 4-bit packed framebuffer: iki piksel/bayt, toplam 26.364 bayt.
static uint8_t* paintCanvas = nullptr;
static const size_t PAINT_PIXELS = (size_t)PAINT_W * (size_t)PAINT_H;
static const size_t PAINT_BYTES = (PAINT_PIXELS + 1U) / 2U;
static const size_t PAINT_LEGACY_BYTES = PAINT_PIXELS * sizeof(uint16_t);
static bool paintCanvasReady = false;
static const uint16_t paintColors[8] = {
  TFT_BLACK, TFT_RED, TFT_BLUE, TFT_GREEN,
  TFT_YELLOW, TFT_ORANGE, TFT_MAGENTA, TFT_WHITE
};
static bool paintEnsureBuffer() {
  if (paintCanvas) return true;
  paintCanvas = (uint8_t*)malloc(PAINT_BYTES);
  return paintCanvas != nullptr;
}
static inline uint8_t paintGetIndex(int px, int py) {
  if (!paintCanvas || px < 0 || px >= PAINT_W || py < 0 || py >= PAINT_H) return 7;
  size_t n = (size_t)py * PAINT_W + px;
  uint8_t b = paintCanvas[n >> 1];
  return (n & 1U) ? (b & 0x0F) : (b >> 4);
}
static inline void paintPutIndex(int px, int py, uint8_t idx) {
  if (!paintCanvas || px < 0 || px >= PAINT_W || py < 0 || py >= PAINT_H) return;
  size_t n = (size_t)py * PAINT_W + px;
  uint8_t &b = paintCanvas[n >> 1];
  idx &= 0x0F;
  if (n & 1U) b = (uint8_t)((b & 0xF0) | idx);
  else b = (uint8_t)((b & 0x0F) | (idx << 4));
}
static uint8_t paintNearestIndex(uint16_t c) {
  int r = ((c >> 11) & 31) * 255 / 31;
  int g = ((c >> 5) & 63) * 255 / 63;
  int b = (c & 31) * 255 / 31;
  uint32_t best = 0xFFFFFFFFUL;
  uint8_t bi = 7;
  for (uint8_t i = 0; i < 8; ++i) {
    uint16_t pc = paintColors[i];
    int pr = ((pc >> 11) & 31) * 255 / 31;
    int pg = ((pc >> 5) & 63) * 255 / 63;
    int pb = (pc & 31) * 255 / 31;
    int dr = r - pr, dg = g - pg, db = b - pb;
    uint32_t d = (uint32_t)(dr*dr + dg*dg + db*db);
    if (d < best) { best = d; bi = i; }
  }
  return bi;
}
static int paintColorIndex = 0;
static int paintPrevX = -1, paintPrevY = -1;
static bool paintWasDrawing = false;

static void paintClearBuffer() {
  if (!paintEnsureBuffer()) { paintCanvasReady = false; return; }
  // Beyaz palet indeksi 7; tum nibble'lari 0x7 yap.
  memset(paintCanvas, 0x77, PAINT_BYTES);
  paintCanvasReady = true;
}
static void paintSetPixel(int x, int y, uint16_t color, int radius = 1) {
  if (!paintEnsureBuffer()) { paintCanvasReady = false; return; }
  uint8_t idx = paintNearestIndex(color);
  x -= 4; y -= 35;
  for (int dy = -radius; dy <= radius; dy++) for (int dx = -radius; dx <= radius; dx++) {
    if (dx*dx + dy*dy > radius*radius + 1) continue;
    paintPutIndex(x + dx, y + dy, idx);
  }
}
static void paintDrawLineBuffer(int x0, int y0, int x1, int y1, uint16_t color) {
  int dx = abs(x1-x0), sx = x0<x1 ? 1 : -1, dy = -abs(y1-y0), sy = y0<y1 ? 1 : -1, err = dx + dy;
  while (true) { paintSetPixel(x0,y0,color,1); if (x0==x1 && y0==y1) break; int e2=2*err; if(e2>=dy){err+=dy;x0+=sx;} if(e2<=dx){err+=dx;y0+=sy;} }
}
static bool paintSaveToGallery() {
  if (!storageReady || !paintEnsureBuffer()) return false;
  if (!paintCanvasReady) paintClearBuffer();
  if (!paintCanvasReady) return false;

  // Foto sayisi icin yazilimsal limit yoktur. Ilk bos numara bulunur;
  // yalnizca LittleFS alani dolarsa kayit basarisiz olur. Mevcut dosya asla ezilmez.
  char path[40];
  uint32_t id = 1;
  for (; id != 0; ++id) {
    snprintf(path, sizeof(path), "/CAAY_RESIM_%06lu.RAW", (unsigned long)id);
    if (!LittleFS.exists(path)) break;
  }
  if (id == 0) return false;

  File f = LittleFS.open(path, "w");
  if (!f) return false;
  size_t wrote = f.write((const uint8_t*)paintCanvas, PAINT_BYTES);
  f.flush();
  f.close();
  if (wrote != PAINT_BYTES) {
    LittleFS.remove(path); // yarim kayitli dosya galeride bozuk resim olarak kalmasin
    return false;
  }
  return LittleFS.exists(path);
}

void showPaint() {
  goLandscape(); state = ST_PAINT; paintColorIndex = 0;
  paintPrevX = paintPrevY = -1; paintWasDrawing = false;
  if (!paintCanvasReady) paintClearBuffer();
  drawPaintScreen();
}
void drawPaintPalette() {
  for (int i=0;i<8;i++){ int x=5+i*39; lcd.fillRoundRect(x,210,34,25,4,paintColors[i]); lcd.drawRoundRect(x,210,34,25,4,i==paintColorIndex?TFT_CYAN:TFT_DARKGREY); if(i==paintColorIndex) lcd.drawRoundRect(x+2,212,30,21,3,TFT_WHITE); }
}
void drawPaintScreen() {
  lcd.fillScreen(C565(35,40,50)); lcd.fillRect(0,0,320,32,C565(55,65,80));
  ctext("CAAY PAINT",160,8,1,TFT_YELLOW,C565(55,65,80));
  lcd.fillRoundRect(7,4,52,24,4,TFT_MAROON); lcd.drawRoundRect(7,4,52,24,4,TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,TFT_MAROON); lcd.setCursor(15,10); lcd.print("GERI");
  lcd.fillRoundRect(66,4,55,24,4,C565(35,115,75)); lcd.drawRoundRect(66,4,55,24,4,TFT_WHITE);
  lcd.setTextColor(TFT_WHITE,C565(35,115,75)); lcd.setCursor(77,10); lcd.print("KAYDET");
  lcd.fillRoundRect(254,4,60,24,4,C565(100,65,65)); lcd.drawRoundRect(254,4,60,24,4,TFT_WHITE);
  lcd.setTextColor(TFT_WHITE,C565(100,65,65)); lcd.setCursor(264,10); lcd.print("TEMIZLE");
  lcd.drawRect(4,34,312,171,TFT_LIGHTGREY);
  if (!paintCanvasReady) paintClearBuffer();
  if (paintCanvasReady && paintCanvas) {
    for (int py = 0; py < PAINT_H; ++py)
      for (int px = 0; px < PAINT_W; ++px)
        lcd.drawPixel(4 + px, 35 + py, paintColors[paintGetIndex(px, py)]);
  } else {
    lcd.setTextColor(TFT_RED, C565(35,40,50)); lcd.setCursor(70,110);
    lcd.print("RAM YETERSIZ - PAINT ACILAMADI");
  }
  drawPaintPalette();
}
void handlePaintTouch(int x, int y, bool raw) {
  if (!raw) { paintWasDrawing=false; paintPrevX=paintPrevY=-1; return; }
  if (inRect(x,y,7,4,52,24)) { if(!wasTouched){paintReturnToGallery=false;homePage=3;showMenu();} paintWasDrawing=false; return; }
  if (inRect(x,y,66,4,55,24)) {
    if(!wasTouched){ bool ok=paintSaveToGallery(); lcd.fillRoundRect(125,4,82,24,4,ok?TFT_DARKGREEN:TFT_RED); lcd.setTextColor(TFT_WHITE,ok?TFT_DARKGREEN:TFT_RED); lcd.setCursor(132,10); lcd.print(ok?"KAYDEDILDI":"HATA / DOLU"); }
    paintWasDrawing=false; return;
  }
  if (inRect(x,y,254,4,60,24)) { if(!wasTouched){paintClearBuffer(); if(paintCanvasReady){lcd.fillRect(5,35,310,169,TFT_WHITE);lcd.drawRect(4,34,312,171,TFT_LIGHTGREY);}else{lcd.setTextColor(TFT_RED,TFT_BLACK);lcd.setCursor(70,110);lcd.print("RAM YETERSIZ");}} paintWasDrawing=false; return; }
  if(y>=210 && y<239){ if(!wasTouched){int idx=(x-5)/39;if(idx>=0&&idx<8){paintColorIndex=idx;drawPaintPalette();}} paintWasDrawing=false;return; }
  if(x>=4&&x<316&&y>=35&&y<204){
    if (!paintEnsureBuffer()) { paintCanvasReady=false; lcd.setTextColor(TFT_RED,TFT_BLACK); lcd.setCursor(70,110); lcd.print("RAM YETERSIZ"); paintWasDrawing=false; return; }
    if(paintWasDrawing&&paintPrevX>=0){
      paintDrawLineBuffer(paintPrevX,paintPrevY,x,y,paintColors[paintColorIndex]);
      lcd.drawLine(paintPrevX,paintPrevY,x,y,paintColors[paintColorIndex]);
    } else {
      paintSetPixel(x,y,paintColors[paintColorIndex],2);
      lcd.fillCircle(x,y,2,paintColors[paintColorIndex]);
    }
    paintPrevX=x;paintPrevY=y;paintWasDrawing=true;
  } else paintWasDrawing=false;
}

// ================= GALERI + DOSYALAR =================
// Foto dosyalari LittleFS dahili flash alaninda tutulur; adet siniri yoktur,
// yalnizca gercek flash kapasitesiyle sinirlidir. Eski P0..P5 dosyalari da okunur.
// Galeriye yalnizca gercek fotograf boyutundaki RAW dosyalari girer.
// Paint'in guncel 4-bit ve eski 16-bit dosya boyutlari kabul edilir.
// RAW galeri bicim tanima: Paint 4-bit + eski RGB565 ve onceki tam ekran RAW.
// RAW dosyalarinda baslik olmadigi icin boyut, kayit bicimini belirler.
static bool galleryRawDimensions(size_t fileSize, uint16_t &w, uint16_t &h, bool &packed4) {
  if (fileSize == PAINT_BYTES) { w = PAINT_W; h = PAINT_H; packed4 = true; return true; }
  if (fileSize == PAINT_LEGACY_BYTES) { w = PAINT_W; h = PAINT_H; packed4 = false; return true; }
  const size_t full4 = ((size_t)320 * 240 + 1U) / 2U;
  const size_t full16 = (size_t)320 * 240 * 2U;
  if (fileSize == full4) { w = 320; h = 240; packed4 = true; return true; }
  if (fileSize == full16) { w = 320; h = 240; packed4 = false; return true; }
  return false;
}
static bool galleryIsPhotoFile(const String &rawName, size_t fileSize) {
  String name = rawName;
  name.toLowerCase();
  bool knownName = name.indexOf("caay_resim_") >= 0 ||
                   name.endsWith("p0.raw") || name.endsWith("p1.raw") ||
                   name.endsWith("p2.raw") || name.endsWith("p3.raw") ||
                   name.endsWith("p4.raw") || name.endsWith("p5.raw");
  uint16_t w=0, h=0; bool packed4=false;
  return knownName && name.endsWith(".raw") && galleryRawDimensions(fileSize,w,h,packed4);
}

String galleryPathAt(int index) {
  if (!storageReady || index < 0) return "";
  File root = LittleFS.open("/");
  if (!root) return "";
  int current = 0;
  String found = "";
  File entry = root.openNextFile();
  while (entry) {
    String name = String(entry.name());
    bool isPhoto = galleryIsPhotoFile(name, entry.size());
    entry.close();
    if (isPhoto) {
      if (current == index) { found = name; break; }
      current++;
    }
    entry = root.openNextFile();
  }
  root.close();
  if (found.length() && !found.startsWith("/")) found = "/" + found;
  return found;
}

void refreshGalleryPaths() {
  galleryPathCount = 0;
  galleryPhotoBytes = 0;
  if (!storageReady) return;
  File root = LittleFS.open("/");
  if (!root) return;
  File entry = root.openNextFile();
  while (entry) {
    size_t sz = entry.size();
    String name = String(entry.name());
    if (galleryIsPhotoFile(name, sz)) {
      galleryPathCount++;
      galleryPhotoBytes += sz;
    }
    entry.close();
    entry = root.openNextFile();
  }
  root.close();
}

static bool galleryLoadPhoto(int slot) {
  if (!storageReady || slot < 0 || !paintEnsureBuffer()) return false;
  String path = galleryPathAt(slot);
  if (!path.length()) { paintCanvasReady = false; return false; }
  File f = LittleFS.open(path, "r");
  if (!f) { paintCanvasReady = false; return false; }

  uint16_t srcW=0, srcH=0; bool packed4=false;
  size_t sz=f.size();
  if (!galleryRawDimensions(sz,srcW,srcH,packed4)) {
    f.close(); paintCanvasReady=false; return false;
  }

  // Paint'in kendi 4-bit dosyasi: baytlar oldugu gibi kopyalanir.
  if (packed4 && srcW==PAINT_W && srcH==PAINT_H) {
    size_t got=f.read((uint8_t*)paintCanvas,PAINT_BYTES);
    f.close(); paintCanvasReady=(got==PAINT_BYTES); return paintCanvasReady;
  }

  // Eski RGB565 veya tam ekran 4-bit RAW: satir satir okunup Paint
  // framebuffer'ina olceklenir. Buyuk bir gecici framebuffer gerekmez.
  uint8_t row[640];
  size_t rowBytes = packed4 ? ((size_t)srcW+1U)/2U : (size_t)srcW*2U;
  if (rowBytes > sizeof(row)) { f.close(); paintCanvasReady=false; return false; }
  for (int dy=0; dy<PAINT_H; ++dy) {
    uint16_t sy=(uint32_t)dy*srcH/PAINT_H;
    if (!f.seek((uint32_t)sy*rowBytes, SeekSet)) {
      f.close(); paintCanvasReady=false; return false;
    }
    size_t got=f.read(row,rowBytes);
    if (got!=rowBytes) { f.close(); paintCanvasReady=false; return false; }
    for (int dx=0; dx<PAINT_W; ++dx) {
      uint16_t sx=(uint32_t)dx*srcW/PAINT_W;
      uint8_t idx=7;
      if (packed4) {
        size_t n=sx;
        uint8_t b=row[n>>1];
        idx=(n&1U)?(b&0x0F):(b>>4);
        idx=idx<8?idx:(idx&0x07);
      } else {
        size_t n=(size_t)sx*2U;
        uint16_t c=(uint16_t)row[n] | ((uint16_t)row[n+1]<<8);
        idx=paintNearestIndex(c);
      }
      paintPutIndex(dx,dy,idx);
    }
  }
  f.close();
  paintCanvasReady=true;
  return true;
}

static void drawStorageStatus(int y) {
  if (!storageReady) { lcd.setTextColor(TFT_RED, TFT_BLACK); lcd.setCursor(5,y); lcd.print("HAFIZA HAZIR DEGIL"); return; }
  uint32_t total = LittleFS.totalBytes(), used = LittleFS.usedBytes();
  uint32_t freeB = total > used ? total-used : 0;
  uint32_t pct = total ? (used * 100UL / total) : 0;
  uint32_t freePct = 100U - pct;
  lcd.setTextSize(1); lcd.setTextColor(TFT_CYAN, TFT_BLACK);
  lcd.setCursor(5,y); lcd.printf("Dolu:%u%% Bos:%u%% | %uKB / %uKB", (unsigned)pct, (unsigned)freePct, (unsigned)(used/1024), (unsigned)(total/1024));
}
static void drawGalleryCover() {
  lcd.fillRect(0,0,320,34,C565(35,55,78));
  ctext("CAAY GALERI",183,8,1,TFT_WHITE,C565(35,55,78));
}
static void drawGalleryThumb(int slot, int x, int y, int w, int h) {
  lcd.fillRect(x,y,w,h,C565(35,40,48));
  if (!galleryLoadPhoto(slot)) {
    lcd.drawRect(x,y,w,h,C565(110,120,135));
    lcd.setTextSize(1); lcd.setTextColor(TFT_DARKGREY,C565(35,40,48));
    lcd.setCursor(x+8,y+h/2-4); lcd.printf("RESIM %d",slot+1); return;
  }
  for(int dy=0;dy<h;dy++){int sy=dy*PAINT_H/h; for(int dx=0;dx<w;dx++){int sx=dx*PAINT_W/w; lcd.drawPixel(x+dx,y+dy,paintColors[paintGetIndex(sx,sy)]);}}
  lcd.drawRect(x,y,w,h,TFT_WHITE);
}
void showGallery(){ state=ST_GALLERY; goLandscape(); galleryScroll=constrain(galleryScroll,0,9999); refreshGalleryPaths(); drawGalleryScreen(); }
void drawGalleryScreen(){
  lcd.fillScreen(darkMode?C565(22,25,31):C565(225,232,240));
  drawGalleryCover();
  lcd.fillRoundRect(7,5,49,23,4,TFT_MAROON); lcd.drawRoundRect(7,5,49,23,4,TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,TFT_MAROON); lcd.setCursor(15,12); lcd.print("GERI");
  refreshGalleryPaths();
  int rows=(lcd.height()-76)/58; if(rows<1) rows=1;
  int visible=rows*3;
  for(int i=0;i<visible;i++){
    int slot=galleryScroll*3+i; if(slot>=galleryPathCount) break;
    int x=6+(i%3)*103, y=38+(i/3)*58;
    drawGalleryThumb(slot,x,y,100,48);
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,TFT_BLACK); lcd.setCursor(x+2,y+39); lcd.printf("%d",slot+1);
  }
  lcd.setTextSize(1); lcd.setTextColor(TFT_CYAN,darkMode?C565(22,25,31):C565(225,232,240));
  lcd.setCursor(5,207); lcd.printf("Resim:%d Boyut:%uKB | Yukari/asagi kaydir",galleryPathCount,(unsigned)(galleryPhotoBytes/1024));
  drawStorageStatus(222);
  if(galleryScroll>0){lcd.fillTriangle(305,42,295,53,315,53,TFT_YELLOW);}
  if((galleryScroll+1)*visible<galleryPathCount){lcd.fillTriangle(305,190,295,179,315,179,TFT_YELLOW);}
}
void showGalleryPhoto(int slot){
  refreshGalleryPaths();
  if(!galleryLoadPhoto(slot)){drawGalleryScreen();return;}
  galleryPhotoSlot=slot; galleryPhotoPath=galleryPathAt(slot); state=ST_PHOTO; drawGalleryPhotoScreen();
}
void drawGalleryPhotoScreen(){
  lcd.fillScreen(TFT_BLACK); lcd.fillRect(0,0,320,32,C565(35,55,78));
  lcd.fillRoundRect(7,4,58,24,4,TFT_MAROON); lcd.drawRoundRect(7,4,58,24,4,TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,TFT_MAROON); lcd.setCursor(15,11); lcd.print("GERI");
  lcd.setTextColor(TFT_WHITE,C565(35,55,78)); lcd.setCursor(90,11); lcd.printf("CAAY RESIM %d",galleryPhotoSlot+1);
  lcd.fillRoundRect(252,4,60,24,4,C565(170,45,45)); lcd.drawRoundRect(252,4,60,24,4,TFT_WHITE);
  lcd.setTextColor(TFT_WHITE,C565(170,45,45)); lcd.setCursor(267,11); lcd.print("SIL");
  if(paintCanvasReady&&paintCanvas) for(int py=0;py<PAINT_H;py++) for(int px=0;px<PAINT_W;px++) lcd.drawPixel(4+px,35+py,paintColors[paintGetIndex(px,py)]);
  drawStorageStatus(220);
}
void handleGalleryTouch(int x,int y){
  if(inRect(x,y,7,4,58,25)){homePage=4;showMenu();return;}
  int rows=(lcd.height()-76)/58; if(rows<1) rows=1; int visible=rows*3;
  if(x>285 && y<70 && galleryScroll>0){galleryScroll--;drawGalleryScreen();return;}
  if(x>285 && y>165 && (galleryScroll+1)*visible<galleryPathCount){galleryScroll++;drawGalleryScreen();return;}
  if(y>=38 && y<200){int col=x/103; int row=(y-38)/58; int slot=galleryScroll*3+row*3+col;
    if(col>=0&&col<3&&row>=0&&row<rows&&slot<galleryPathCount) showGalleryPhoto(slot);
    return;
  }
}
void showFilesApp(){state=ST_FILES;goLandscape();filesScroll=0;filesCategory=0;filesSelectedPath="";drawFilesScreen();}
static bool filesMatchCategory(const String &name) {
  if (filesCategory == 0) return true;
  String n=name; n.toLowerCase();
  if (filesCategory == 1) return n.endsWith(".raw") || n.endsWith(".jpg") || n.endsWith(".png") || n.indexOf("resim")>=0;
  if (filesCategory == 2) return n.indexOf("anim")>=0 || n.endsWith(".gif");
  return !(n.endsWith(".raw") || n.endsWith(".jpg") || n.endsWith(".png") || n.indexOf("resim")>=0 || n.indexOf("anim")>=0 || n.endsWith(".gif"));
}
void drawFilesScreen(){
  const uint16_t bg=C565(241,244,249), dark=C565(35,48,66), blue=C565(48,112,190);
  lcd.fillScreen(bg);
  lcd.fillRect(0,0,320,34,dark);
  lcd.setTextSize(2); lcd.setTextColor(TFT_WHITE,dark); lcd.setCursor(72,9); lcd.print("Dosyalar");
  lcd.fillRoundRect(7,5,49,23,5,C565(80,90,110)); lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE,C565(80,90,110)); lcd.setCursor(15,12); lcd.print("GERI");
  if(!storageReady){lcd.setTextColor(TFT_RED,bg);lcd.setCursor(12,55);lcd.print("Dahili depolama kullanilamiyor");return;}
  uint32_t used=LittleFS.usedBytes(), totalBytes=LittleFS.totalBytes();
  lcd.setTextSize(1); lcd.setTextColor(dark,bg); lcd.setCursor(10,39);
  lcd.printf("Dahili depolama  %u / %u KB",(unsigned)(used/1024),(unsigned)(totalBytes/1024));
  lcd.fillRoundRect(10,53,300,8,4,C565(205,215,226));
  if(totalBytes) lcd.fillRoundRect(10,53,(int)(300UL*used/totalBytes),8,4,blue);
  const char *tabs[4]={"TUMU","RESIM","ANIM","DIGER"};
  for(int i=0;i<4;i++){
    int x=8+i*78; uint16_t c=filesCategory==i?blue:C565(220,227,236);
    lcd.fillRoundRect(x,66,72,22,6,c); lcd.setTextColor(filesCategory==i?TFT_WHITE:dark,c);
    lcd.setCursor(x+12,73); lcd.print(tabs[i]);
  }
  if(filesSelectedPath.length()){
    File f=LittleFS.open(filesSelectedPath,"r"); uint32_t sz=f?f.size():0; if(f)f.close();
    lcd.fillRoundRect(12,100,296,112,10,TFT_WHITE); lcd.drawRoundRect(12,100,296,112,10,C565(195,205,218));
    lcd.setTextColor(dark,TFT_WHITE); lcd.setCursor(24,114); lcd.print("DOSYA BILGISI");
    lcd.setTextColor(blue,TFT_WHITE); lcd.setCursor(24,138); String nm=filesSelectedPath; if(nm.length()>35)nm=nm.substring(nm.length()-35); lcd.print(nm);
    lcd.setTextColor(dark,TFT_WHITE); lcd.setCursor(24,160); lcd.printf("Boyut: %u bayt",(unsigned)sz);
    lcd.setCursor(24,178); lcd.print("Konum: Dahili depolama");
    lcd.fillRoundRect(225,184,70,22,5,blue); lcd.setTextColor(TFT_WHITE,blue); lcd.setCursor(244,191); lcd.print("KAPAT");
    return;
  }
  File dir=LittleFS.open("/"); if(!dir)return;
  int matching=0; File scan=dir.openNextFile();
  while(scan){String n=String(scan.name());if(filesMatchCategory(n))matching++;scan.close();scan=dir.openNextFile();}
  dir.close();
  lcd.setTextColor(dark,bg); lcd.setCursor(10,94); lcd.printf("%d oge",matching);
  dir=LittleFS.open("/"); if(!dir)return;
  int idx=0,shown=0; File f=dir.openNextFile();
  while(f && shown<6){
    String nm=String(f.name());
    if(filesMatchCategory(nm)){
      if(idx>=filesScroll){int y=108+shown*18;
        lcd.fillRoundRect(9,y,302,16,4,TFT_WHITE);
        lcd.fillRoundRect(14,y+2,13,12,3,C565(235,185,65));
        lcd.setTextColor(dark,TFT_WHITE); lcd.setCursor(34,y+4);
        String shortName=nm; if(shortName.length()>31)shortName=shortName.substring(shortName.length()-31); lcd.print(shortName);
        lcd.setTextColor(C565(70,105,145),TFT_WHITE); lcd.setCursor(260,y+4); lcd.printf("%uB",(unsigned)f.size());
        shown++;
      }
      idx++;
    }
    f.close(); f=dir.openNextFile();
  }
  if(f)f.close(); dir.close();
  if(filesScroll>0){lcd.fillTriangle(304,99,297,105,311,105,blue);}
  if(matching>filesScroll+6){lcd.fillTriangle(304,226,297,220,311,220,blue);}
}
void handleFilesTouch(int x,int y){
  if(inRect(x,y,7,4,58,25)){homePage=1;showMenu();return;}
  if(filesSelectedPath.length()){
    if(inRect(x,y,215,180,90,32) || y<95){filesSelectedPath="";drawFilesScreen();}
    return;
  }
  if(y>=65&&y<=91){int tab=x/80;if(tab>=0&&tab<4){filesCategory=tab;filesScroll=0;drawFilesScreen();}return;}
  if(x>285&&y<108&&filesScroll>0){filesScroll--;drawFilesScreen();return;}
  if(x>285&&y>210){filesScroll++;drawFilesScreen();return;}
  if(y>=108&&y<216){
    int wanted=filesScroll+(y-108)/18; File dir=LittleFS.open("/"); int idx=0;
    if(dir){File f=dir.openNextFile();while(f){String nm=String(f.name());if(filesMatchCategory(nm)){if(idx==wanted){filesSelectedPath=nm;f.close();break;}idx++;}f.close();f=dir.openNextFile();}dir.close();}
    drawFilesScreen();
  }
}
void drawBlueEasterEgg(){
  state=ST_BLUE; blueScreenAt=millis(); lcd.fillScreen(C565(0,35,150));
  lcd.setTextColor(TFT_WHITE,C565(0,35,150)); lcd.setTextSize(2); lcd.setCursor(48,75); lcd.print("CAAY OS EASTER EGG");
  lcd.setTextSize(1); lcd.setCursor(92,125); lcd.print("BLUE SCREEN :) ");
  lcd.setCursor(95,155); lcd.print("Devam etmek icin dokun");
}

// ============================================================
// ICECEK KABUSU - OZGÜN GECE GUVENLIK OYUNU
// Cay, Gazoz ve Limonata maskotlari; kamera ve kapi sistemi.
// ============================================================
bool drinkNightCamera = false;
bool drinkNightLeftDoor = false;
bool drinkNightRightDoor = false;
bool drinkNightFinished = false;
bool drinkNightWon = false;
float drinkNightPower = 100.0f;
int drinkNightPos[3] = {0, 0, 0};
int drinkNightSide[3] = {0, 1, 0};
unsigned long drinkNightAtDoor[3] = {0, 0, 0};
unsigned long drinkNightAttackAt[3] = {0, 0, 0};
unsigned long drinkNightStart = 0;
unsigned long drinkNightTickAt = 0;
unsigned long drinkNightNextMove = 0;
unsigned long drinkNightLastDraw = 0;

void showDrinkNight() {
  goLandscape();
  state = ST_DRINK_NIGHT;
  drinkNightCamera = false;
  drinkNightLeftDoor = false;
  drinkNightRightDoor = false;
  drinkNightFinished = false;
  drinkNightWon = false;
  drinkNightPower = 100.0f;
  randomSeed(micros());
  for (int i = 0; i < 3; i++) {
    drinkNightPos[i] = 0;
    drinkNightSide[i] = random(0, 2);
    drinkNightAtDoor[i] = 0;
    drinkNightAttackAt[i] = 0;
  }
  drinkNightStart = drinkNightTickAt = millis();
  drinkNightNextMove = millis() + random(7000, 11000);
  drinkNightLastDraw = 0;
  drawDrinkNightScreen();
}

void drawDrinkMascot(int id, int x, int y, int scale) {
  int w = 30 * scale;
  int h = 38 * scale;
  uint16_t body = id == 0 ? C565(120, 75, 35) : (id == 1 ? C565(185, 45, 55) : C565(245, 205, 45));
  uint16_t shine = id == 0 ? C565(185, 125, 65) : (id == 1 ? C565(245, 95, 95) : C565(255, 240, 130));
  if (id == 0) {
    // Cay kupasi maskotu
    lcd.fillRoundRect(x - w/2, y - h/2, w, h, 5 * scale, body);
    lcd.fillRect(x - w/2 + 3*scale, y - h/2 + 4*scale, w - 6*scale, 4*scale, shine);
    lcd.drawCircle(x + w/2, y, 8*scale, TFT_WHITE);
    lcd.drawCircle(x + w/2, y, 5*scale, body);
    lcd.drawLine(x - 7*scale, y - h/2 - 2*scale, x - 2*scale, y - h/2 - 11*scale, TFT_WHITE);
    lcd.fillCircle(x - 2*scale, y - h/2 - 11*scale, 4*scale, TFT_YELLOW);
  } else if (id == 1) {
    // Gazoz kutusu maskotu
    lcd.fillRoundRect(x - w/2, y - h/2, w, h, 4*scale, body);
    lcd.fillRect(x - w/2 + 3*scale, y - h/2 + 3*scale, w - 6*scale, 4*scale, shine);
    lcd.drawFastHLine(x - 7*scale, y - h/2, 14*scale, TFT_LIGHTGREY);
    lcd.drawFastHLine(x - 6*scale, y + h/2 - 3*scale, 12*scale, TFT_LIGHTGREY);
  } else {
    // Limonata bardagi maskotu
    lcd.fillRoundRect(x - w/2, y - h/2, w, h, 5*scale, body);
    lcd.fillRect(x - w/2 + 3*scale, y - h/2 + 5*scale, w - 6*scale, 4*scale, shine);
    lcd.drawLine(x + 5*scale, y - h/2, x + 11*scale, y - h/2 - 13*scale, TFT_CYAN);
    lcd.fillCircle(x - 11*scale, y - h/2 - 3*scale, 5*scale, TFT_GREEN);
  }
  // Her maskotta ayni, ozgun basit yuz
  lcd.fillCircle(x - 6*scale, y, 2*scale, TFT_WHITE);
  lcd.fillCircle(x + 6*scale, y, 2*scale, TFT_WHITE);
  lcd.fillCircle(x - 6*scale, y, scale, TFT_BLACK);
  lcd.fillCircle(x + 6*scale, y, scale, TFT_BLACK);
  lcd.drawFastHLine(x - 5*scale, y + 9*scale, 10*scale, TFT_BLACK);
}

void drawDrinkNightScreen() {
  lcd.fillScreen(C565(8, 12, 22));
  lcd.fillRect(0, 0, 320, 32, C565(35, 35, 48));
  lcd.fillRoundRect(6, 4, 52, 24, 4, TFT_MAROON);
  lcd.drawRoundRect(6, 4, 52, 24, 4, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, TFT_MAROON);
  lcd.setCursor(14, 10); lcd.print("GERI");
  lcd.setTextColor(TFT_YELLOW, C565(35, 35, 48));
  lcd.setCursor(75, 10); lcd.print("ICECEK KABUSU");
  unsigned long elapsed = millis() - drinkNightStart;
  int hour = min(6, (int)(elapsed / 30000UL));
  lcd.setTextColor(TFT_WHITE, C565(35, 35, 48));
  lcd.setCursor(263, 10);
  if (hour == 0) lcd.print("12 AM"); else lcd.printf("%d AM", hour);

  // Kamera / ofis goruntu alani
  lcd.fillRect(5, 36, 310, 122, drinkNightCamera ? C565(20, 38, 48) : C565(18, 22, 32));
  lcd.drawRect(5, 36, 310, 122, C565(100, 110, 120));
  if (drinkNightCamera) {
    lcd.setTextColor(TFT_CYAN, C565(20, 38, 48));
    lcd.setCursor(14, 44); lcd.print("KAMERA 02 - KORIDOR");
    for (int i = 0; i < 3; i++) {
      int xx = 58 + i * 102;
      lcd.drawRect(xx - 37, 68, 74, 77, C565(85, 100, 110));
      const char* monsterName = i == 0 ? "CAY" : (i == 1 ? "GAZOZ" : "LIMONATA");
      const char* room = drinkNightPos[i] == 0 ? "DEPO" : (drinkNightPos[i] == 1 ? "MUTFAK" : (drinkNightPos[i] == 2 ? "KORIDOR" : "KAPI"));
      lcd.setTextColor(TFT_YELLOW, C565(20, 38, 48));
      lcd.setCursor(xx - (int)strlen(monsterName)*3, 56); lcd.print(monsterName);
      lcd.setTextColor(TFT_WHITE, C565(20, 38, 48));
      lcd.setCursor(xx - (int)strlen(room)*3, 132); lcd.print(room);
      if (drinkNightPos[i] > 0) drawDrinkMascot(i, xx, 101, 1);
      else {
        lcd.drawCircle(xx, 100, 12, C565(75, 90, 100));
        lcd.setTextColor(TFT_DARKGREY, C565(20, 38, 48));
        lcd.setCursor(xx - 6, 97); lcd.print("?");
      }
    }
  } else {
    lcd.fillRect(22, 56, 276, 87, C565(29, 33, 45));
    lcd.drawRect(22, 56, 276, 87, C565(95, 100, 115));
    lcd.fillRect(31, 70, 55, 72, drinkNightLeftDoor ? C565(115, 35, 40) : C565(45, 55, 70));
    lcd.fillRect(234, 70, 55, 72, drinkNightRightDoor ? C565(115, 35, 40) : C565(45, 55, 70));
    lcd.drawRect(31, 70, 55, 72, TFT_LIGHTGREY);
    lcd.drawRect(234, 70, 55, 72, TFT_LIGHTGREY);
    lcd.fillRect(104, 67, 112, 76, C565(42, 48, 60));
    lcd.setTextColor(TFT_CYAN, C565(42, 48, 60));
    lcd.setCursor(119, 75); lcd.print("GUVENLIK OFISI");
    for (int i = 0; i < 3; i++) {
      if (drinkNightPos[i] >= 3) {
        int xx = drinkNightSide[i] == 0 ? 59 : 261;
        drawDrinkMascot(i, xx, 111, 1);
      }
    }
    lcd.setTextColor(TFT_WHITE, C565(29, 33, 45));
    lcd.setCursor(111, 129); lcd.print("KAPILARI KONTROL ET");
  }

  // Enerji gostergesi
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(8, 12, 22));
  lcd.setCursor(9, 166); lcd.printf("ENERJI %d%%", (int)drinkNightPower);
  lcd.fillRect(82, 165, 226, 12, C565(55, 55, 65));
  int pw = constrain((int)(226.0f * drinkNightPower / 100.0f), 0, 226);
  if (pw > 0) lcd.fillRect(82, 165, pw, 12, drinkNightPower < 25 ? TFT_RED : TFT_GREEN);

  // Kontroller
  uint16_t leftC = drinkNightLeftDoor ? TFT_RED : C565(65, 75, 90);
  uint16_t camC = drinkNightCamera ? TFT_DARKGREEN : C565(65, 75, 90);
  uint16_t rightC = drinkNightRightDoor ? TFT_RED : C565(65, 75, 90);
  lcd.fillRoundRect(7, 185, 96, 48, 5, leftC);
  lcd.fillRoundRect(112, 185, 96, 48, 5, camC);
  lcd.fillRoundRect(217, 185, 96, 48, 5, rightC);
  lcd.drawRoundRect(7, 185, 96, 48, 5, TFT_WHITE);
  lcd.drawRoundRect(112, 185, 96, 48, 5, TFT_WHITE);
  lcd.drawRoundRect(217, 185, 96, 48, 5, TFT_WHITE);
  lcd.setTextColor(TFT_WHITE, leftC); lcd.setCursor(19, 204); lcd.print(drinkNightLeftDoor ? "SOL ACIK" : "SOL KAPI");
  lcd.setTextColor(TFT_WHITE, camC); lcd.setCursor(133, 204); lcd.print(drinkNightCamera ? "OFISE DON" : "KAMERA");
  lcd.setTextColor(TFT_WHITE, rightC); lcd.setCursor(226, 204); lcd.print(drinkNightRightDoor ? "SAG ACIK" : "SAG KAPI");

  if (drinkNightFinished) {
    lcd.fillRoundRect(48, 76, 224, 88, 8, C565(20, 25, 35));
    lcd.drawRoundRect(48, 76, 224, 88, 8, TFT_YELLOW);
    lcd.setTextSize(2); lcd.setTextColor(drinkNightWon ? TFT_GREEN : TFT_RED, C565(20, 25, 35));
    lcd.setCursor(drinkNightWon ? 115 : 121, 91);
    lcd.print(drinkNightWon ? "6 AM!" : "OYUN BITTI");
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(20, 25, 35));
    lcd.setCursor(83, 120); lcd.print(drinkNightWon ? "Geceyi atlattin!" : "Maskotlar ofise girdi.");
    lcd.fillRoundRect(110, 139, 100, 20, 4, TFT_DARKGREEN);
    lcd.setTextColor(TFT_WHITE, TFT_DARKGREEN); lcd.setCursor(132, 145); lcd.print("TEKRAR");
  }
}

void handleDrinkNightTouch(int x, int y) {
  if (inRect(x, y, 6, 4, 52, 24)) {
    homePage = 1;
    showMenu();
    return;
  }
  if (drinkNightFinished) {
    if (inRect(x, y, 110, 139, 100, 20)) showDrinkNight();
    return;
  }
  if (inRect(x, y, 7, 185, 96, 48)) drinkNightLeftDoor = !drinkNightLeftDoor;
  else if (inRect(x, y, 112, 185, 96, 48)) drinkNightCamera = !drinkNightCamera;
  else if (inRect(x, y, 217, 185, 96, 48)) drinkNightRightDoor = !drinkNightRightDoor;
  drawDrinkNightScreen();
}

void drinkNightTick() {
  if (state != ST_DRINK_NIGHT || drinkNightFinished) return;
  unsigned long now = millis();
  float dt = (now - drinkNightTickAt) / 1000.0f;
  if (dt > 0.5f) dt = 0.5f;
  drinkNightTickAt = now;

  float drain = 0.055f;
  if (drinkNightCamera) drain += 0.13f;
  if (drinkNightLeftDoor) drain += 0.18f;
  if (drinkNightRightDoor) drain += 0.18f;
  drinkNightPower -= drain * dt;
  if (drinkNightPower < 0) drinkNightPower = 0;

  if (now >= drinkNightNextMove) {
    int who = random(0, 3);
    if (drinkNightPos[who] < 4) {
      drinkNightPos[who]++;
      if (drinkNightPos[who] == 4) {
        drinkNightSide[who] = random(0, 2);
        drinkNightAtDoor[who] = now;
        drinkNightAttackAt[who] = 0;
      }
    }
    drinkNightNextMove = now + random(6500, 12500);
  }

  for (int i = 0; i < 3; i++) {
    if (drinkNightPos[i] == 4) {
      bool closed = (drinkNightSide[i] == 0) ? drinkNightLeftDoor : drinkNightRightDoor;
      if (closed) {
        drinkNightAttackAt[i] = 0;
        if (now - drinkNightAtDoor[i] > 4200UL) {
          drinkNightPos[i] = 2;
          drinkNightAtDoor[i] = 0;
        }
      } else {
        if (drinkNightAttackAt[i] == 0) drinkNightAttackAt[i] = now;
        if (now - drinkNightAttackAt[i] > 2400UL) {
          drinkNightFinished = true;
          drinkNightWon = false;
        }
      }
    }
  }

  if (drinkNightPower <= 0.0f) {
    drinkNightFinished = true;
    drinkNightWon = false;
  }
  if (now - drinkNightStart >= 180000UL) {
    drinkNightFinished = true;
    drinkNightWon = true;
  }

  if (now - drinkNightLastDraw >= 450UL || drinkNightFinished) {
    drinkNightLastDraw = now;
    drawDrinkNightScreen();
  }
}


// ============================================================
// GAZOZ VS CANAVARLAR - CAAY OS 0.9.3 KIVI EK OYUN
// Gazozlar dusmandir; cay savunur, limonata para uretir.
// ============================================================

struct SodaDefenseEnemy {
  float x;
  uint8_t lane;
  int8_t hp;
  float speed;
  bool active;
};

struct SodaDefenseShot {
  float x;
  uint8_t lane;
  uint8_t kind; // 1: normal cay kasigi, 2: guclu cay kasigi
  bool active;
};

static const uint8_t SODA_LANES = 4;
static const uint8_t SODA_COLS = 5;
static const uint8_t SODA_MAX_ENEMIES = 8;
static const uint8_t SODA_MAX_SHOTS = 12;
static uint8_t sodaDefenseUnits[SODA_LANES][SODA_COLS]; // 0 bos, 1 cay, 2 limonata, 3 guclu cay
static unsigned long sodaDefenseLastAction[SODA_LANES][SODA_COLS];
static SodaDefenseEnemy sodaDefenseEnemies[SODA_MAX_ENEMIES];
static SodaDefenseShot sodaDefenseShots[SODA_MAX_SHOTS];
static int sodaDefenseMoney = 150;
static int sodaDefenseSelected = 1;
static bool sodaDefenseFinished = false;
static bool sodaDefenseWon = false;
static unsigned long sodaDefenseStart = 0;
static unsigned long sodaDefenseLastTick = 0;
static unsigned long sodaDefenseLastSpawn = 0;
static unsigned long sodaDefenseLastDraw = 0;
static unsigned long sodaDefenseDuration = 120000UL;
static unsigned long sodaDefenseIncomeAt = 0;
static uint16_t sodaDefenseKills = 0;

static int sodaDefenseUnitCost(uint8_t kind) {
  if (kind == 1) return 50;   // Cay
  if (kind == 2) return 60;   // Limonata
  return 85;                  // Guclu cay
}

static int sodaDefenseCellX(int col) { return 32 + col * 52; }
static int sodaDefenseLaneY(int lane) { return 49 + lane * 32; }

void showSodaDefense() {
  goLandscape();
  state = ST_SODA_DEFENSE;
  memset(sodaDefenseUnits, 0, sizeof(sodaDefenseUnits));
  memset(sodaDefenseLastAction, 0, sizeof(sodaDefenseLastAction));
  memset(sodaDefenseEnemies, 0, sizeof(sodaDefenseEnemies));
  memset(sodaDefenseShots, 0, sizeof(sodaDefenseShots));
  sodaDefenseMoney = 150;
  sodaDefenseSelected = 1;
  sodaDefenseFinished = false;
  sodaDefenseWon = false;
  sodaDefenseStart = millis();
  sodaDefenseLastTick = sodaDefenseLastSpawn = sodaDefenseLastDraw = sodaDefenseStart;
  sodaDefenseIncomeAt = sodaDefenseStart;
  sodaDefenseKills = 0;
  randomSeed(esp_random());
  drawSodaDefenseScreen();
}

static void sodaDefenseDrawUnit(uint8_t kind, int x, int y) {
  if (kind == 1 || kind == 3) {
    // Cay savunucusu; 3 numara daha guclu cay.
    uint16_t tea = (kind == 3) ? C565(185, 115, 55) : C565(150, 90, 45);
    lcd.fillRoundRect(x - 11, y - 8, 20, 17, 4, tea);
    lcd.drawRoundRect(x - 11, y - 8, 20, 17, 4, TFT_WHITE);
    lcd.drawCircle(x + 10, y - 1, 6, TFT_WHITE);
    lcd.drawFastHLine(x - 8, y - 5, 14, C565(235, 180, 110));
    lcd.drawLine(x - 2, y - 10, x + 7, y - 16, TFT_LIGHTGREY);
    lcd.fillCircle(x - 2, y + 1, 2, TFT_WHITE);
    lcd.fillCircle(x + 4, y + 1, 2, TFT_WHITE);
    lcd.drawFastHLine(x - 2, y + 5, 7, TFT_BLACK);
    if (kind == 3) lcd.drawCircle(x, y - 1, 12, TFT_YELLOW);
  } else if (kind == 2) {
    // Limonata para uretir.
    lcd.fillRoundRect(x - 10, y - 10, 20, 22, 3, C565(245, 205, 55));
    lcd.drawRoundRect(x - 10, y - 10, 20, 22, 3, TFT_WHITE);
    lcd.drawLine(x + 1, y - 10, x + 7, y - 22, TFT_CYAN);
    lcd.fillCircle(x - 5, y - 5, 4, C565(245, 245, 160));
    lcd.drawCircle(x - 5, y - 5, 4, TFT_WHITE);
    lcd.fillCircle(x - 3, y + 2, 2, TFT_BLACK);
    lcd.fillCircle(x + 4, y + 2, 2, TFT_BLACK);
    lcd.drawFastHLine(x - 2, y + 7, 7, TFT_BLACK);
  }
}

static void sodaDefenseDrawEnemy(int x, int y) {
  // Dusman artik gazoz kutusu: kirmizi kutu, acikmis yuz ve acma halkasi.
  lcd.fillRoundRect(x - 10, y - 12, 20, 24, 4, C565(190, 28, 42));
  lcd.drawRoundRect(x - 10, y - 12, 20, 24, 4, C565(255, 170, 170));
  lcd.fillRect(x - 7, y - 8, 14, 3, C565(245, 90, 95));
  lcd.drawFastHLine(x - 6, y - 14, 12, TFT_LIGHTGREY);
  lcd.drawLine(x - 7, y - 4, x - 2, y - 2, TFT_WHITE);
  lcd.drawLine(x + 7, y - 4, x + 2, y - 2, TFT_WHITE);
  lcd.fillCircle(x - 4, y, 2, TFT_WHITE);
  lcd.fillCircle(x + 4, y, 2, TFT_WHITE);
  lcd.fillCircle(x - 4, y, 1, TFT_BLACK);
  lcd.fillCircle(x + 4, y, 1, TFT_BLACK);
  lcd.drawFastHLine(x - 4, y + 7, 8, TFT_WHITE);
}

void drawSodaDefenseScreen() {
  uint16_t bg = C565(15, 28, 25);
  uint16_t board = C565(35, 65, 48);
  lcd.fillScreen(bg);
  lcd.fillRect(0, 0, 320, 28, C565(35, 48, 40));
  lcd.fillRoundRect(5, 3, 48, 22, 4, C565(100, 35, 40));
  lcd.drawRoundRect(5, 3, 48, 22, 4, TFT_WHITE);
  lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(100, 35, 40));
  lcd.setCursor(14, 10); lcd.print("GERI");
  lcd.setTextColor(C565(190, 245, 170), C565(35, 48, 40));
  lcd.setCursor(66, 9); lcd.print("GAZOZLARA KARSI SAVUNMA");
  lcd.setTextColor(TFT_YELLOW, C565(35, 48, 40));
  lcd.setCursor(251, 9); lcd.printf("$%d", sodaDefenseMoney);

  // Dort savunma seridi ve bes yerlesim noktasi
  for (int lane = 0; lane < SODA_LANES; lane++) {
    int cy = sodaDefenseLaneY(lane);
    lcd.fillRoundRect(6, cy - 14, 308, 28, 4, (lane & 1) ? C565(43, 76, 55) : board);
    lcd.drawFastHLine(8, cy + 14, 304, C565(80, 115, 80));
    lcd.setTextColor(C565(170, 195, 170), (lane & 1) ? C565(43, 76, 55) : board);
    lcd.setCursor(9, cy - 3); lcd.printf("%d", lane + 1);
    for (int col = 0; col < SODA_COLS; col++) {
      int cx = sodaDefenseCellX(col);
      lcd.drawRoundRect(cx - 22, cy - 13, 44, 26, 4, C565(72, 105, 75));
      uint8_t unit = sodaDefenseUnits[lane][col];
      if (unit) sodaDefenseDrawUnit(unit, cx, cy);
    }
  }

  // Sagdan gelen dusman gazozlar
  for (int i = 0; i < SODA_MAX_ENEMIES; i++) {
    if (sodaDefenseEnemies[i].active) {
      int ex = (int)sodaDefenseEnemies[i].x;
      int ey = sodaDefenseLaneY(sodaDefenseEnemies[i].lane);
      sodaDefenseDrawEnemy(ex, ey);
      lcd.fillRect(ex - 9, ey - 17, 18, 3, C565(55, 45, 45));
      int hpw = constrain((int)(18.0f * sodaDefenseEnemies[i].hp / 4.0f), 0, 18);
      if (hpw > 0) lcd.fillRect(ex - 9, ey - 17, hpw, 3, TFT_GREEN);
    }
  }

  // Cay kasiklari ve guclu cay atislari
  for (int i = 0; i < SODA_MAX_SHOTS; i++) {
    if (!sodaDefenseShots[i].active) continue;
    int sx = (int)sodaDefenseShots[i].x;
    int sy = sodaDefenseLaneY(sodaDefenseShots[i].lane);
    if (sodaDefenseShots[i].kind == 1) {
      lcd.drawLine(sx - 4, sy - 2, sx + 4, sy + 2, TFT_LIGHTGREY);
      lcd.fillCircle(sx + 5, sy + 2, 2, TFT_YELLOW);
    } else {
      lcd.drawLine(sx - 4, sy - 2, sx + 4, sy + 2, TFT_YELLOW);
      lcd.fillCircle(sx + 5, sy + 2, 2, TFT_WHITE);
    }
  }

  // Bilgi satiri
  uint16_t infoBg = C565(20, 35, 30);
  lcd.fillRect(0, 171, 320, 15, infoBg);
  lcd.setTextColor(TFT_WHITE, infoBg);
  unsigned long elapsed = millis() - sodaDefenseStart;
  int secondsLeft = (int)((sodaDefenseDuration > elapsed ? sodaDefenseDuration - elapsed : 0) / 1000UL);
  lcd.setCursor(8, 175); lcd.printf("SURE %02d:%02d", secondsLeft / 60, secondsLeft % 60);
  lcd.setCursor(133, 175); lcd.printf("GAZOZ: %u", (unsigned int)sodaDefenseKills);

  // Birim secim dugmeleri
  const int bx[3] = {5, 111, 217};
  const uint16_t bc[3] = {C565(175, 45, 55), C565(145, 90, 45), C565(205, 170, 35)};
  const char* names[3] = {"CAY", "LIMONATA", "CAY+"};
  for (int i = 0; i < 3; i++) {
    int kind = i + 1;
    bool chosen = sodaDefenseSelected == kind;
    lcd.fillRoundRect(bx[i], 190, 98, 44, 5, chosen ? C565(65, 105, 70) : bc[i]);
    lcd.drawRoundRect(bx[i], 190, 98, 44, 5, chosen ? TFT_YELLOW : TFT_WHITE);
    lcd.setTextColor(TFT_WHITE, chosen ? C565(65, 105, 70) : bc[i]);
    lcd.setCursor(bx[i] + 8, 198); lcd.print(names[i]);
    lcd.setCursor(bx[i] + 8, 216); lcd.printf("$%d", sodaDefenseUnitCost(kind));
  }

  if (sodaDefenseFinished) {
    lcd.fillRoundRect(58, 65, 204, 102, 8, C565(20, 30, 25));
    lcd.drawRoundRect(58, 65, 204, 102, 8, sodaDefenseWon ? TFT_GREEN : TFT_RED);
    lcd.setTextSize(2); lcd.setTextColor(sodaDefenseWon ? TFT_GREEN : TFT_RED, C565(20, 30, 25));
    lcd.setCursor(sodaDefenseWon ? 113 : 102, 78);
    lcd.print(sodaDefenseWon ? "KAZANDIN!" : "OYUN BITTI");
    lcd.setTextSize(1); lcd.setTextColor(TFT_WHITE, C565(20, 30, 25));
    lcd.setCursor(93, 109); lcd.print(sodaDefenseWon ? "Canavar savunmasi basarili!" : "Canavarlar savunmayi asti.");
    lcd.fillRoundRect(111, 132, 98, 25, 5, C565(45, 105, 65));
    lcd.drawRoundRect(111, 132, 98, 25, 5, TFT_WHITE);
    lcd.setCursor(132, 141); lcd.print("YENIDEN OYNA");
  }
}


// Akilli yenileme: tam ekran yerine yalnizca hareket eden nesnelerin
// bulundugu seritleri temizler ve o seritlerin icerigini yeniden cizer.
static void sodaDefenseDrawSmart(uint8_t dirtyMask) {
  uint16_t board = C565(35, 65, 48);
  for (int lane = 0; lane < SODA_LANES; lane++) {
    if (!(dirtyMask & (1U << lane))) continue;
    int cy = sodaDefenseLaneY(lane);
    uint16_t laneBg = (lane & 1) ? C565(43, 76, 55) : board;
    lcd.fillRect(0, cy - 17, 320, 32, C565(15, 28, 25));
    lcd.fillRoundRect(6, cy - 14, 308, 28, 4, laneBg);
    lcd.drawFastHLine(8, cy + 14, 304, C565(80, 115, 80));
    lcd.setTextSize(1);
    lcd.setTextColor(C565(170, 195, 170), laneBg);
    lcd.setCursor(9, cy - 3); lcd.printf("%d", lane + 1);
    for (int col = 0; col < SODA_COLS; col++) {
      int cx = sodaDefenseCellX(col);
      lcd.drawRoundRect(cx - 22, cy - 13, 44, 26, 4, C565(72, 105, 75));
      uint8_t unit = sodaDefenseUnits[lane][col];
      if (unit) sodaDefenseDrawUnit(unit, cx, cy);
    }
    for (int e = 0; e < SODA_MAX_ENEMIES; e++) {
      if (!sodaDefenseEnemies[e].active || sodaDefenseEnemies[e].lane != lane) continue;
      int ex = (int)sodaDefenseEnemies[e].x;
      sodaDefenseDrawEnemy(ex, cy);
      lcd.fillRect(ex - 9, cy - 17, 18, 3, C565(55, 45, 45));
      int hpw = constrain((int)(18.0f * sodaDefenseEnemies[e].hp / 4.0f), 0, 18);
      if (hpw > 0) lcd.fillRect(ex - 9, cy - 17, hpw, 3, TFT_GREEN);
    }
    for (int p = 0; p < SODA_MAX_SHOTS; p++) {
      if (!sodaDefenseShots[p].active || sodaDefenseShots[p].lane != lane) continue;
      int sx = (int)sodaDefenseShots[p].x;
      if (sodaDefenseShots[p].kind == 1) {
        lcd.drawLine(sx - 4, cy - 2, sx + 4, cy + 2, TFT_LIGHTGREY);
        lcd.fillCircle(sx + 5, cy + 2, 2, TFT_YELLOW);
      } else {
        lcd.drawLine(sx - 4, cy - 2, sx + 4, cy + 2, TFT_YELLOW);
        lcd.fillCircle(sx + 5, cy + 2, 2, TFT_WHITE);
      }
    }
  }

  // Degisen ust bilgi alanlari ve zaman/istatistik satiri.
  uint16_t topBg = C565(35, 48, 40);
  lcd.fillRect(244, 3, 73, 23, topBg);
  lcd.setTextSize(1); lcd.setTextColor(TFT_YELLOW, topBg);
  lcd.setCursor(251, 9); lcd.printf("$%d", sodaDefenseMoney);
  uint16_t infoBg = C565(20, 35, 30);
  lcd.fillRect(0, 171, 320, 15, infoBg);
  lcd.setTextColor(TFT_WHITE, infoBg);
  unsigned long elapsed = millis() - sodaDefenseStart;
  int secondsLeft = (int)((sodaDefenseDuration > elapsed ? sodaDefenseDuration - elapsed : 0) / 1000UL);
  lcd.setCursor(8, 175); lcd.printf("SURE %02d:%02d", secondsLeft / 60, secondsLeft % 60);
  lcd.setCursor(133, 175); lcd.printf("GAZOZ: %u", (unsigned int)sodaDefenseKills);
}

void handleSodaDefenseTouch(int x, int y) {
  if (inRect(x, y, 5, 3, 48, 22)) {
    homePage = 1;
    showMenu();
    return;
  }
  if (sodaDefenseFinished) {
    if (inRect(x, y, 111, 132, 98, 25)) showSodaDefense();
    return;
  }

  if (y >= 190 && y <= 235) {
    if (x >= 5 && x < 103) sodaDefenseSelected = 1;
    else if (x >= 111 && x < 209) sodaDefenseSelected = 2;
    else if (x >= 217 && x < 315) sodaDefenseSelected = 3;
    drawSodaDefenseScreen();
    return;
  }

  if (x >= 8 && x <= 270 && y >= 35 && y <= 165) {
    int col = (x - 8) / 52;
    int lane = (y - 35) / 32;
    if (col >= 0 && col < SODA_COLS && lane >= 0 && lane < SODA_LANES) {
      if (sodaDefenseUnits[lane][col] != 0) return;
      int cost = sodaDefenseUnitCost(sodaDefenseSelected);
      if (sodaDefenseMoney >= cost) {
        sodaDefenseMoney -= cost;
        sodaDefenseUnits[lane][col] = (uint8_t)sodaDefenseSelected;
        sodaDefenseLastAction[lane][col] = millis();
        drawSodaDefenseScreen();
      }
    }
  }
}

void sodaDefenseTick() {
  if (state != ST_SODA_DEFENSE || sodaDefenseFinished) return;
  unsigned long now = millis();
  float dt = (now - sodaDefenseLastTick) / 1000.0f;
  if (dt > 0.20f) dt = 0.20f;
  sodaDefenseLastTick = now;
  uint8_t dirtyMask = 0;
  // Hareket etmeden onceki konumlar da yenileme alanina dahil edilir.
  for (int e = 0; e < SODA_MAX_ENEMIES; e++)
    if (sodaDefenseEnemies[e].active) dirtyMask |= (uint8_t)(1U << sodaDefenseEnemies[e].lane);
  for (int p = 0; p < SODA_MAX_SHOTS; p++)
    if (sodaDefenseShots[p].active) dirtyMask |= (uint8_t)(1U << sodaDefenseShots[p].lane);

  // Limonata bardaklari para uretir.
  for (int lane = 0; lane < SODA_LANES; lane++) {
    for (int col = 0; col < SODA_COLS; col++) {
      if (sodaDefenseUnits[lane][col] == 2 && now - sodaDefenseLastAction[lane][col] >= 5000UL) {
        sodaDefenseLastAction[lane][col] = now;
        sodaDefenseMoney += 25;
        if (sodaDefenseMoney > 999) sodaDefenseMoney = 999;
      }
    }
  }

  // Cay ve guclu cay savunucularinin atislari.
  for (int lane = 0; lane < SODA_LANES; lane++) {
    for (int col = 0; col < SODA_COLS; col++) {
      uint8_t unit = sodaDefenseUnits[lane][col];
      if (unit != 1 && unit != 3) continue;
      unsigned long rate = (unit == 3) ? 800UL : 1250UL;
      if (now - sodaDefenseLastAction[lane][col] < rate) continue;
      int sourceX = sodaDefenseCellX(col);
      bool targetFound = false;
      float nearestX = 400.0f;
      for (int e = 0; e < SODA_MAX_ENEMIES; e++) {
        if (!sodaDefenseEnemies[e].active || sodaDefenseEnemies[e].lane != lane) continue;
        if (sodaDefenseEnemies[e].x > sourceX + 8 && sodaDefenseEnemies[e].x < nearestX) {
          nearestX = sodaDefenseEnemies[e].x;
          targetFound = true;
        }
      }
      if (!targetFound) continue;
      for (int p = 0; p < SODA_MAX_SHOTS; p++) {
        if (!sodaDefenseShots[p].active) {
          sodaDefenseShots[p].active = true;
          sodaDefenseShots[p].x = sourceX + 13;
          sodaDefenseShots[p].lane = lane;
          sodaDefenseShots[p].kind = (unit == 3) ? 2 : 1;
          sodaDefenseLastAction[lane][col] = now;
          break;
        }
      }
    }
  }

  // Mermiler hedeflere ulasir.
  for (int p = 0; p < SODA_MAX_SHOTS; p++) {
    if (!sodaDefenseShots[p].active) continue;
    sodaDefenseShots[p].x += 155.0f * dt;
    if (sodaDefenseShots[p].x > 320) {
      sodaDefenseShots[p].active = false;
      continue;
    }
    for (int e = 0; e < SODA_MAX_ENEMIES; e++) {
      if (!sodaDefenseEnemies[e].active || sodaDefenseEnemies[e].lane != sodaDefenseShots[p].lane) continue;
      if (fabsf(sodaDefenseEnemies[e].x - sodaDefenseShots[p].x) < 10.0f) {
        sodaDefenseEnemies[e].hp -= (sodaDefenseShots[p].kind == 2) ? 2 : 1;
        sodaDefenseShots[p].active = false;
        if (sodaDefenseEnemies[e].hp <= 0) {
          sodaDefenseEnemies[e].active = false;
          sodaDefenseKills++;
          sodaDefenseMoney += 10;
          if (sodaDefenseMoney > 999) sodaDefenseMoney = 999;
        }
        break;
      }
    }
  }

  // Yeni canavar dalgasi.
  unsigned long spawnRate = (now - sodaDefenseStart > 60000UL) ? 2600UL : 3900UL;
  if (now - sodaDefenseLastSpawn >= spawnRate) {
    for (int e = 0; e < SODA_MAX_ENEMIES; e++) {
      if (!sodaDefenseEnemies[e].active) {
        sodaDefenseEnemies[e].active = true;
        sodaDefenseEnemies[e].x = 304.0f;
        sodaDefenseEnemies[e].lane = (uint8_t)random(0, SODA_LANES);
        dirtyMask |= (uint8_t)(1U << sodaDefenseEnemies[e].lane);
        sodaDefenseEnemies[e].hp = (now - sodaDefenseStart > 60000UL) ? 4 : 3;
        sodaDefenseEnemies[e].speed = (now - sodaDefenseStart > 60000UL) ? 19.0f : 15.0f;
        sodaDefenseLastSpawn = now;
        break;
      }
    }
  }

  // Dusman gazozlar sola ilerler; savunma hattini gecen olursa oyun biter.
  for (int e = 0; e < SODA_MAX_ENEMIES; e++) {
    if (!sodaDefenseEnemies[e].active) continue;
    sodaDefenseEnemies[e].x -= sodaDefenseEnemies[e].speed * dt;
    if (sodaDefenseEnemies[e].x < 12.0f) {
      sodaDefenseFinished = true;
      sodaDefenseWon = false;
      break;
    }
  }

  if (now - sodaDefenseStart >= sodaDefenseDuration) {
    sodaDefenseFinished = true;
    sodaDefenseWon = true;
  }

  // Guncelleme sonrasinda da aktif seritleri isaretle; boylece yeni/son kalan
  // nesnelerin eski kareleri kacirilmaz.
  for (int e = 0; e < SODA_MAX_ENEMIES; e++) if (sodaDefenseEnemies[e].active) dirtyMask |= (uint8_t)(1U << sodaDefenseEnemies[e].lane);
  for (int p = 0; p < SODA_MAX_SHOTS; p++) if (sodaDefenseShots[p].active) dirtyMask |= (uint8_t)(1U << sodaDefenseShots[p].lane);

  // 40 ms yenileme: daha akici hareket; yalnizca degisen seritler cizilir.
  if (now - sodaDefenseLastDraw >= 40UL || sodaDefenseFinished) {
    sodaDefenseLastDraw = now;
    if (sodaDefenseFinished) drawSodaDefenseScreen();
    else if (dirtyMask) sodaDefenseDrawSmart(dirtyMask);
    else {
      // Nesne hareketi olmasa da sure sayacini guncelle.
      sodaDefenseDrawSmart(0);
    }
  }
}
