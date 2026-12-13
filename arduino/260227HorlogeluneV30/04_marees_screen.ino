// -----------------------------------------------------
// ---------------- MARÉES PLEIN ÉCRAN  ----------------
// -----------------------------------------------------
void afficherMareesPlaceholder() {
  myGLCD.clrScr();
  myGLCD.setFont(BigFont);
  myGLCD.setColor(255, 255, 255);
  myGLCD.print("MAREES", CENTER, 10);

  // Placeholder temporaire : même grille/visuel que "courbes"
  myGLCD.setFont(SmallFont);
  myGLCD.setColor(180, 180, 180);
  myGLCD.print("Ecran provisoire", CENTER, 35);

  afficherGraphHistorique10J();
}
void afficherMaregramme() {
  myGLCD.clrScr();

  DateTime rtcNow = nowLocal();

  // Bandeau localité
  myGLCD.setFont(SmallFont);
  myGLCD.setColor(255, 255, 0);
  myGLCD.print(getTideLocName(), CENTER, 2);
  // Bandeau localité
  myGLCD.setFont(SmallFont);
  myGLCD.setColor(255, 255, 0);
  myGLCD.print(getTideLocName(), CENTER, 2);

DateTime now;          // centre du marégramme
TideEvent sel;
sel.valid = false;

// --- Mode normal : centre sur l'heure actuelle ---
if (maregrammeOffsetEvents == 0) {
  now = rtcNow;
}
// --- Mode navigation événements ---
else {
  if (!getTideEventFromClosestWithOffset(rtcNow, maregrammeOffsetEvents, sel) || !sel.valid) {
    myGLCD.clrScr();
    myGLCD.setFont(BigFont);
    myGLCD.setColor(255, 0, 0);
    myGLCD.print("MAREES: SD?", CENTER, 20);
    return;
  }
  now = tideEventToDateTime(sel);
}

  // Fenêtre : 18h avant / 18h après => ~36h => environ 3 marées
  const int HOURS_BEFORE = 18;
  const int HOURS_AFTER  = 18;

  TideEvent ev[32];
  int n = 0;

  if (!loadTideEventsAround(now, HOURS_BEFORE, HOURS_AFTER, ev, 32, n)) {
    myGLCD.clrScr();
    myGLCD.setFont(BigFont);
    myGLCD.setColor(255, 0, 0);
    myGLCD.print("MAREES: SD?", CENTER, 20);
    myGLCD.setFont(SmallFont);
    myGLCD.setColor(200, 200, 200);
    myGLCD.print(getTideFileName(), CENTER, 50);
    return;
  }

  // ------------------ Zone graphique (copie style "courbes") ------------------
  int screenW = 320;
  int screenH = 240;

  int graphW = 242;
  int graphH = 150;
  int graphX = (screenW - graphW) / 2;
  int graphY = 40;

  int colorGrid = VGA_SILVER;
  int colorTxt  = VGA_WHITE;

  // Intervalle du graphe
  DateTime start = now - TimeSpan((int32_t)HOURS_BEFORE * 3600L);
  DateTime end   = now + TimeSpan((int32_t)HOURS_AFTER  * 3600L);

  uint32_t startU = start.unixtime();
  uint32_t endU   = end.unixtime();
  uint32_t nowU   = now.unixtime();

  // ------------------ Hauteur affichée (événement sélectionné) -----------------
  float hNow = 0.0f;
  bool hNowOk = false;

  // Si navigation événements -> hauteur exacte de la marée sélectionnée
  if (maregrammeOffsetEvents != 0 && sel.valid) {
    hNow = sel.height;
    hNowOk = true;
  }



  // min/max pour échelle (sur la fenêtre)
  float minH =  999.0f;
  float maxH = -999.0f;

  // Pointeur de segment pour interpolation
  int seg = 0;

  // On va estimer min/max sur un échantillonnage (toutes les 10 minutes)
  const uint32_t step = 10UL * 60UL; // 10 minutes
  for (uint32_t t = startU; t <= endU; t += step) {

    while (seg + 1 < n) {
      DateTime d0(ev[seg].year, ev[seg].month, ev[seg].day, ev[seg].hour, ev[seg].minute, 0);
      DateTime d1(ev[seg+1].year, ev[seg+1].month, ev[seg+1].day, ev[seg+1].hour, ev[seg+1].minute, 0);
      uint32_t u0 = d0.unixtime();
      uint32_t u1 = d1.unixtime();
      if (t <= u1) break;
      seg++;
    }

    if (seg + 1 >= n) break;

    DateTime d0(ev[seg].year, ev[seg].month, ev[seg].day, ev[seg].hour, ev[seg].minute, 0);
    DateTime d1(ev[seg+1].year, ev[seg+1].month, ev[seg+1].day, ev[seg+1].hour, ev[seg+1].minute, 0);
    uint32_t u0 = d0.unixtime();
    uint32_t u1 = d1.unixtime();

    float h = tideHeightInterpolated(t, u0, ev[seg].height, u1, ev[seg+1].height);

    if (h < minH) minH = h;
    if (h > maxH) maxH = h;

    if (!hNowOk && t <= nowU && nowU <= u1) {
      hNow = tideHeightInterpolated(nowU, u0, ev[seg].height, u1, ev[seg+1].height);
      hNowOk = true;
    }
  }

  if (minH > maxH) { minH = 0.0f; maxH = 12.0f; }

  // marge verticale
  float pad = 0.30f;
  minH -= pad;
  maxH += pad;
  if (minH < 0.0f) minH = 0.0f;

// ------------------ Coef (événement sélectionné) ------------------
int coef = 0;

if (maregrammeOffsetEvents != 0 && sel.valid && sel.coef > 0) {
  coef = sel.coef;
}
else if (nextTide.valid && nextTide.coef > 0) {
  coef = nextTide.coef;
}
else if (prevTide.valid && prevTide.coef > 0) {
  coef = prevTide.coef;
}



  // ------------------ Titre haut (style "courbes") ------------------
  myGLCD.clrScr();
  myGLCD.setFont(SmallFont);

  char leftBuf[14];
  char rightBuf[18];
  sprintf(leftBuf, "Coef:%d", coef);

  if (hNowOk) {
    char hbuf[8];
    dtostrf(hNow, 0, 2, hbuf);
    sprintf(rightBuf, "H:%sm", hbuf);
  } else {
    sprintf(rightBuf, "H:--");
  }

  char midBuf[32];
  if (maregrammeOffsetEvents != 0) {
  // Titre court + localité (évite de dépasser si offset)
    snprintf(midBuf, sizeof(midBuf), "Maree %d %s", (int)maregrammeOffsetEvents, getTideLocName());
  } else {
    snprintf(midBuf, sizeof(midBuf), "Marees %s", getTideLocName());
  }
  const char* txtMid = midBuf;


  int fontW = myGLCD.getFontXsize();
  int wLeft  = strlen(leftBuf)  * fontW;
  int wMid   = strlen(txtMid)   * fontW;
  int wRight = strlen(rightBuf) * fontW;

  const int MARGIN = 6;
  int xLeft = MARGIN;
  int xRight = screenW - wRight - MARGIN;

  int spaceBetween = xRight - (xLeft + wLeft);
  int xMid;
  if (spaceBetween > wMid) {
    xMid = xLeft + wLeft + (spaceBetween - wMid) / 2;
  } else {
    int totalWidth = wLeft + wMid + wRight;
    int startX = max(0, (screenW - totalWidth) / 2);
    xLeft = startX;
    xMid  = xLeft + wLeft;
    xRight = xMid + wMid;
  }

  myGLCD.setColor(0, 180, 255);  myGLCD.print(leftBuf,  xLeft,  10);
  myGLCD.setColor(colorTxt);     myGLCD.print(txtMid,   xMid,   10);
  myGLCD.setColor(0, 180, 255);  myGLCD.print(rightBuf, xRight, 10);  

  // ------------------ Grille ------------------
  myGLCD.setColor(colorGrid);
  myGLCD.drawRect(graphX, graphY, graphX + graphW, graphY + graphH);

  // Verticales : 6h par colonne (36h -> 6 intervalles)
  for (int i = 1; i <= 5; i++) {
    int x = graphX + (graphW * i / 6);
    myGLCD.drawLine(x, graphY, x, graphY + graphH);
  }

  // Horizontales : 5 divisions
  for (int i = 0; i <= 5; i++) {
    int y = graphY + graphH - (graphH * i / 5);
    myGLCD.drawLine(graphX, y, graphX + graphW, y);

    // Labels hauteur (gauche)
    float val = minH + (maxH - minH) * (float)i / 5.0f;
    char buf[10];
    dtostrf(val, 0, 1, buf);
    myGLCD.setColor(colorTxt);
    myGLCD.print(buf, graphX - 36, y - 8);
    myGLCD.setColor(colorGrid);
  }

  // Axe Y
  myGLCD.setColor(colorTxt);
  // myGLCD.print("m", graphX - 12, graphY - 10); -> le m de l'ordonnée

  // Labels temps (bas) + ligne “maintenant” au milieu
  myGLCD.setFont(SmallFont);
  myGLCD.setColor(colorTxt);

  // Start / Now / End
  char tStart[6], tNow[6], tEnd[6];
  sprintf(tStart, "%02dH%02d", start.hour(), start.minute());
  sprintf(tNow,   "%02dH%02d", now.hour(),   now.minute());
  sprintf(tEnd,   "%02dH%02d", end.hour(),   end.minute());

  myGLCD.print(tStart, graphX, graphY + graphH + 6);
  myGLCD.print(tEnd,   graphX + graphW - (int)strlen(tEnd)*fontW, graphY + graphH + 6);

  // Ligne verticale "maintenant" au centre
  int xNow = graphX + graphW / 2;
  myGLCD.setColor(VGA_RED);
  myGLCD.drawLine(xNow, graphY, xNow, graphY + graphH);
  myGLCD.setColor(colorTxt);
  myGLCD.print(tNow, xNow - (int)strlen(tNow)*fontW/2, graphY + graphH + 6);

  // ------------------ Courbe marée ------------------
  // Re-scan segment pour dessiner
  seg = 0;

  int lastX = -1;
  int lastY = -1;

  myGLCD.setColor(0, 180, 255); // bleu clair

  for (uint32_t t = startU; t <= endU; t += step) {

    while (seg + 1 < n) {
      DateTime d1(ev[seg+1].year, ev[seg+1].month, ev[seg+1].day, ev[seg+1].hour, ev[seg+1].minute, 0);
      if (t <= d1.unixtime()) break;
      seg++;
    }
    if (seg + 1 >= n) break;

    DateTime d0(ev[seg].year, ev[seg].month, ev[seg].day, ev[seg].hour, ev[seg].minute, 0);
    DateTime d1(ev[seg+1].year, ev[seg+1].month, ev[seg+1].day, ev[seg+1].hour, ev[seg+1].minute, 0);
    uint32_t u0 = d0.unixtime();
    uint32_t u1 = d1.unixtime();

    float h = tideHeightInterpolated(t, u0, ev[seg].height, u1, ev[seg+1].height);

    float fracX = (float)(t - startU) / (float)(endU - startU);
    int x = graphX + (int)(fracX * graphW);

    float fracY = (h - minH) / (maxH - minH);
    if (fracY < 0.0f) fracY = 0.0f;
    if (fracY > 1.0f) fracY = 1.0f;

    int y = graphY + graphH - (int)(fracY * graphH);

    if (lastX >= 0) {
      myGLCD.drawLine(lastX, lastY, x, y);
    }
    lastX = x;
    lastY = y;
  }
    // ------------------ Bas d'écran : dernière / prochaine marée ------------------
  myGLCD.setFont(SmallFont);

  int fontW2 = myGLCD.getFontXsize();
  int fontH2 = myGLCD.getFontYsize();
  int yText = screenH - fontH2 - 2;

  // Bande de fond en bas (nettoyage)
  int yBandTop = screenH - (fontH2 + 6);
  myGLCD.setColor(0, 0, 0);
  myGLCD.fillRect(0, yBandTop, screenW - 1, screenH - 1);

  // Date (centrée, bas)
  myGLCD.setColor(200, 200, 200);
  char dateMid[11];
  sprintf(dateMid, "%02d/%02d/%04d", now.day(), now.month(), now.year());
  myGLCD.print(dateMid, CENTER, yText);

  myGLCD.setColor(120, 200, 255);

  // ---- Dernière marée (bas gauche) ----
  if (prevTide.valid) {
    char tbufL[8];
    sprintf(tbufL, "%02dH%02d", prevTide.hour, prevTide.minute);

    bool isHighL = (prevTide.type == 'H');

    int waveW  = 14;
    int arrowW = 12;
    int spacing = 2;

    int textW  = (int)strlen(tbufL) * fontW2;
    int totalW = waveW + spacing + arrowW + spacing + textW;
    (void)totalW;

    int xStart = 6;

    drawWaveIcon(xStart, yText + 1);
    drawTideArrow(isHighL, xStart + waveW + spacing, yText - 1);
    myGLCD.print(tbufL, xStart + waveW + spacing + arrowW + spacing, yText);
  }

  // ---- Prochaine marée (bas droite) ----
  if (nextTide.valid) {
    char tbufR[8];
    sprintf(tbufR, "%02dH%02d", nextTide.hour, nextTide.minute);

    bool isHighR = (nextTide.type == 'H');

    int waveW  = 14;
    int arrowW = 12;
    int spacing = 2;

    int textW  = (int)strlen(tbufR) * fontW2;
    int totalW = waveW + spacing + arrowW + spacing + textW;

    int xStart = screenW - totalW - 6;

    drawWaveIcon(xStart, yText + 1);
    drawTideArrow(isHighR, xStart + waveW + spacing, yText - 1);
    myGLCD.print(tbufR, xStart + waveW + spacing + arrowW + spacing, yText);
  }

}

// -----------------------------------------------------
// --------- MODE REGLAGE LOCALITE (MAREGRAMME) ---------
// -----------------------------------------------------

void drawTideLocScreen(bool forceRedraw) {
  static bool mapDrawn = false;
  static uint8_t lastIdx = 255;

  // 1) Premier affichage (ou redraw forcé) : on charge la carte complète
  if (forceRedraw || !mapDrawn) {
    myGLCD.clrScr();
    afficherImageRAW("LOCAL.RAW", 0, 0, 320, 240);
    mapDrawn = true;
    lastIdx = tideLocIndex;
  } else {
    // 2) Mise à jour rapide : on restaure seulement
    // - bande titre en haut
    // - petit carré autour de l'ancien cercle

    // (a) bande du haut (titre) : 320x40
    blitRAWRegion("LOCAL.RAW", 0, 0, 320, 40, 0, 0, 320);

    // (b) zone autour de l'ancien cercle
    int oldX = TIDE_LOC_X[lastIdx];
    int oldY = TIDE_LOC_Y[lastIdx];

    const int half = 13; // zone 27x27 (sécurité autour des cercles r=8/9)
    int srcX = oldX - half;
    int srcY = oldY - half;
    int w = 2 * half + 1;
    int h = 2 * half + 1;

    // clamp dans l'image 320x240
    if (srcX < 0) { w += srcX; srcX = 0; }
    if (srcY < 0) { h += srcY; srcY = 0; }
    if (srcX + w > 320) w = 320 - srcX;
    if (srcY + h > 240) h = 240 - srcY;

    if (w > 0 && h > 0) {
      blitRAWRegion("LOCAL.RAW", srcX, srcY, w, h, srcX, srcY, 320);
    }

    lastIdx = tideLocIndex;
  }

  // 3) Redessiner l'overlay (titre + cercles + aide)
  myGLCD.setFont(BigFont);
  myGLCD.setColor(255, 255, 255);
  myGLCD.print(getTideLocName(), CENTER, 8);

  myGLCD.setColor(255, 0, 0);
  myGLCD.drawCircle(TIDE_LOC_X[tideLocIndex], TIDE_LOC_Y[tideLocIndex], 8);
  myGLCD.drawCircle(TIDE_LOC_X[tideLocIndex], TIDE_LOC_Y[tideLocIndex], 9);

  myGLCD.setFont(SmallFont);
  myGLCD.setColor(200, 200, 200);
  myGLCD.print("MENU: valider", CENTER, 226);
  myGLCD.print("+/- : changer", CENTER, 214);
}

void enterTideLocMode() {
  tideLocMode = true;
  drawTideLocScreen(true);
}

void exitTideLocMode(bool apply) {
  tideLocMode = false;
  if (apply) {
    // Forcer recalcul immédiat des marées (onglet général + marégramme)
    DateTime n = nowLocal();
    getPrevNextTideFromSD(n, prevTide, nextTide);
    lastTideMinuteChecked = n.minute(); // évite de re-recalculer aussitôt derrière

    // Revenir au marégramme “normal”
    maregrammeOffsetEvents = 0;
    afficherMaregramme();
    lastMaregrammeMs = millis();
  }
}