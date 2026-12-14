//*****************************************************************************
//*************************--Horloge Avancée klm V30--*************************
//**************************--Ecran TFT 320 x 240--****************************
//**** Date - Heure - Température - Humidité - Phase de la Lune - Marées ******
//************ Courbes Temp & Hum sur 10 jours / 1 mois / 3 mois un an ********
//*****************************************************************************
//************ Stockage échantillons toutes les 15 minutes sur SD *************
//*****************************************************************************
//************* Plein écran température avec anti-aliasing 1-bit **************
//***************************** écran Marées ********************************** 
//****************** Fichier des Marées annuelles sur la SD *******************
//**************** boutons Menu pour naviguer entre les écrans ****************
//************************ Menu réglages (boutons + & -) ********************** 
//*****************************************************************************
// ----------------- reglage date & heure vers ligne 2600 ---------------------

#include <UTFT.h>
#include <URTouch.h>
#include <SD.h>
#include <RTClib.h>
#include "TideTypes.h"
#include <DHT.h>
#include <Wire.h>
#include <EEPROM.h>
#include <math.h>

// --------------------------------------------------------------------------
// Prototypes (sécurise la compilation multi-onglets .ino)
// --------------------------------------------------------------------------
void updateDHTIfNeeded();
void cycleScreen(int8_t dir);
void showScreen(uint8_t screenId);

#if defined(ARDUINO_ARCH_AVR)
#include <avr/pgmspace.h>
#endif
#if !defined(pgm_read_byte)
#define pgm_read_byte(addr) (*(const unsigned char *)(addr))
#endif


// --------------------------------------------------------------------------
// ------------------ Initialisation écran TFT & tactile --------------------
// --------------------------------------------------------------------------

UTFT myGLCD(ITDB32S, 38, 39, 40, 41);
URTouch myTouch(6, 5, 4, 3, 2);

extern uint8_t SmallFont[];
extern uint8_t BigFont[];
extern uint8_t SevenSegNumFont[];

// --------------------------------------------------------------------------
// ------------------ Capteurs / RTC / SD -----------------------------------
// --------------------------------------------------------------------------

RTC_DS1307 rtc;
#define DHTPIN 12
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

const float TEMP_CAL_OFFSET = -0.6f; // Calibration température (°C) : ajuster si besoin

// -----------------------------------------------------------------------------
// ------------------ Fichiers RAW des phases lunaires -------------------------
// -----------------------------------------------------------------------------

const char* rawFiles[]     = { "P1.RAW","P2.RAW","P3.RAW","P4.RAW","P5.RAW","P6.RAW","P7.RAW","P8.RAW" };
const char* rawZoomFiles[] = { "P1ZOOM.RAW","P2ZOOM.RAW","P3ZOOM.RAW","P4ZOOM.RAW","P5ZOOM.RAW","P6ZOOM.RAW","P7ZOOM.RAW","P8ZOOM.RAW" };

// -----------------------------------------------------------------------------
// ------------------------- Noms textuels des phases --------------------------
// -----------------------------------------------------------------------------

const char* phasesLune[] = {
  "Nouvelle Lune", "Premier Croissant", "Premier Quartier", "Gibbeuse Croissante",
  "Pleine Lune", "Gibbeuse Decroissante", "Dernier Quartier", "Dernier Croissant"
};

// --------------------------------------------------------------------------
// ---------------------- Dimensions image et écran -------------------------
// --------------------------------------------------------------------------

const int IMG_WIDTH  = 100;
const int IMG_HEIGHT = 100;
const int IMG_ZOOM_W = 200;
const int IMG_ZOOM_H = 200;
const int SCREEN_W   = 320;
const int SCREEN_H   = 240;
const int GLOBAL_OFFSET_Y = 15;
// -----------------------------------------------------------------------------
// --------------------------- Surprise anniversaire ---------------------------
// Changer ici la date (jour/mois) de l'effet "coeurs" sur l'écran général.
// -----------------------------------------------------------------------------

const uint8_t BDAY_DAY   = 0;   // 0 = désactivé
const uint8_t BDAY_MONTH = 0;
const int IMG_X = (SCREEN_W - IMG_WIDTH) / 2;
const int IMG_Y = 70 + GLOBAL_OFFSET_Y;

// --------------------------------------------------------------------------
// --------------------- Coordonnées fixes pour texte -----------------------
// --------------------------------------------------------------------------

#define TEMP_X 40
#define TEMP_Y 120
#define HUM_X 240
#define HUM_Y 120

// --------------------------------------------------------------------------
// ------------------------ Variables mémoires ------------------------------
// --------------------------------------------------------------------------

int lastPhase = -1;
float lastTemp = 0.0;
int lastHum = 0;
int lastMinute = -1;

// --- Boutons ---
#define BTN_MENU  A7
#define BTN_PLUS  A8
#define BTN_MINUS A9

// --- Ecrans ---
enum ScreenId : uint8_t { SCR_GENERAL, SCR_COURBES, SCR_MAREES, SCR_ZOOM_LUNE, SCR_TEMPERATURE };
ScreenId currentScreen = SCR_GENERAL;

unsigned long lastBtnMs = 0;
const unsigned long BTN_DEBOUNCE_MS = 160;
uint8_t lastMenuState  = HIGH;
unsigned long lastMaregrammeMs = 0;
const unsigned long MAREGRAMME_REFRESH_MS = 10UL * 60UL * 1000UL; // 10 minutes
// --- Navigation marégramme (par événements de marée autour de "maintenant") ---
// 0 = événement le plus proche de l'heure RTC, +1 = suivant, -1 = précédent, etc.
int16_t maregrammeOffsetEvents = 0;
const int16_t MAREGRAMME_MAX_OFFSET_EVENTS = 2000; // sécurité (année complète = OK)

// ---------------------------------------------------------------------------
// ---------------------- Réglage localité (Marégramme) ----------------------
// ---------------------------------------------------------------------------
const uint8_t TIDE_LOC_COUNT = 4;

// Noms affichés
const char* const TIDE_LOC_NAMES[TIDE_LOC_COUNT] = {
  "Saint Cast",
  "Saint Malo",
  "Cancale",
  "Granville"
};

// Fichiers SD (format 8.3) : code de la localité + année de l'horloge sur 2 chiffres
// (CA27.TXT pour Cancale en 2027). Chaque année, il suffit de déposer les nouveaux fichiers sur la carte.
const char* const TIDE_LOC_CODES[TIDE_LOC_COUNT] = { "SC", "SM", "CA", "GR" };

// Position des points rouge SUR L'IMAGE LOCAL.RAW
const int16_t TIDE_LOC_X[TIDE_LOC_COUNT] = {  57, 117, 157, 227 };
const int16_t TIDE_LOC_Y[TIDE_LOC_COUNT] = { 170, 160, 146,  76 };

// Localité courante (Cancale par défaut)
uint8_t tideLocIndex = 2;

// Mode “réglage localité” actif ?
bool tideLocMode = false;

// Helpers (utilisés par l'écran et le parsing SD)
DateTime nowLocal();
const char* getTideFileName() {
  static char nom[9];   // "XXAA.TXT" + '\0'
  snprintf(nom, sizeof(nom), "%s%02d.TXT", TIDE_LOC_CODES[tideLocIndex], (int)(nowLocal().year() % 100));
  return nom;
}
const char* getTideLocName()  { return TIDE_LOC_NAMES[tideLocIndex]; }

unsigned long lastGraphMs = 0;
const unsigned long GRAPH_REFRESH_MS = 15UL * 60UL * 1000UL; // 15 minutes
// ---------------------------------------------------------------------------
// ------------------ Zoom Courbes (Temp/Hum) --------------------------------
// 0 = normal (10 jours), 1 = 20 jours, 2 = ~70 jours, 3 = ~300 jours
// (grille identique, seule l'échelle change)
// ---------------------------------------------------------------------------
uint8_t graphZoomLevel = 0;
const uint8_t GRAPH_ZOOM_MAX = 4;
const uint16_t GRAPH_ZOOM_SPAN_DAYS[GRAPH_ZOOM_MAX + 1] = { 1, 3, 9, 18, 37 };
unsigned long lastZoomLuneMs = 0;
const unsigned long ZOOM_LUNE_REFRESH_MS = 60UL * 60UL * 1000UL; // 1 heure
unsigned long lastTempScreenMs = 0;
int lastDisplayedTemp10Full = 9999; // plein écran : temp*10 affichée (ex: 215 = 21.5°C)
const unsigned long TEMP_SCREEN_REFRESH_MS = 30UL * 1000UL; // 30 secondes
uint8_t lastPlusState  = HIGH;
uint8_t lastMinusState = HIGH;
volatile int8_t navRequest = 0; // 0=rien, +1=suivant, -1=precedent, 2=retour general
int lastDisplayedTempInt = 9999; // valeur impossible, force un 1er affichage
int lastDisplayedTemp10General = 9999; // température*10 affichée sur écran général (ex: 215 = 21.5°C)
int lastDisplayedHumGeneral     = 9999; // hum affichée sur écran général
unsigned long lastGeneralTHMs   = 0;    // timer refresh zone temp/hum (écran général)

// -----------------------------------------------------------------------------
// --------------------------- Mode réglages Horloge ---------------------------
// -----------------------------------------------------------------------------
bool setupMode = false;

enum SetupField : uint8_t { SF_HOUR, SF_MIN, SF_DAY, SF_MONTH, SF_YEAR };
SetupField setupField = SF_HOUR;

int editHour = 0, editMin = 0, editDay = 1, editMonth = 1, editYear = 2026;

// --- Entrée/sortie réglages via combo PLUS+MINUS ---
unsigned long comboPressStartMs = 0;
bool comboPressing = false;
bool comboFired = false;
const unsigned long COMBO_HOLD_MS = 250UL; // durée à maintenir + et - (ms)
bool comboLock = false; // évite les bascules en boucle : combo re-armé uniquement après relâchement (+ et - HIGH)
// Combo : n'autoriser le maintien que si on a bien vu un appui sur + ET sur -
bool comboPlusSeen  = false;  // front HIGH->LOW vu sur +
bool comboMinusSeen = false;  // front HIGH->LOW vu sur -

const unsigned long SETUP_TIMEOUT_MS  = 5UL * 60UL * 1000UL; // 5 min
const unsigned long SETUP_BLINK_MS    = 500UL;              // clignote

unsigned long lastSetupActionMs = 0;
unsigned long lastBlinkMs = 0;
bool blinkOn = true;


// ---------------------------------------------------------------------------
// ------------------ Timer lecture DHT (anti-spam DHT11) --------------------
// ---------------------------------------------------------------------------
const unsigned long DHT_INTERVAL_MS = 10000UL; // 10 secondes --> interval de lecture du DHT22
unsigned long lastDhtReadMillis = 0;
static uint8_t dhtFailStreak = 0;
static unsigned long lastDhtOkMs = 0;

// --------------------------------------------------------------------------
// -------------------------- Couleur texte ---------------------------------
// --------------------------------------------------------------------------

#define TXT_COLOR_R 255
#define TXT_COLOR_G 255
#define TXT_COLOR_B 255

// --------------------------------------------------------------------------
// ------------------------------ Zoom --------------------------------------
// --------------------------------------------------------------------------
const unsigned long ZOOM_DURATION_MS = 15000UL; // 15 s

// ---------------------------------------------------------------------------
// ------------------ Historique / échantillonnage ---------------------------
// ---------------------------------------------------------------------------

#define DAYS_HISTORY 10  // 10 jours

const unsigned long SAMPLE_INTERVAL_MS = 15UL * 60UL * 1000UL; // 15 minutes
unsigned long lastSampleMillis = 0;

// --- Cache des séries du graphique (évite de rescanner la SD à chaque zoom) ---
// Slot = unixtime / 900 (15 min). Tant que le slot ne change pas, on réutilise les valeurs calculées.
static float graphCacheT[GRAPH_ZOOM_MAX + 1][DAYS_HISTORY];
static float graphCacheH[GRAPH_ZOOM_MAX + 1][DAYS_HISTORY];
static uint32_t graphCacheSlot[GRAPH_ZOOM_MAX + 1];


// ---------------------------------------------------------------------------
// ------------------ Delta Temp/Hum : 24h vs 7j (sans recouvrement) ----------
// ---------------------------------------------------------------------------

float deltaTemp24h_7j = 0.0f;
float deltaHum24h_7j  = 0.0f;
bool  delta24h7jValid = false;

// anti double-calcul (clé AAAAMMJJ)
uint32_t lastDeltaCalcDayKey = 0;

// seuils (DHT11 => éviter d'être trop "nerveux")
const float DELTA_TEMP_STABLE = 0.5f;  // <= 0.5°C => vert
const float DELTA_HUM_STABLE  = 3.0f;  // (pas affiché pour l'instant, mais prêt)


// ---------------------------------------------------------------------------
// ------------stockage en RAM (accumulateurs journaliers)--------------------
// ---------------------------------------------------------------------------

float daySumTemp = 0.0;
unsigned int dayCountTemp = 0;
float daySumHum = 0.0;
unsigned int dayCountHum = 0;
uint8_t lastSavedDayOfMonth = 0; 

// pour éviter double sauvegarde sur la même date

// tableaux historiques (10 jours) = moyennes journalières

float tempDailyAvg[DAYS_HISTORY];
float humDailyAvg[DAYS_HISTORY];

// Graph params (calculés au setup)

int GRAPH_W = 0;
int GRAPH_H = 0;
int GRAPH_TEMP_X = 0;
int GRAPH_TEMP_Y = 0;
int GRAPH_HUM_X = 0;
int GRAPH_HUM_Y = 0;

// EEPROM layout (simple)

const uint32_t EEPROM_MAGIC = 0x4B4C4D56; // "KLMV"
const int EEPROM_ADDR_MAGIC    = 0;
const int EEPROM_ADDR_TEMP     = EEPROM_ADDR_MAGIC + sizeof(uint32_t);
const int EEPROM_ADDR_HUM      = EEPROM_ADDR_TEMP + sizeof(float) * DAYS_HISTORY;
const int EEPROM_ADDR_LAST_DAY = EEPROM_ADDR_HUM + sizeof(float) * DAYS_HISTORY;

// -----------------------------------------------------------------------------
// ------------------------ Marées (XXAA.TXT, voir getTideFileName) ------------
// -----------------------------------------------------------------------------


TideEvent nextTide = {0,0,0,0,0,'?',0.0f,0,false};
TideEvent prevTide = {0,0,0,0,0,'?',0.0f,0,false};
int lastTideMinuteChecked = -1;

// ------------------------------------------------------------------------------
// --------------------------- PROTOTYPES ---------------------------------------
// ------------------------------------------------------------------------------
int calculerPhaseLunePrecise(int d,int m,int y,int h,int min,int s);
// --- UTFT: rendu SevenSeg agrandi (scale) ---
void printSevenSegScaled(const char* s, int x, int y, uint8_t scale, uint16_t fg565);
int  sevenSegTextWidth(const char* s, uint8_t scale);
int  sevenSegTextHeight(uint8_t scale);
void afficherHorloge();
// -----------------------------------------------------------------------------
// Poll léger des boutons pendant un dessin long (ex: image RAW)
// Retour : +1=PLUS, -1=MINUS, 2=MENU, 0=aucun
// -----------------------------------------------------------------------------
int8_t pollNavDuringDraw() {
  static unsigned long lastPollMs = 0;
  static uint8_t prevPlus = HIGH, prevMinus = HIGH, prevMenu = HIGH;

  unsigned long ms = millis();
  if (ms - lastPollMs < 60UL) return 0;  // ~16 polls/s
  lastPollMs = ms;

  uint8_t plusNow  = digitalRead(BTN_PLUS);
  uint8_t minusNow = digitalRead(BTN_MINUS);
  uint8_t menuNow  = digitalRead(BTN_MENU);
    // DEBUG boutons : affiche uniquement quand l'état change
  static uint8_t _dbgLastMenu = 255;
  if (menuNow != _dbgLastMenu) {
    _dbgLastMenu = menuNow;
    Serial.print("BTN_MENU state = ");
    Serial.println(menuNow == LOW ? "LOW (PRESSED)" : "HIGH (RELEASED)");
  }

  int8_t req = 0;

  // Détection d'appui : front descendant (HIGH -> LOW)
  if (prevMenu == HIGH && menuNow == LOW) req = +1;  // MENU = écran suivant

  prevPlus  = plusNow;
  prevMinus = minusNow;
  prevMenu  = menuNow;

  return req;
}

void afficherImageRAW(const char* filename,int posX,int posY,int width,int height);
void blitRAWRegion(const char* filename, int srcX, int srcY, int w, int h, int dstX, int dstY, int fullW);
void afficherLune(int phaseIndex,bool zoom=false);
void afficherHorloge();
void updateTempHumGeneral(bool force);
int8_t pollNavDuringDraw();
void afficherTemperaturePleinEcran();
void enterSetupMode(const DateTime &now);
void exitSetupMode(bool save);
void drawSetupScreen(bool forceRedraw);
void drawSetupBlinkOnly();
void setupAdvanceField();
void setupChangeValue(int delta);
void handleSetupModeButtons(unsigned long nowMs);
// ---- Réglage localité (Marégramme) ----
void enterTideLocMode();
void exitTideLocMode(bool apply);
void drawTideLocScreen(bool forceRedraw);
// ---------------------------------------
int couleurTemp(float tempC);
int couleurHum(float humPct);
void afficherMiniGraphs();
void dessinerGraphTemp();
void dessinerGraphHum();
void effacerGraphTemp();
void effacerGraphHum();
int mapFloatToInt(float v,float inMin,float inMax,int outMin,int outMax);
void loadHistoryFromEEPROM();
void saveHistoryToEEPROM();
void pushDailyAverage(float tempAvg,float humAvg);
void sampleSensorsToDayAccum();
DateTime nowLocal();
bool isBirthdayToday(const DateTime &localNow);
void drawHeartWallpaper();
void tryDailySaveIfNeeded(const DateTime &now);
bool meanSamplesFromSD(const DateTime &start, const DateTime &end, float &meanT, float &meanH, uint32_t &count);
void buildBinnedMeansFromSD(const DateTime &endT, uint16_t spanDays, float *outT, float *outH);
void tryDelta24h7jCalcIfNeeded(const DateTime &now);
void writeSampleToSD(const DateTime &now, float t, int h);
void afficherGraphHistorique10J();
void afficherMareesPlaceholder();
void afficherMaregramme();
bool getPrevTideEventFromSD(const DateTime &now, TideEvent &out);
bool getPrevNextTideFromSD(const DateTime &now, TideEvent &prevOut, TideEvent &nextOut);
bool getClosestTideEventFromSD(const DateTime &now, TideEvent &out);
bool getTideEventFromClosestWithOffset(const DateTime &now, int16_t offsetEvents, TideEvent &out);
bool loadTideEventsAround(const DateTime &center, int hoursBefore, int hoursAfter, TideEvent *events, int maxEvents, int &count);
float tideHeightInterpolated(uint32_t t, uint32_t t0, float h0, uint32_t t1, float h1);
bool parseTideLine(const char* line, TideEvent &e);
bool isEventAfterOrEqual(const DateTime &now, const TideEvent &e);
bool getNextTideEventFromSD(const DateTime &now, TideEvent &out);
DateTime tideEventToDateTime(const TideEvent &e);
bool getClosestTideEventFromSD(const DateTime &now, TideEvent &outClosest);
bool getTideEventFromClosestWithOffset(const DateTime &now, int16_t offsetEvents, TideEvent &outSel);
void drawTideArrow(bool isHigh, int x, int y);
void drawWaveIcon(int x, int y);

// -----------------------------------------------------------------------------
// ---- Fonction : color565 pour conversion RGB
// -----------------------------------------------------------------------------

word color565(byte r, byte g, byte b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

// ===== Fonctions déplacées dans les onglets .ino (V29) =====

// -----------------------------------------------------------------------------
// ---------------------------------- SETUP ------------------------------------
// -----------------------------------------------------------------------------

  void setup() {
  Serial.begin(115200);
  Serial1.begin(9600);   // vers l'ESP32 (optionnel) : TX1 = broche 18
  myGLCD.InitLCD();
  myGLCD.clrScr();
  myGLCD.setFont(SmallFont);

  myTouch.InitTouch();
  myTouch.setPrecision(PREC_MEDIUM);

  rtc.begin();
  dht.begin();
  

  pinMode(BTN_MENU, INPUT_PULLUP);
  pinMode(BTN_PLUS, INPUT_PULLUP);
  pinMode(BTN_MINUS, INPUT_PULLUP);
  lastMenuState  = digitalRead(BTN_MENU);
  lastPlusState  = digitalRead(BTN_PLUS);
  lastMinusState = digitalRead(BTN_MINUS);
  // -----------------------------------------------------------------------------------------------------------
  // -------------------- Sécurité boot : évite l'entrée automatique en réglages -------------------------------
  // - On verrouille le combo au démarrage ; il sera ré-armé seulement après relâchement complet (+ et - HIGH) -
  // -----------------------------------------------------------------------------------------------------------
  comboLock = (lastPlusState == LOW || lastMinusState == LOW);
  comboPressing = false;
  comboFired = false;
  comboPressStartMs = 0;

  // ------------------------------------------------------------------------
  // -- Anti-déclenchement : on démarre la fenêtre anti-rebond dès le boot --
  // ------------------------------------------------------------------------
  lastBtnMs = millis();

  if (!SD.begin(53)) {
    myGLCD.setFont(SmallFont);
    myGLCD.setColor(255, 0, 0);
    myGLCD.print("Erreur SD", 10, 10);
    while(1);
  }
  // ------------------------------------------------------------------------
// -- Init cache zoom graphique (force un premier calcul à l'ouverture) ----
// ------------------------------------------------------------------------
for (uint8_t z = 0; z <= GRAPH_ZOOM_MAX; z++) {
  graphCacheSlot[z] = 0xFFFFFFFFUL;
}

  // --------------------------------------------------------------------------
  // --------------------------------------------------------------------------
  // ---------------------------------------------------------------------------
  // ---------------------- LIGNE RÉGLAGE HEURE / DATE ------------------------
  //
  // rtc.adjust(DateTime(2026, 02, 18, 12, 16, 00));
  // <---- Décommenter cette ligne pour régler -------------------------------
  // --------------------------------------------------------------------------
  // -------Attention : penser à recommenter et televerser apres !-------------
  // --------------------------------------------------------------------------
  // --------------------------------------------------------------------------

  // --------------------------------------------------------------------------
  // ---------Calcul de la taille des mini-graph basés sur BigFont:------------
  // --------------------------------------------------------------------------

  myGLCD.setFont(BigFont);
  int bigCharW = myGLCD.getFontXsize();
  int bigCharH = myGLCD.getFontYsize();
  GRAPH_W = bigCharW * 3;
  GRAPH_H = bigCharH;

  GRAPH_TEMP_X = (TEMP_X - bigCharW);
  GRAPH_TEMP_Y = TEMP_Y + bigCharH + 6;
  GRAPH_HUM_X = HUM_X;
  GRAPH_HUM_Y = HUM_Y + bigCharH + 6;

  // ---------------------------------------------------------------------------
  // Tampon d'historique d'initialisation provenant de l'EEPROM (ou par défaut)-
  // ---------------------------------------------------------------------------

  loadHistoryFromEEPROM();

  // --------------------------------------------------------------
  // -----------------Initialisation  daily accumulators-----------
  // --------------------------------------------------------------
  daySumTemp = 0.0; dayCountTemp = 0;
  daySumHum = 0.0; dayCountHum = 0;

  if (lastSavedDayOfMonth == 0) {
    DateTime now = nowLocal();
    lastSavedDayOfMonth = (now.day()==1) ? 31 : now.day() - 1;
  }
  
  // ----------------------------------------------------------------
  // -------------------------Valeure Initiale-----------------------
  // ----------------------------------------------------------------

  float initT = dht.readTemperature();
  float initH = dht.readHumidity();
  if (!isnan(initT)) lastTemp = initT;
  if (!isnan(initH)) lastHum = round(initH);

  DateTime now = nowLocal();
  lastMinute = now.minute() - 1;
  afficherHorloge();

  // ----------------------------------------------------------------
  // -----------------initialize sampling timer----------------------
  // ----------------------------------------------------------------

  lastSampleMillis = millis();
}



// ----------------------------------------------------------------------------
// ------------------ LOOP ----------------------------------------------------
// ----------------------------------------------------------------------------
void loop() {
  DateTime now = nowLocal();
  unsigned long nowMs = millis();

  if (setupMode) { handleSetupModeButtons(nowMs); return; }

  // 1) Mise à jour des minutes sur l'affichage
if (now.minute() != lastMinute) {

  lastMinute = now.minute();

  if (lastTideMinuteChecked != now.minute()) {
    lastTideMinuteChecked = now.minute();

    // Ne rescanner la SD que si nécessaire :
    // - pas de next connu
    // - ou bien l'événement "next" est déjà passé (now > next)
    if (!nextTide.valid || !isEventAfterOrEqual(now, nextTide)) {
      getPrevNextTideFromSD(now, prevTide, nextTide);
    }
}

  if (currentScreen == SCR_GENERAL) {
    afficherHorloge();
    updateTempHumGeneral(true); // force juste après redraw général
  }
}
  // Sauvegarde quotidienne à 00:01 (historique 10 jours)
  tryDailySaveIfNeeded(now);

  // Calcul Δ à 09:00 (24h vs 7j)
  tryDelta24h7jCalcIfNeeded(now);

  // 2) rafraichissement Temp/Hum temporisé
    updateDHTIfNeeded();

  if (currentScreen == SCR_GENERAL) {
  updateTempHumGeneral(false);
  }  
  
  // 3 BIS) Rafraîchissement marégramme si l'écran "Marées" reste affiché
if (currentScreen == SCR_MAREES) {
  if (nowMs - lastMaregrammeMs >= MAREGRAMME_REFRESH_MS) {
    lastMaregrammeMs = nowMs;
    afficherMaregramme();
  }
}
// 2 BIS) Échantillonnage (toutes les 15 minutes) + log SD + accumulateurs journaliers
if (nowMs - lastSampleMillis >= SAMPLE_INTERVAL_MS) {
  lastSampleMillis = nowMs;
  sampleSensorsToDayAccum();
}

// 3 TER) Rafraîchissement "Courbes" (toutes les 15 min) si l'écran reste affiché
if (currentScreen == SCR_COURBES) {
  if (nowMs - lastGraphMs >= GRAPH_REFRESH_MS) {
    lastGraphMs = nowMs;
    afficherGraphHistorique10J();
  }
}

// 3 QUATER) Rafraîchissement "Zoom Lune" (toutes les 1 h) si l'écran reste affiché
if (currentScreen == SCR_ZOOM_LUNE) {
  if (nowMs - lastZoomLuneMs >= ZOOM_LUNE_REFRESH_MS) {
    lastZoomLuneMs = nowMs;

    int phaseIndexZoom = calculerPhaseLunePrecise(
      now.day(), now.month(), now.year(),
      now.hour(), now.minute(), now.second()
    );

    afficherLune(phaseIndexZoom, true);
  }
}

// 3 QUINQUIES) Rafraîchissement "Température" (toutes les 30 s) si l'écran reste affiché
if (currentScreen == SCR_TEMPERATURE) {
  if (nowMs - lastTempScreenMs >= TEMP_SCREEN_REFRESH_MS) {
    lastTempScreenMs = nowMs;

    // Met à jour si besoin (lecture DHT temporisée à 10 s)
    updateDHTIfNeeded();

    // Température arrondie au dixième (temp*10)
    int temp10 = (int)lround(lastTemp * 10.0f);

    // Redessiner seulement si la valeur affichée change
if (lastDisplayedTemp10Full == 9999 || temp10 != lastDisplayedTemp10Full) {
  Serial.print(F("[TEMP FULL redraw] old="));
  Serial.print(lastDisplayedTemp10Full);
  Serial.print(F(" new="));
  Serial.print(temp10);
  Serial.print(F(" lastTemp="));
  Serial.println(lastTemp, 3); // 3 décimales pour voir le micro-mouvement

  lastDisplayedTemp10Full = temp10;
  afficherTemperaturePleinEcran();
 }
   }
}

// ---------------------------------------------------------------------------------------------
// --4 BIS) Boutons (normal) : MENU court = écran suivant ; combo PLUS+MOINS = entrer réglages ;
// -------------------- PLUS/MOINS = navigation marégramme (écran marées) ----------------------
// -------------------- PLUS/MOINS = ZOOM courbes (écran courbes) ------------------------------
// ---------------------------------------------------------------------------------------------
{
  uint8_t menuNow  = digitalRead(BTN_MENU);
  uint8_t plusNow  = digitalRead(BTN_PLUS);
  uint8_t minusNow = digitalRead(BTN_MINUS);

  // -----------------------------------------------------------------------------
  // -- Mode réglage localité (uniquement Marégramme) -----------------------------
  // -----------------------------------------------------------------------------
  if (tideLocMode) {

    // MENU = valider + quitter
    if (lastMenuState == HIGH && menuNow == LOW && (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {
      lastBtnMs = nowMs;
      exitTideLocMode(true);

      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }

    // PLUS = localité suivante
    if (lastPlusState == HIGH && plusNow == LOW && (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {
      lastBtnMs = nowMs;
      tideLocIndex = (tideLocIndex + 1) % TIDE_LOC_COUNT;
      drawTideLocScreen(false);

      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }

    // MOINS = localité précédente
    if (lastMinusState == HIGH && minusNow == LOW && (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {
      lastBtnMs = nowMs;
      tideLocIndex = (tideLocIndex + TIDE_LOC_COUNT - 1) % TIDE_LOC_COUNT;
      drawTideLocScreen(false);

      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }

    // On bloque le reste tant qu'on est dans ce mode
    lastMenuState  = menuNow;
    lastPlusState  = plusNow;
    lastMinusState = minusNow;
    return;
  }

  // -----------------------------------------------------------------------------------------
  // -- Combo PLUS+MINUS (maintenir) -> entrer réglages  (ANTI-GLITCH) ------------------------
  // -- Tolère de micro-coupures (rebond) sans remettre le timer à zéro ----------------------
  // -- Après déclenchement : comboLock jusqu'au relâchement complet -------------------------
  // -----------------------------------------------------------------------------------------
  static bool comboRunning = false;
  static unsigned long comboLowStartMs = 0;
  static unsigned long comboHighStartMs = 0;
  const unsigned long COMBO_GLITCH_MS = 50UL; // tolérance micro-coupure

  // Déverrouillage : on attend un relâchement complet stable
  if (comboLock) {
    if (plusNow == HIGH && minusNow == HIGH) {
      if (comboHighStartMs == 0) comboHighStartMs = nowMs;
      if (nowMs - comboHighStartMs >= COMBO_GLITCH_MS) {
        comboLock = false;
        comboRunning = false;
        comboLowStartMs = 0;
        comboHighStartMs = 0;
      }
    } else {
      comboHighStartMs = 0;
    }
  }

  // Si pas verrouillé : gestion du combo
  if (!comboLock) {
    if (plusNow == LOW && minusNow == LOW) {
      // combo tenu
      comboHighStartMs = 0;

      if (!comboRunning) {
        comboRunning = true;
        comboLowStartMs = nowMs;
      } else {
        if (nowMs - comboLowStartMs >= COMBO_HOLD_MS) {
          comboLock = true;
          comboRunning = false;
          lastBtnMs = nowMs;

          if (currentScreen == SCR_MAREES) {
          enterTideLocMode();
          } else {
          enterSetupMode(now);
          }

          lastMenuState  = menuNow;
          lastPlusState  = plusNow;
          lastMinusState = minusNow;
          return;
        }
      }

      // Tant que + et - sont maintenus, aucune action individuelle
      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    } else {
      // pas les deux LOW : on tolère une courte coupure sans reset
      if (comboRunning) {
        if (comboHighStartMs == 0) comboHighStartMs = nowMs;
        if (nowMs - comboHighStartMs >= COMBO_GLITCH_MS) {
          comboRunning = false;
          comboLowStartMs = 0;
          comboHighStartMs = 0;
        }
      } else {
        comboHighStartMs = 0;
      }
    }
  }

  // -----------------------------------------------------------------------------------------
  // -- PLUS / MOINS en mode normal : navigation marégramme (uniquement sur l'écran marées) --
  // -----------------------------------------------------------------------------------------
  if (currentScreen == SCR_MAREES && (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {

  // ----------------------------
  // -- PLUS -> événement suivant
  // ----------------------------
  if (lastPlusState == HIGH && plusNow == LOW) {
    lastBtnMs = nowMs;

    maregrammeOffsetEvents++;
    if (maregrammeOffsetEvents > MAREGRAMME_MAX_OFFSET_EVENTS) maregrammeOffsetEvents = MAREGRAMME_MAX_OFFSET_EVENTS;

    afficherMaregramme();
    lastMaregrammeMs = nowMs;

    lastMenuState  = menuNow;
    lastPlusState  = plusNow;
    lastMinusState = minusNow;
    return;
  }

  // ----------------------------
  // -- MOINS -> événement précédent
  // ----------------------------
  if (lastMinusState == HIGH && minusNow == LOW) {
    lastBtnMs = nowMs;

    maregrammeOffsetEvents--;
    if (maregrammeOffsetEvents < -MAREGRAMME_MAX_OFFSET_EVENTS) maregrammeOffsetEvents = -MAREGRAMME_MAX_OFFSET_EVENTS;

    afficherMaregramme();
    lastMaregrammeMs = nowMs;

    lastMenuState  = menuNow;
    lastPlusState  = plusNow;
    lastMinusState = minusNow;
    return;
  }
}

  // -----------------------------------------------------------------------------------------
  // -- PLUS / MOINS en mode normal : ZOOM graphique (uniquement sur l'écran Courbes) --------
  // -----------------------------------------------------------------------------------------
  if (currentScreen == SCR_COURBES && (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {

    // MOINS -> dézoom (zoomLevel++)
    if (lastMinusState == HIGH && minusNow == LOW) {
      lastBtnMs = nowMs;

      if (graphZoomLevel < GRAPH_ZOOM_MAX) graphZoomLevel++;

      afficherGraphHistorique10J();
      lastGraphMs = nowMs;

      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }

    // PLUS -> re-zoom (zoomLevel--)
    if (lastPlusState == HIGH && plusNow == LOW) {
      lastBtnMs = nowMs;

      if (graphZoomLevel > 0) graphZoomLevel--;

      afficherGraphHistorique10J();
      lastGraphMs = nowMs;

      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }
  }

  // -----------------------------------------------------------------------------------
  // ------------------- MENU court uniquement -> écran suivant ------------------------
  // -- Boot-guard : ignore MENU tant que l'état relâché (HIGH) n'est pas stable -------
  // -- Anti-parasite : on exige un LOW stable pendant ~40ms avant de valider l'appui --
  // -----------------------------------------------------------------------------------
  static bool menuArmed = false;                 // devient true après relâchement stable au boot
  static unsigned long menuHighSinceMs = 0;      // timer de stabilité HIGH

  static bool menuLowTracking = false;
  static bool menuConsumed = false;
  static unsigned long menuLowSinceMs = 0;

  // --- Armement au démarrage : on attend HIGH stable 250ms ---
  if (!menuArmed) {
    if (menuNow == HIGH) {
      if (menuHighSinceMs == 0) menuHighSinceMs = nowMs;
      if (nowMs - menuHighSinceMs >= 250UL) {
        menuArmed = true;
      }
    } else {
      menuHighSinceMs = 0; // pas relâché -> on repart de zéro
    }

    // Pendant l'armement, on réinitialise les trackers et on ne déclenche rien
    menuLowTracking = false;
    menuConsumed = false;
  } else {
    // --- Anti-parasite : LOW stable ~40ms ---
    if (menuNow == LOW) {
      if (!menuLowTracking) {
        menuLowTracking = true;
        menuLowSinceMs = nowMs;
      }

      if (!menuConsumed &&
          (nowMs - menuLowSinceMs >= 40UL) &&
          (nowMs - lastBtnMs > BTN_DEBOUNCE_MS)) {
        menuConsumed = true;
        lastBtnMs = nowMs;
        cycleScreen(+1);
      }
    } else {
      // ------------------------------
      // -- Relâchement -> on réarme --
      // ------------------------------
      menuLowTracking = false;
      menuConsumed = false;
    }
  }

  lastMenuState  = menuNow;
  lastPlusState  = plusNow;
  lastMinusState = minusNow;
}

  // ----------------------------------------------------------------
  // -- 5) Détection tactile => Zoom lune ou Graphique plein écran --
  // ----------------------------------------------------------------
if (myTouch.dataAvailable()) {
  static unsigned long lastTouchMs = 0;

  // Anti-faux-touch : limite la fréquence + ignore coordonnées invalides
  if (nowMs - lastTouchMs < 600UL) {
    // ignore (trop rapproché)
  } else {
    myTouch.read();
    int x = myTouch.getX();
    int y = myTouch.getY();

    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
      lastTouchMs = nowMs;

    // -------------------------
    // -- Détection des zones --
    // -------------------------
    int zone = 0;
    if (x < 80) zone = 2;        // gauche = graph temp
    else if (x < 240) zone = 1;  // centre = lune
    else zone = 3;               // droite = graph hum

    Serial.print("Zone detectee: "); Serial.println(zone);

if (zone == 2 || zone == 3) {
  showScreen(SCR_COURBES);
  delay(250); // anti-rebond tactile
} else if (zone == 1) {
  showScreen(SCR_ZOOM_LUNE);
  delay(250); // anti-rebond tactile
}
      }
    }
  }

  delay(100);
}




// -------------------- KLM 27 Fevrier 2026 - V.30 ------------------------
//
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣀⣀⣀⣀⣀⣀⣀⣀⣀⣀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⡠⠴⠛⠛⠉⠉⠩⠥⠤⠤⠤⠄⢀⣉⣛⣷⣶⣦⣄⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠀⣠⠴⢊⡡⠖⠚⠦⣤⡄⠖⠂⠀⠀⠀⠀⠀⠀⢹⣏⠉⠛⢻⣿⣿⣦⣄⠀⠀⠀⠀⠀⠀⠀⠀⠀
//       ⠀⠀⠀⠀⠀⠀⠀⡠⢊⡵⠊⠁⢀⣀⣤⠾⠋⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀⠸⠿⢤⣈⡻⣿⣿⣿⣷⣦⣀⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⢀⣰⣯⠴⠉⠀⠉⠉⠉⠛⠳⠄⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⣤⣦⡀⠈⠉⢻⣿⣿⣿⠿⣿⣦⡀⠀⠀⠀⠀
//        ⠀⠀⠀⢠⠿⣿⠃⠀⠀⣤⠀⠀⢀⣤⣶⠶⣶⣶⣦⣄⢀⣠⠀⠀⠀⠀⠈⣿⠉⠙⢶⡄⠈⠻⣿⣍⠀⠀⠻⣷⡀⠀⠀⠀
//        ⠀⠀⢠⠎⡴⠁⠀⠀⣠⠏⠀⣠⡿⣫⠴⠛⠉⠉⠉⢿⣿⡇⠀⠀⠀⠀⠀⠘⠁⠀⠈⡇⠀⠀⠈⢻⡀⠀⠀⠸⣿⣆⠀⠀
//        ⠀⢀⠏⡼⠀⠀⠀⠐⠁⠀⣠⡟⠼⠁⠀⠀⠀⠀⠀⠈⠻⠋⠀⠀⠀⠀⠀⠀⠀⠀⢠⠇⠀⠀⠀⠀⢣⠀⣶⣶⣿⣿⡆⠀
//        ⢀⡎⣼⡇⠀⡀⠀⠀⠀⠻⣿⡇⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠀⠀⠀⠀⠀⠀⠀⢸⡏⠹⣿⣿⠀
//        ⣼⢰⣿⡇⢠⣷⢤⡀⠀⠀⢸⡇⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢸⠀⠀⠀⠀⠀⠀⠀⠀⠤⡀⠀⠀⢀⠀⣀⠈⢇⠀⣿⣿⣆
//        ⡇⣾⡿⠀⣿⠁⠀⠀⠀⠀⠀⢿⣄⠀⠀⠀⠀⠀⠀⠀⠀⠀⠛⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠑⢞⠀⢈⠃⠈⣿⣿⣿⢹
//        ⣇⣿⠁⠀⠹⡶⠖⠀⠀⠀⠀⠀⠹⣷⣦⣤⣔⣶⡶⠒⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠘⢤⣾⠀⢀⢸⣿⣿⣾
//        ⢹⣿⠀⠀⠀⠀⠀⠀⠛⠂⠀⠀⠀⠀⠀⠀⠙⣿⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⡀⠐⠊⠁⠀⠘⠃⠀⣿⣾⣿⣿⡟
//        ⠸⣿⡄⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠈⠁⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣤⠤⠼⠟⠻⣿⣿⡇
//        ⠀⢿⣇⠀⠃⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⢀⣴⠏⠀⡀⠀⠀⢀⣿⣿⠁⠀
//        ⠀⠘⣿⡀⠸⡀⠀⠀⢠⠃⠀⠀⠀⡀⠀⠀⠀⠘⣆⠀⠀⠀⠀⠘⠃⠀⠀⠀⠀⠀⠀⠀⠀⣾⠃⠀⣼⠃⠀⣤⣼⣿⠇⠀
//        ⠀⠀⠘⣷⠀⠱⡄⠀⡆⣀⠴⠒⠉⠀⠀⢠⣤⠴⠞⠛⠳⣤⠀⠀⠀⠀⠀⠀⠀⠳⢦⣄⡀⢀⣀⣄⠰⣿⣤⢞⣿⣿⠏⠀⠀
//        ⠀⠀⠀⠘⢷⡄⠿⣾⣾⠁⠀⠀⠀⠀⠀⢸⡃⠀⠀⠀⢀⡘⣧⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠙⣿⣿⣿⣀⣉⣵⠟⠁⠀⠀⠀
//        ⠀⠀⠀⠀⠈⢿⣆⣻⡛⢦⣀⠀⠀⠀⠀⠀⠳⢦⣄⠠⠞⠛⠁⠀⠀⠀⣠⣴⣤⣤⣴⣾⣿⠟⣿⣿⣿⣯⠞⠁⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠙⠻⣿⣦⣙⠳⣄⡀⠀⣄⡀⠀⠙⠄⠀⠀⣀⣀⠄⠚⠛⠻⣿⣿⡿⠋⣡⣾⣿⣿⠟⠁⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠈⠻⣿⣷⣆⡉⠓⠦⠄⣀⠀⠐⠛⠉⠉⠁⢀⣀⣤⣶⣿⣩⣴⣾⣿⡿⠛⠁⠀⠀⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠉⠙⠛⠿⣶⣴⣾⣷⣶⣾⣿⣿⠾⠿⠟⢛⣛⣻⣿⠿⠛⠉⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
//        ⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠉⠉⠉⠛⠛⠛⠛⠋⠉⠉⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀
//
// ------------------------------KLM ------------------------------------------