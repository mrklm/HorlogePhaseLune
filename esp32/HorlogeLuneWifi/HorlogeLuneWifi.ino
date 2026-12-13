//*****************************************************************************
//************** Horloge phase de lune : passerelle Wi-Fi (ESP32) *************
//*****************************************************************************
// - Reçoit du Mega, par liaison série, une ligne "T=21.3;H=54" à chaque lecture du DHT22.
// - Garde un historique de moyennes horaires (400 jours) en mémoire flash.
// - Sert sur le Wi-Fi local :
//     /                  la page de l'émulateur (écran de l'horloge)
//     /mesures.json      {"temp":21.3,"hum":54,"age":12}
//     /historique.json   {"heures":[[heureUnix,temp×10,hum],...]}
//
// Carte : ESP32-WROOM (ESP32 Dev Module). Cœur Arduino ESP32 3.x, aucune bibliothèque à ajouter.
// Avant de compiler : copier config.exemple.h en config.h, et lancer "npm run build" dans emulateur/
// pour produire page.h.
//*****************************************************************************

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <time.h>
#include "config.h"
#include "page.h"

// ------------------------------- Liaison série -------------------------------
// TX1 du Mega (broche 18) -> pont diviseur 5 V / 3,3 V -> GPIO16 (RX2) de l'ESP32 ; masses reliées.
const int RX_MEGA = 16;
const int TX_MEGA = 17;          // non utilisé
const long VITESSE_MEGA = 9600;

// ------------------------------- Historique ----------------------------------
const int NB_HEURES = 24 * 400;  // 400 jours de moyennes horaires
struct Heure {
  uint32_t heure;                // heure Unix (secondes UTC / 3600) ; 0 = vide
  int16_t  t10;                  // température × 10
  uint8_t  hum;                  // %
  uint8_t  n;                    // nombre de mesures moyennées
};
Heure historique[NB_HEURES];     // tampon circulaire : index = heure % NB_HEURES
const char* FICHIER_HISTO = "/historique.bin";

// Heure en cours (accumulateurs)
uint32_t heureCourante = 0;
float sommeT = 0, sommeH = 0;
uint16_t nbMesures = 0;

// Dernière mesure reçue
float derniereT = NAN;
int derniereH = -1;
unsigned long derniereMs = 0;

WebServer serveur(80);
String ligne;

// -----------------------------------------------------------------------------
// Historique en flash (LittleFS) : un enregistrement de 8 octets par heure
// -----------------------------------------------------------------------------
void chargerHistorique() {
  memset(historique, 0, sizeof(historique));
  File f = LittleFS.open(FICHIER_HISTO, "r");
  if (f && f.size() == sizeof(historique)) {
    f.read((uint8_t*)historique, sizeof(historique));
    Serial.println("Historique charge");
  } else {
    if (f) f.close();
    f = LittleFS.open(FICHIER_HISTO, "w");
    f.write((const uint8_t*)historique, sizeof(historique));
    Serial.println("Historique cree");
  }
  f.close();
}

void enregistrerHeure(uint32_t heure, float t, float h, uint8_t n) {
  int i = heure % NB_HEURES;
  historique[i] = { heure, (int16_t)lroundf(t * 10), (uint8_t)lroundf(h), n };
  File f = LittleFS.open(FICHIER_HISTO, "r+");
  if (!f) return;
  f.seek(i * sizeof(Heure));
  f.write((const uint8_t*)&historique[i], sizeof(Heure));
  f.close();
}

bool heureValide() { return time(nullptr) > 1700000000; }   // NTP synchronisé

// -----------------------------------------------------------------------------
// Réception d'une mesure du Mega
// -----------------------------------------------------------------------------
void traiterLigne(const String& l) {
  float t; int h;
  if (sscanf(l.c_str(), "T=%f;H=%d", &t, &h) != 2) return;
  if (t < -40 || t > 80 || h < 0 || h > 100) return;
  derniereT = t; derniereH = h; derniereMs = millis();

  if (!heureValide()) return;
  uint32_t heure = time(nullptr) / 3600;
  if (heure != heureCourante) {
    if (nbMesures > 0 && heureCourante != 0) {
      enregistrerHeure(heureCourante, sommeT / nbMesures, sommeH / nbMesures, (uint8_t)(nbMesures > 255 ? 255 : nbMesures));
    }
    heureCourante = heure;
    sommeT = sommeH = 0; nbMesures = 0;
  }
  sommeT += t; sommeH += h; nbMesures++;
}

// -----------------------------------------------------------------------------
// Serveur web
// -----------------------------------------------------------------------------
void pagePrincipale() {
  serveur.sendHeader("Content-Encoding", "gzip");
  serveur.sendHeader("Cache-Control", "no-cache");
  serveur.send_P(200, "text/html; charset=utf-8", (const char*)PAGE_GZ, PAGE_GZ_LEN);
}

void mesuresJson() {
  char buf[96];
  if (derniereH < 0) {
    snprintf(buf, sizeof(buf), "{\"temp\":null,\"hum\":null,\"age\":null}");
  } else {
    snprintf(buf, sizeof(buf), "{\"temp\":%.1f,\"hum\":%d,\"age\":%lu}",
             derniereT, derniereH, (millis() - derniereMs) / 1000UL);
  }
  serveur.sendHeader("Cache-Control", "no-store");
  serveur.send(200, "application/json", buf);
}

void historiqueJson() {
  serveur.sendHeader("Cache-Control", "no-store");
  serveur.setContentLength(CONTENT_LENGTH_UNKNOWN);
  serveur.send(200, "application/json", "");
  String bloc = "{\"heures\":[";
  bool premier = true;
  uint32_t maintenant = heureValide() ? time(nullptr) / 3600 : 0;
  for (int k = 0; k < NB_HEURES; k++) {
    const Heure& e = historique[k];
    if (e.heure == 0 || (maintenant && maintenant - e.heure >= (uint32_t)NB_HEURES)) continue;
    if (!premier) bloc += ',';
    premier = false;
    bloc += '['; bloc += e.heure; bloc += ','; bloc += e.t10; bloc += ','; bloc += e.hum; bloc += ']';
    if (bloc.length() > 1400) { serveur.sendContent(bloc); bloc = ""; }
  }
  // Heure en cours (moyenne partielle)
  if (nbMesures > 0) {
    if (!premier) bloc += ',';
    bloc += '['; bloc += heureCourante; bloc += ','; bloc += (int)lroundf(sommeT / nbMesures * 10);
    bloc += ','; bloc += (int)lroundf(sommeH / nbMesures); bloc += ']';
  }
  bloc += "]}";
  serveur.sendContent(bloc);
  serveur.sendContent("");
}

// -----------------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  Serial2.begin(VITESSE_MEGA, SERIAL_8N1, RX_MEGA, TX_MEGA);

  if (!LittleFS.begin(true)) Serial.println("LittleFS indisponible");
  chargerHistorique();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(NOM_HOTE);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_MDP);
  Serial.print("Connexion Wi-Fi");
  for (int i = 0; i < 40 && WiFi.status() != WL_CONNECTED; i++) { delay(500); Serial.print('.'); }
  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Adresse : http://"); Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi non connecte : nouvel essai automatique");
  }

  if (MDNS.begin(NOM_HOTE)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("Adresse : http://%s.local\n", NOM_HOTE);
  }

  configTime(0, 0, "pool.ntp.org", "time.google.com");   // heure UTC (horodatage de l'historique)

  serveur.on("/", pagePrincipale);
  serveur.on("/index.html", pagePrincipale);
  serveur.on("/mesures.json", mesuresJson);
  serveur.on("/historique.json", historiqueJson);
  serveur.onNotFound([]() { serveur.send(404, "text/plain", "Introuvable"); });
  serveur.begin();
}

void loop() {
  serveur.handleClient();

  while (Serial2.available()) {
    char c = Serial2.read();
    if (c == '\n') { ligne.trim(); traiterLigne(ligne); ligne = ""; }
    else if (ligne.length() < 40) ligne += c;
  }
}
