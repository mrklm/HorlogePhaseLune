// -----------------------------------------------------------------------------
// ---- GRAPHIQUE PLEIN ÉCRAN (fusion code V6 avec données réelles) -----------
// -----------------------------------------------------------------------------

void afficherGraphHistorique10J() {
  myGLCD.clrScr();
  myGLCD.setFont(SmallFont);

  int screenW = 320;
  // -----------------------------------------------------------------
  // --------- Construction des séries selon zoom (SD si besoin) ------
  // ---- Cache 15 min pour éviter un re-scan SD à chaque +/- zoom -----
  // -----------------------------------------------------------------
  float seriesT[DAYS_HISTORY];
  float seriesH[DAYS_HISTORY];

  uint16_t spanDays = GRAPH_ZOOM_SPAN_DAYS[graphZoomLevel];
  DateTime endT = nowLocal();
  uint32_t slot = endT.unixtime() / 900UL; // 900s = 15 minutes

  // (Re)calcule uniquement si le slot a changé (ou 1ère fois).
  if (graphCacheSlot[graphZoomLevel] != slot) {
    // Base = données déjà prêtes (10 jours) ; sera écrasé si zoom > 0.
    for (int i = 0; i < DAYS_HISTORY; i++) {
      graphCacheT[graphZoomLevel][i] = tempDailyAvg[i];
      graphCacheH[graphZoomLevel][i] = humDailyAvg[i];
    }

    // Si zoom > 0 : recalcul des buckets depuis la SD (une seule passe)
    if (graphZoomLevel > 0) {
      buildBinnedMeansFromSD(endT, spanDays, graphCacheT[graphZoomLevel], graphCacheH[graphZoomLevel]);
    }

    graphCacheSlot[graphZoomLevel] = slot;
  }

  // Copie depuis le cache vers les buffers locaux (utilisés par le tracé)
  for (int i = 0; i < DAYS_HISTORY; i++) {
    seriesT[i] = graphCacheT[graphZoomLevel][i];
    seriesH[i] = graphCacheH[graphZoomLevel][i];
  }
  // -----------------------------------------------------------------
  // ---- LISSAGE (moyenne glissante 5 points PONDÉRÉE) pour le tracé
  // ---- Ne modifie pas les données, uniquement la courbe affichée
  // ---- Centre : (1-2-3-2-1)/9 ; Bords : (1-2-1)/4 ; Extrêmes : brut
  // -----------------------------------------------------------------
  float seriesTS[DAYS_HISTORY];
  float seriesHS[DAYS_HISTORY];

  for (int i = 0; i < DAYS_HISTORY; i++) {

    // Extrêmes : on ne touche pas
    if (i == 0 || i == (DAYS_HISTORY - 1)) {
      seriesTS[i] = seriesT[i];
      seriesHS[i] = seriesH[i];
    }

    // Presque-bords : lissage 3 points pondéré (1-2-1)/4
    else if (i == 1 || i == (DAYS_HISTORY - 2)) {
      seriesTS[i] = (seriesT[i - 1] + 2.0f * seriesT[i] + seriesT[i + 1]) / 4.0f;
      seriesHS[i] = (seriesH[i - 1] + 2.0f * seriesH[i] + seriesH[i + 1]) / 4.0f;
    }

    // Centre : lissage 5 points pondéré (1-2-3-2-1)/9
    else {
      seriesTS[i] = (seriesT[i - 2] + 2.0f * seriesT[i - 1] + 3.0f * seriesT[i] + 2.0f * seriesT[i + 1] + seriesT[i + 2]) / 9.0f;
      seriesHS[i] = (seriesH[i - 2] + 2.0f * seriesH[i - 1] + 3.0f * seriesH[i] + 2.0f * seriesH[i + 1] + seriesH[i + 2]) / 9.0f;
    }
  }




  int screenH = 240;

  // --------------------------------------------------------------------------
  // ----------Zone du graphique (centrée et réduite pour esthétique)----------
  // --------------------------------------------------------------------------
  int graphW = 242;
  int graphH = 150;
  int graphX = (screenW - graphW) / 2;
  int graphY = 40;

  // -----------------------------------------------------------------
  // -------------------- Couleurs principales -----------------------
  // -----------------------------------------------------------------

  int colorTemp = color565(255,140,0); // Orange RGB (255,140,0)
  int colorHum  = VGA_LIME;            // Vert pour humidité
  int colorGrid = VGA_SILVER;          // Gris clair pour quadrillage
  int colorTxt  = VGA_WHITE;           // Blanc pour textes neutres

  // -----------------------------------------------------------------
  // ---------------- TITRE HAUT (alignement parfait) ----------------
  // -----------------------------------------------------------------

  int titleY = 10;
  const char* txtLeft  = "Temperature";
  const char* txtRight = "Humidite";

 // ----------------------------------------------------------------------------
 // - Texte central selon le zoom (10 jours / 1 mois / 3 mois / 6 mois / 1 an) -
 // ----------------------------------------------------------------------------

const char* txtMid = " - Sur 10 Jours - ";
switch (graphZoomLevel) {
  case 0: txtMid = " - Sur 10 Jours - "; break;
  case 1: txtMid = " - Sur 1 Mois - ";   break;
  case 2: txtMid = " - Sur 3 Mois - ";   break;
  case 3: txtMid = " - Sur 6 Mois - ";   break;
  case 4: txtMid = " - Sur 1 An - ";     break;
  default: txtMid = " - Sur 10 Jours - "; break;
}
 

  int fontW = myGLCD.getFontXsize();

  // Largeurs des 3 segments textuels
  int wLeft  = strlen(txtLeft)  * fontW;
  int wMid   = strlen(txtMid)   * fontW;
  int wRight = strlen(txtRight) * fontW;

  const int MARGIN = 6;

  // Position de "Temperature" (gauche)
  int xTemp = MARGIN;

  // Position de "Humidite" (droite)
  int xHum = screenW - wRight - MARGIN;

  // Espace entre les deux extrémités
  int spaceBetween = xHum - (xTemp + wLeft);

  // Calcul du centrage du texte du milieu ("- Sur 10 Jours -")
  int xMid;
  if (spaceBetween > wMid) {
    xMid = xTemp + wLeft + (spaceBetween - wMid) / 2;
  } else {
    int totalWidth = wLeft + wMid + wRight;
    int startX = max(0, (screenW - totalWidth) / 2);
    xTemp = startX;
    xMid  = xTemp + wLeft;
    xHum  = xMid + wMid;
  }

  // ------------------------------------------------------------------------
  // -------Affichage de la ligne de titre avec couleurs distinctes----------
  // ------------------------------------------------------------------------
  myGLCD.setColor(colorTemp);  myGLCD.print(txtLeft,  xTemp, titleY);
  myGLCD.setColor(colorTxt);   myGLCD.print(txtMid,   xMid,  titleY);
  myGLCD.setColor(colorHum);   myGLCD.print(txtRight, xHum,  titleY);

  // ----------------------------------------------------------
  // ---------------- QUADRILLAGE DU GRAPHIQUE ----------------
  // ----------------------------------------------------------  

  myGLCD.setColor(colorGrid);
  myGLCD.drawRect(graphX, graphY, graphX + graphW, graphY + graphH);

  // Lignes verticales pour les 10 jours (9 intervalles)
  for (int i = 1; i <= 8; i++) {
    int x = graphX + (graphW * i / 9);
    myGLCD.drawLine(x, graphY, x, graphY + graphH);
  }

  // Lignes horizontales (graduations de 0 à 50°C)
  for (int i = 0; i <= 5; i++) {
    int y = graphY + graphH - (graphH * i / 5);
    myGLCD.drawLine(graphX, y, graphX + graphW, y);
  }
    // -----------------------------------------------------------------
  // ----------- AUTO-SCALE VERTICAL (Temp + Hum, axe Y) --------------
  // ----------- basé sur les séries du zoom courant ------------------
  // -----------------------------------------------------------------
  float tMin =  9999.0f, tMax = -9999.0f;
  int   hMin =  9999,    hMax = -9999;

  for (int i = 0; i < DAYS_HISTORY; i++) {
    float t = seriesT[i];
    int   h = (int)round(seriesH[i]);

    // Temp plausibles (OK négatif)
    if (!isnan(t) && t > -50.0f && t < 80.0f) {
      if (t < tMin) tMin = t;
      if (t > tMax) tMax = t;
    }

    // Humidité plausible
    if (h >= 0 && h <= 100) {
      if (h < hMin) hMin = h;
      if (h > hMax) hMax = h;
    }
  }

  // fallback si rien de valide
  if (tMin > 9000.0f || tMax < -9000.0f) { tMin = 15.0f; tMax = 30.0f; }
  if (hMin > 9000  || hMax < -9000)      { hMin = 35;   hMax = 60;   }

  // padding
  tMin -= 1.0f;  tMax += 1.0f;
  hMin -= 3;     hMax += 3;

  // cas plat
  if (tMax - tMin < 0.5f) { tMin -= 1.0f; tMax += 1.0f; }
  if (hMax - hMin < 3)    { hMin -= 5;    hMax += 5;    }

  // pas "propres" pour 5 intervalles (6 graduations)
  float tStepWanted = (tMax - tMin) / 5.0f;
  int   tStepI;
  if      (tStepWanted <= 1.0f)  tStepI = 1;
  else if (tStepWanted <= 2.0f)  tStepI = 2;
  else if (tStepWanted <= 5.0f)  tStepI = 5;
  else if (tStepWanted <= 10.0f) tStepI = 10;
  else if (tStepWanted <= 20.0f) tStepI = 20;
  else                           tStepI = 50;

  int hStepWanted = ((hMax - hMin) + 4) / 5;
  int hStep;
  if      (hStepWanted <= 5)   hStep = 5;
  else if (hStepWanted <= 10)  hStep = 10;
  else if (hStepWanted <= 20)  hStep = 20;
  else                         hStep = 50;

  // alignement sur la grille
  int tMinI = (int)floor(tMin / (float)tStepI) * tStepI;
  int tMaxI = (int)ceil (tMax / (float)tStepI) * tStepI;

  int hMinI = (hMin / hStep) * hStep;
  int hMaxI = ((hMax + hStep - 1) / hStep) * hStep;

  // force exactement 5 intervalles
  if (tMaxI - tMinI < tStepI * 5) tMaxI = tMinI + tStepI * 5;
  if (hMaxI - hMinI < hStep  * 5) hMaxI = hMinI + hStep  * 5;

  // ----------------------------------------------------------------
  // ---------------- ÉCHELLE TEMPÉRATURE (à gauche) ----------------
  // ----------------------------------------------------------------
  for (int i = 0; i <= 5; i++) {
    int val = tMinI + tStepI * i;
    int y = graphY + graphH - (graphH * i / 5);

    int color = couleurTemp((float)val);
    myGLCD.setColor(color);

    char buf[8];
    sprintf(buf, "%d", val);
    myGLCD.print(buf, graphX - 25, y - 4);

    // Symbole degré
    int valLen = strlen(buf);
    int degX = graphX - 25 + valLen * fontW;
    int degY = y - 3 - 3;
    myGLCD.fillCircle(degX, degY, 2);
  }
  // -------------------------------------------------------------
  // ---------------- ÉCHELLE HUMIDITÉ (à droite) ----------------
  // -------------------------------------------------------------
  myGLCD.setColor(colorHum);
  for (int i = 0; i <= 5; i++) {
    int val = hMinI + hStep * i;
    int y = graphY + graphH - (graphH * i / 5);

    char buf[8];
    sprintf(buf, "%d%%", val);

    int adjust = (val == 100) ? -fontW : 0;
    myGLCD.print(buf, graphX + graphW + 10 + adjust, y - 4);
  }

  // --------------------------------------------------------------
  // ---------------- COURBE TEMPÉRATURE --------------------------
    // ------------------------------------------------------------

  for (int i = 0; i < DAYS_HISTORY - 1; i++) {
      float tempMid = (seriesTS[i] + seriesTS[i + 1]) / 2.0f;
      int color = (tempMid <= 15) ? VGA_BLUE : (tempMid <= 35 ? colorTemp : VGA_RED);
      myGLCD.setColor(color);

    int x1 = graphX + i * (graphW / (DAYS_HISTORY - 1));
    int x2 = graphX + (i + 1) * (graphW / (DAYS_HISTORY - 1));

    float t1f = seriesTS[i];
    float t2f = seriesTS[i + 1];

    if (t1f < (float)tMinI) t1f = (float)tMinI;
    if (t1f > (float)tMaxI) t1f = (float)tMaxI;
    if (t2f < (float)tMinI) t2f = (float)tMinI;
    if (t2f > (float)tMaxI) t2f = (float)tMaxI;

    int y1 = mapFloatToInt(t1f, (float)tMinI, (float)tMaxI, graphY + graphH, graphY);
    int y2 = mapFloatToInt(t2f, (float)tMinI, (float)tMaxI, graphY + graphH, graphY);



        // Spline léger uniquement en zoom "10 jours" (graphZoomLevel == 0)
    if (graphZoomLevel == 0) {

      int i0 = (i == 0) ? 0 : (i - 1);
      int i1 = i;
      int i2 = i + 1;
      int i3 = (i + 2 >= DAYS_HISTORY) ? (DAYS_HISTORY - 1) : (i + 2);

      float p0 = seriesTS[i0];
      float p1 = seriesTS[i1];
      float p2 = seriesTS[i2];
      float p3 = seriesTS[i3];

      // Pour éviter un "overshoot" visuel, on borne les points intermédiaires
      float segMin = (p1 < p2) ? p1 : p2;
      float segMax = (p1 > p2) ? p1 : p2;

      // On trace 4 sous-segments (t = 0.25 / 0.50 / 0.75), donc 3 points intermédiaires
      int prevX = x1;
      int prevY = y1;

      for (int s = 1; s <= 3; s++) {
        float t  = 0.25f * (float)s;
        float t2 = t * t;
        float t3 = t2 * t;

        float v =
          0.5f * (
            (2.0f * p1) +
            (-p0 + p2) * t +
            (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
            (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
          );

        // borne pour éviter une courbe qui dépasse entre 2 points
        if (v < segMin) v = segMin;
        if (v > segMax) v = segMax;

        int x = x1 + (int)round((float)(x2 - x1) * t);

        int tv = (int)round(v);
        tv = constrain(tv, tMinI, tMaxI);
        int y = map(tv, tMinI, tMaxI, graphY + graphH, graphY);

        myGLCD.drawLine(prevX, prevY, x, y);
        prevX = x;
        prevY = y;
      }

      // dernier sous-segment jusqu'au point final
      myGLCD.drawLine(prevX, prevY, x2, y2);


    } else {
      myGLCD.drawLine(x1, y1 + 1, x2, y2 + 1);
    }

  }

  // --------------------------------------------------------
  // ---------------- COURBE HUMIDITÉ -----------------------
  // --------------------------------------------------------
  myGLCD.setColor(colorHum);
  for (int i = 0; i < DAYS_HISTORY - 1; i++) {
    int x1 = graphX + i * (graphW / (DAYS_HISTORY - 1));
    int x2 = graphX + (i + 1) * (graphW / (DAYS_HISTORY - 1));

    float h1f = seriesHS[i];
    float h2f = seriesHS[i + 1];

    if (h1f < (float)hMinI) h1f = (float)hMinI;
    if (h1f > (float)hMaxI) h1f = (float)hMaxI;
    if (h2f < (float)hMinI) h2f = (float)hMinI;
    if (h2f > (float)hMaxI) h2f = (float)hMaxI;

    int y1 = mapFloatToInt(h1f, (float)hMinI, (float)hMaxI, graphY + graphH, graphY);
    int y2 = mapFloatToInt(h2f, (float)hMinI, (float)hMaxI, graphY + graphH, graphY);


        // Spline léger uniquement en zoom "10 jours" (graphZoomLevel == 0)
    if (graphZoomLevel == 0) {



      int i0 = (i == 0) ? 0 : (i - 1);
      int i1 = i;
      int i2 = i + 1;
      int i3 = (i + 2 >= DAYS_HISTORY) ? (DAYS_HISTORY - 1) : (i + 2);

      float p0 = seriesHS[i0];
      float p1 = seriesHS[i1];
      float p2 = seriesHS[i2];
      float p3 = seriesHS[i3];

      float segMin = (p1 < p2) ? p1 : p2;
      float segMax = (p1 > p2) ? p1 : p2;

      int prevX = x1;
      int prevY = y1;

      for (int s = 1; s <= 3; s++) {
        float t  = 0.25f * (float)s;
        float t2 = t * t;
        float t3 = t2 * t;

        float v =
          0.5f * (
            (2.0f * p1) +
            (-p0 + p2) * t +
            (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2 +
            (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3
          );

        if (v < segMin) v = segMin;
        if (v > segMax) v = segMax;

        int x = x1 + (int)round((float)(x2 - x1) * t);

        int hv = (int)round(v);
        hv = constrain(hv, hMinI, hMaxI);
        int y = map(hv, hMinI, hMaxI, graphY + graphH, graphY);

        myGLCD.drawLine(prevX, prevY, x, y);
        prevX = x;
        prevY = y;
      }

      myGLCD.drawLine(prevX, prevY, x2, y2);


    } else {
      myGLCD.drawLine(x1, y1 + 1, x2, y2 + 1);
    }

  }
  // ------------------------------------------------------------------
  // ---------------- DATES (en bas du graphique) ---------------------
    // ----------------------------------------------------------------

  myGLCD.setColor(colorTxt);
  int fontH = myGLCD.getFontYsize();

  for (int i = 0; i < DAYS_HISTORY; i++) {
    int x = graphX + i * (graphW / (DAYS_HISTORY - 1)) + fontW - 6;
    DateTime now = nowLocal() - TimeSpan((DAYS_HISTORY - i - 1) * (int)spanDays, 0, 0, 0);

    char buf[4];
    sprintf(buf, "%02d", now.day());
    myGLCD.print(buf, x, graphY + graphH + fontH + 2);
  }
  // ------------------------------------------------------------------
// ---------------- DELTA 24h/7j (bas gauche) ------------------------
// ------------------------------------------------------------------
if (delta24h7jValid) {

  int col;
  if (fabs(deltaTemp24h_7j) <= DELTA_TEMP_STABLE) {
    col = VGA_GREEN; // stable => vert
  } else if (deltaTemp24h_7j > 0.0f) {
    col = color565(255,140,0); // plus chaud => orange
  } else {
    col = VGA_BLUE; // plus froid => bleu
  }

  myGLCD.setColor(col);
  myGLCD.setFont(SmallFont);

  // Texte: "D:+0.8°C (24h/7j)" => on dessine le symbole degré comme ailleurs
  char left[18];
  sprintf(left, "D:%+.1f", deltaTemp24h_7j);

  int yDelta = graphY + graphH + fontH + 22; // zone basse, à gauche
  int xDelta = 6;

  myGLCD.print(left, xDelta, yDelta);

  // dessine le petit rond "degré" après le nombre
  int fontW2 = myGLCD.getFontXsize();
  int xAfter = xDelta + (int)strlen(left) * fontW2;

  myGLCD.fillCircle(xAfter + 2, yDelta + 3, 2); // petit rond
  myGLCD.print("C (24h/7j)", xAfter + 6, yDelta);
}

  // ----------------------------------------------------------------------
  // ---------------- TRIANGLE ROUGE (indicateur à droite) ----------------
  // ----------------------------------------------------------------------
  int triBaseY = graphY + graphH + fontH + 30;
  int triCenterX = graphX + (DAYS_HISTORY - 1) * (graphW / (DAYS_HISTORY - 1)) + fontW;
  myGLCD.setColor(VGA_RED);
  myGLCD.drawLine(triCenterX - 5, triBaseY, triCenterX, triBaseY - 6);
  myGLCD.drawLine(triCenterX + 5, triBaseY, triCenterX, triBaseY - 6);
  myGLCD.drawLine(triCenterX - 5, triBaseY, triCenterX + 5, triBaseY);
}

// -----------------------------------------------------------------------------
// ---- EEPROM: charger / sauvegarder l'historique -----------------------------
// -----------------------------------------------------------------------------

void loadHistoryFromEEPROM() {
  uint32_t magic = 0;
  EEPROM.get(EEPROM_ADDR_MAGIC, magic);
  if (magic != EEPROM_MAGIC) {
    Serial.println("EEPROM: magic not found, initializing history");
    updateDHTIfNeeded();
    float initT = lastTemp;
    float initH = lastHum;
    if (isnan(initT)) initT = 20.0;
    if (isnan(initH)) initH = 50.0;
    for (int i=0;i<DAYS_HISTORY;i++){ tempDailyAvg[i] = initT; humDailyAvg[i] = initH; }
    lastSavedDayOfMonth = 0;
    saveHistoryToEEPROM();
    return;
  }
  for (int i=0;i<DAYS_HISTORY;i++){
    EEPROM.get(EEPROM_ADDR_TEMP + i * sizeof(float), tempDailyAvg[i]);
  }
  for (int i=0;i<DAYS_HISTORY;i++){
    EEPROM.get(EEPROM_ADDR_HUM + i * sizeof(float), humDailyAvg[i]);
  }
  EEPROM.get(EEPROM_ADDR_LAST_DAY, lastSavedDayOfMonth);
  Serial.println("EEPROM: history loaded");
}

void saveHistoryToEEPROM() {
  uint32_t magic = EEPROM_MAGIC;
  EEPROM.put(EEPROM_ADDR_MAGIC, magic);
  for (int i=0;i<DAYS_HISTORY;i++){
    EEPROM.put(EEPROM_ADDR_TEMP + i * sizeof(float), tempDailyAvg[i]);
  }
  for (int i=0;i<DAYS_HISTORY;i++){
    EEPROM.put(EEPROM_ADDR_HUM + i * sizeof(float), humDailyAvg[i]);
  }
  EEPROM.put(EEPROM_ADDR_LAST_DAY, lastSavedDayOfMonth);
  Serial.println("EEPROM: history saved");
}

// -----------------------------------------------------------------------------
// ---- pushDailyAverage : décaler vers la gauche et ajouter les nouvelles 
// --------------------------/moyennes journalières ----------------------------
// -----------------------------------------------------------------------------

void pushDailyAverage(float tempAvg, float humAvg) {
  for (int i=0;i<DAYS_HISTORY-1;i++){
    tempDailyAvg[i] = tempDailyAvg[i+1];
    humDailyAvg[i] = humDailyAvg[i+1];
  }
  tempDailyAvg[DAYS_HISTORY-1] = tempAvg;
  humDailyAvg[DAYS_HISTORY-1] = humAvg;
  Serial.print("New daily avg T="); Serial.print(tempAvg); Serial.print(" H="); Serial.println(humAvg);
  saveHistoryToEEPROM();
}

// -----------------------------------------------------------------------------
// ------------------- Lecture DHT temporisée (DHT22-friendly) -----------------
// -----------------------------------------------------------------------------
void updateDHTIfNeeded() {
  unsigned long nowMs = millis();

  if (nowMs - lastDhtReadMillis < DHT_INTERVAL_MS) {
    return;
  }
  lastDhtReadMillis = nowMs;

float t = dht.readTemperature();
float h = dht.readHumidity();

bool okT = !isnan(t);
bool okH = !isnan(h);

if (okT) {
  lastTemp = t + TEMP_CAL_OFFSET;
}

if (okH) {
  lastHum = (int)round(h);
}

// ---------------- DEBUG Serial température avec décimale ----------------
if (okT) {
  Serial.print(F("Temp brut = "));
  Serial.print(t, 1);            // 1 décimale
  Serial.print(F(" °C  | Corrige = "));
  Serial.print(lastTemp, 1);     // 1 décimale
  Serial.println(F(" °C"));
}

// ---- DEBUG SERIAL (léger, exécuté toutes les 10s uniquement) ----
if (okT || okH) {
  Serial.print(F("DHT brut T="));
  if (okT) {
    Serial.print(t, 2);   // 2 décimales
  } else {
    Serial.print(F("NaN"));
  }

  Serial.print(F("  H="));
  if (okH) {
    Serial.print(h, 2);
  } else {
    Serial.print(F("NaN"));
  }

  Serial.print(F("  | stocke T="));
  Serial.print(lastTemp, 2);

  Serial.print(F("  H="));
  Serial.println(lastHum);
}

  if (okT && okH) {
    dhtFailStreak = 0;
    lastDhtOkMs = nowMs;

    // Envoi à l'ESP32 (passerelle Wi-Fi, optionnelle) : "T=21.3;H=54"
    Serial1.print(F("T="));
    Serial1.print(lastTemp, 1);
    Serial1.print(F(";H="));
    Serial1.println(lastHum);
    return;
  }

  // Lecture invalide -> on laisse les dernières valeurs (évite les sauts)
  dhtFailStreak++;

  // Si on échoue trop longtemps, on tente une "récupération" douce
  // - 10 échecs d'affilée (≈20s si DHT_INTERVAL_MS=2s)
  // - ou plus d'1 minute sans lecture valide
  if (dhtFailStreak >= 10 || (lastDhtOkMs != 0 && (nowMs - lastDhtOkMs) > 60000UL)) {
    Serial.println("DHT: trop d'echecs, tentative de reset soft...");

    // Reset soft de la ligne DATA (souvent utile si la ligne est restée dans un état bizarre)
    pinMode(DHTPIN, OUTPUT);
    digitalWrite(DHTPIN, LOW);
    delay(250);

    pinMode(DHTPIN, INPUT_PULLUP);
    delay(20);

    dht.begin();          // ré-init de la lib
    dhtFailStreak = 0;    // on repart propre
    // lastDhtOkMs reste inchangé tant qu'on n'a pas une lecture valide
  }
}

// -------------------------------------------------------------------------------
// ---- Cumul des échantillons pour la journée en cours------------------------ 
//------------(appelé tous les SAMPLE_INTERVAL_MS)-----------------------------
// ---- Ecriture des échantillons sur la carte SD avec horodatage. ------------
// ----------------------------------------------------------------------------

void sampleSensorsToDayAccum() {

  updateDHTIfNeeded();

  float t = lastTemp;
  float h = lastHum;

  daySumTemp += t;
  dayCountTemp++;

  daySumHum += h;
  dayCountHum++;

  DateTime now = nowLocal();

  Serial.print("Sampled T=");
  Serial.print(t);
  Serial.print(" H=");
  Serial.println(h);

  writeSampleToSD(now, t, lastHum);
}

// -----------------------------------------------------------------------------
// ---- writeSampleToSD: append one line "HH:MM;Temp;Hum" to today's file -----
// -----------------------------------------------------------------------------

void writeSampleToSD(const DateTime &now, float t, int h) {
  char filename[13]; // 8.3 max : "YYMMDD.TXT" = 10 caractères + '\0'
  sprintf(filename, "%02d%02d%02d.TXT", (int)(now.year() % 100), (int)now.month(), (int)now.day());
  File file = SD.open(filename, FILE_WRITE);
  if (!file) {
    Serial.print("SD write FAILED (open): "); Serial.println(filename);
    return;
  }
  char tbuf[12];
  dtostrf(t, 5, 1, tbuf);
  char linebuf[64];
  sprintf(linebuf, "%02d:%02d;%s;%d\n", now.hour(), now.minute(), tbuf, h);
  file.print(linebuf);
  file.close();
  Serial.print("SD appended: "); Serial.print(filename); Serial.print(" -> "); Serial.print(linebuf);
}
// -----------------------------------------------------------------------------
// ---- meanSamplesFromSD : moyenne des échantillons sur une fenêtre [start,end[
// ---- Lecture des fichiers journaliers "YYMMDD.TXT" (format: HH:MM;Temp;Hum)
// -----------------------------------------------------------------------------
bool meanSamplesFromSD(const DateTime &start, const DateTime &end, float &meanT, float &meanH, uint32_t &count) {

  uint32_t startU = start.unixtime();
  uint32_t endU   = end.unixtime();

  float sumT = 0.0f;
  float sumH = 0.0f;
  uint32_t n = 0;

  // curseur au début de la journée de "start"
  DateTime dayCur(start.year(), start.month(), start.day(), 0, 0, 0);

  while (dayCur.unixtime() < endU) {

    char filename[13];
    sprintf(filename, "%02d%02d%02d.TXT", (int)(dayCur.year() % 100), (int)dayCur.month(), (int)dayCur.day());

    File f = SD.open(filename, FILE_READ);
    if (f) {
      char line[64];

      while (f.available()) {
        int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
        line[len] = '\0';
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

        int hh, mm;
        float t;
        int h;

        // attendu : "HH:MM;TT.T;H"
        if (sscanf(line, "%d:%d;%f;%d", &hh, &mm, &t, &h) == 4) {
          DateTime sampleDT(dayCur.year(), dayCur.month(), dayCur.day(), hh, mm, 0);
          uint32_t u = sampleDT.unixtime();

          if (u >= startU && u < endU) {
            sumT += t;
            sumH += (float)h;
            n++;
          }
        }
      }

      f.close();
    }

    // jour suivant
    dayCur = dayCur + TimeSpan(1, 0, 0, 0);
  }

  count = n;
  if (n == 0) return false;

  meanT = sumT / (float)n;
  meanH = sumH / (float)n;
  return true;
}

// -----------------------------------------------------------------------------
// buildBinnedMeansFromSD : calcule les moyennes par "bucket" sur SD en une seule passe
// - endT : fin de fenêtre (ex: maintenant)
// - spanDays : durée (en jours) d'un bucket
// - outT/outH : tableaux DAYS_HISTORY (10) remplis si données disponibles
// Remarque : si un bucket n'a aucun sample, la valeur existante est conservée.
// -----------------------------------------------------------------------------
void buildBinnedMeansFromSD(const DateTime &endT, uint16_t spanDays, float *outT, float *outH) {

  const uint32_t endU = endT.unixtime();
  const uint32_t startU = endU - (uint32_t)spanDays * (uint32_t)DAYS_HISTORY * 86400UL;

  float sumT[DAYS_HISTORY];
  float sumH[DAYS_HISTORY];
  uint32_t cnt[DAYS_HISTORY];

  for (int i = 0; i < DAYS_HISTORY; i++) {
    sumT[i] = 0.0f;
    sumH[i] = 0.0f;
    cnt[i] = 0;
  }

  // Point de départ : minuit du jour de startU
  DateTime startDT(startU);
  DateTime dayCur(startDT.year(), startDT.month(), startDT.day(), 0, 0, 0);

  while (dayCur.unixtime() < endU) {

    char filename[13];
    sprintf(filename, "%02d%02d%02d.TXT",
            (int)(dayCur.year() % 100), (int)dayCur.month(), (int)dayCur.day());

    File f = SD.open(filename, FILE_READ);
    if (f) {
      char line[64];

      while (f.available()) {
        int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
        line[len] = '\0';
        if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

        int hh, mm;
        float t;
        int h;

        // attendu : "HH:MM;TT.T;H"
        if (sscanf(line, "%d:%d;%f;%d", &hh, &mm, &t, &h) == 4) {
          DateTime sampleDT(dayCur.year(), dayCur.month(), dayCur.day(), hh, mm, 0);
          uint32_t u = sampleDT.unixtime();

          if (u >= startU && u < endU) {
            uint32_t secondsBack = endU - u;
            uint16_t daysBack = (uint16_t)(secondsBack / 86400UL);

            uint16_t bucketFromEnd = (uint16_t)(daysBack / spanDays);

            // index 0..9 du plus ancien au plus récent
            int idx = (DAYS_HISTORY - 1) - (int)bucketFromEnd;

            if (idx >= 0 && idx < DAYS_HISTORY) {
              sumT[idx] += t;
              sumH[idx] += (float)h;
              cnt[idx]  += 1;
            }
          }
        }
      }

      f.close();
    }

    dayCur = dayCur + TimeSpan(1, 0, 0, 0);
  }

  for (int i = 0; i < DAYS_HISTORY; i++) {
    if (cnt[i] > 0) {
      outT[i] = sumT[i] / (float)cnt[i];
      outH[i] = sumH[i] / (float)cnt[i];
    }
  }
}


// -----------------------------------------------------------------------------
// ---- tryDelta24h7jCalcIfNeeded : calcule Δ à 09:00 une seule fois par jour
// ---- Δ = mean([J-1 09:00 -> J 09:00[) - mean([J-8 09:00 -> J-1 09:00[)
// -----------------------------------------------------------------------------
void tryDelta24h7jCalcIfNeeded(const DateTime &now) {

  if (!(now.hour() == 9 && now.minute() == 0)) return;

  // ---------------------------------------------------------------
  // Calcule 1 fois par "jour de référence 09:00".
  // Si on est après 09:00 => référence = aujourd'hui 09:00
  // Si on est avant 09:00  => référence = hier 09:00
  // ---------------------------------------------------------------
  DateTime refEnd(now.year(), now.month(), now.day(), 9, 0, 0);
  if (now.unixtime() < refEnd.unixtime()) {
    refEnd = refEnd - TimeSpan(1, 0, 0, 0);
  }

  uint32_t dayKey = (uint32_t)refEnd.year() * 10000UL + (uint32_t)refEnd.month() * 100UL + (uint32_t)refEnd.day();
  if (dayKey == lastDeltaCalcDayKey) return;

  DateTime endAt9 = refEnd;


  DateTime start24 = endAt9 - TimeSpan(1, 0, 0, 0);  // -24h
  DateTime start7  = endAt9 - TimeSpan(8, 0, 0, 0);  // -8j
  DateTime end7    = endAt9 - TimeSpan(1, 0, 0, 0);  // -1j (hier 09:00)

  float m24T, m24H;
  float m7T,  m7H;
  uint32_t c24 = 0, c7 = 0;

  bool ok24 = meanSamplesFromSD(start24, endAt9, m24T, m24H, c24);
  bool ok7  = meanSamplesFromSD(start7,  end7,  m7T,  m7H,  c7);

  if (ok24 && ok7) {
    deltaTemp24h_7j = m24T - m7T;
    deltaHum24h_7j  = m24H - m7H;
    delta24h7jValid = true;

    Serial.print("DELTA 24h/7j @09:00 -> dT=");
    Serial.print(deltaTemp24h_7j, 1);
    Serial.print(" dH=");
    Serial.println(deltaHum24h_7j, 1);
  } else {
    delta24h7jValid = false;
    Serial.println("DELTA 24h/7j @09:00 -> impossible (pas assez de samples SD)");
  }

  lastDeltaCalcDayKey = dayKey;
}