// -----------------------------------------------------------------------------
// ----------- Fonction : Déterminer heure d'été/hiver (France)-----------------
// -----------------------------------------------------------------------------

bool isHeureEte(int jour, int mois, int annee) {
  if (mois < 3 || mois > 10) return false;
  if (mois > 3 && mois < 10) return true;
  if (mois == 3) {
    int dernierDimMars = 31 - ((5 + annee * 5 / 4) % 7);
    return (jour >= dernierDimMars);
  }
  if (mois == 10) {
    int dernierDimOct = 31 - ((2 + annee * 5 / 4) % 7);
    return (jour < dernierDimOct);
  }
  return false;
}
// ----------------------------------------------------------------------------
// ----------- Heure locale (RTC + DST France) --------------------------------
// ----------------------------------------------------------------------------
DateTime nowLocal() {
  DateTime u = rtc.now(); // heure RTC "brute"
  int off = isHeureEte(u.day(), u.month(), u.year()) ? 2 : 1; // CET=+1 / CEST=+2
  return u + TimeSpan((int32_t)off * 3600L);
}
// ----------------------------------------------------------------------------
// ----------- Surprise anniversaire : date + tapisserie de coeurs -------------
// ----------------------------------------------------------------------------
bool isBirthdayToday(const DateTime &localNow) {
  return (localNow.day() == BDAY_DAY && localNow.month() == BDAY_MONTH);
}

// Petit coeur pixel-art 7x6, dessiné en rouge
static void drawHeartAt(int x, int y) {
  // motif 7x6 (1 = pixel)
  // 0: .#...#.
  // 1: ###.###
  // 2: #######
  // 3: .#####.
  // 4: ..###..
  // 5: ...#...
  myGLCD.drawPixel(x+1, y+0); myGLCD.drawPixel(x+5, y+0);

  myGLCD.drawPixel(x+0, y+1); myGLCD.drawPixel(x+1, y+1); myGLCD.drawPixel(x+2, y+1);
  myGLCD.drawPixel(x+4, y+1); myGLCD.drawPixel(x+5, y+1); myGLCD.drawPixel(x+6, y+1);

  myGLCD.drawPixel(x+0, y+2); myGLCD.drawPixel(x+1, y+2); myGLCD.drawPixel(x+2, y+2);
  myGLCD.drawPixel(x+3, y+2); myGLCD.drawPixel(x+4, y+2); myGLCD.drawPixel(x+5, y+2); myGLCD.drawPixel(x+6, y+2);

  myGLCD.drawPixel(x+1, y+3); myGLCD.drawPixel(x+2, y+3); myGLCD.drawPixel(x+3, y+3);
  myGLCD.drawPixel(x+4, y+3); myGLCD.drawPixel(x+5, y+3);

  myGLCD.drawPixel(x+2, y+4); myGLCD.drawPixel(x+3, y+4); myGLCD.drawPixel(x+4, y+4);

  myGLCD.drawPixel(x+3, y+5);
}

void drawHeartWallpaper() {
  // Fond sombre (presque noir) pour que les coeurs ressortent
  myGLCD.setColor(0, 0, 0);
  myGLCD.fillRect(0, 0, SCREEN_W, SCREEN_H);

  // Coeurs rouges
  myGLCD.setColor(255, 0, 0);

  const int stepX = 28;
  const int stepY = 28;

  for (int y = 2; y < SCREEN_H; y += stepY) {
    for (int x = 2; x < SCREEN_W; x += stepX) {
      drawHeartAt(x, y);
    }
  }
}


// -----------------------------------------------------------------------------
// --------------- Fonction : Calcul phase lunaire précise----------------------
// -----------------------------------------------------------------------------

  int calculerPhaseLunePrecise(int d, int m, int y, int h, int min, int s) {
  int offset = isHeureEte(d, m, y) ? 2 : 1;
  double heureLocale = h + min/60.0 + s/3600.0 + offset;
  if (m < 3) { y--; m += 12; }
  m++;
  double c = 365.25 * y;
  double e = 30.6 * m;
  double jd = c + e + d - 694039.09 + heureLocale / 24.0;
  jd /= 29.5305882;
  double phase = jd - floor(jd);
  if (phase < 0) phase += 1.0;
  int index = int(phase * 8 + 0.5) % 8;
  return index;
}

// -----------------------------------------------------------------------------
// ----------- Affichage image RAW (safe, big-endian RGB565) -------------------
// -----------------------------------------------------------------------------

void afficherImageRAW(const char* filename, int posX, int posY, int width, int height) {
  File f = SD.open(filename);
  if (!f) {
    Serial.print("RAW missing: "); Serial.println(filename);
    myGLCD.setFont(SmallFont);
    myGLCD.setColor(255,0,0);
    myGLCD.print("RAW missing", 5, SCREEN_H - 12);
    return;
  }

  for (int yy = 0; yy < height; yy++) {
    int8_t req = pollNavDuringDraw();
    if (req != 0) {
      navRequest = req;
      f.close();
      return;
    }

    for (int xx = 0; xx < width; xx++) {
      int hi = f.read();
      int lo = f.read();
      if (hi < 0 || lo < 0) { f.close(); return; }

      uint16_t color = (uint16_t)((hi << 8) | lo);

      // UTFT supporte setColor(565) (tu l'utilises déjà dans l'écran sevenseg)
      myGLCD.setColor(color);
      myGLCD.drawPixel(posX + xx, posY + yy);
    }
  }

  f.close();
}

void blitRAWRegion(const char* filename, int srcX, int srcY, int w, int h, int dstX, int dstY, int fullW) {
  File f = SD.open(filename);
  if (!f) return;

  for (int yy = 0; yy < h; yy++) {
    int8_t req = pollNavDuringDraw();
    if (req != 0) {
      navRequest = req;
      f.close();
      return;
    }

    int32_t offset = ((int32_t)(srcY + yy) * (int32_t)fullW + (int32_t)srcX) * 2L;
    if (!f.seek(offset)) { f.close(); return; }

    for (int xx = 0; xx < w; xx++) {
      int hi = f.read();
      int lo = f.read();
      if (hi < 0 || lo < 0) { f.close(); return; }

      uint16_t color = (uint16_t)((hi << 8) | lo);
      myGLCD.setColor(color);
      myGLCD.drawPixel(dstX + xx, dstY + yy);
    }
  }

  f.close();
}

// ----------------------------------------------------------------------------
// ------------------- Afficher lune (petite ou zoom) -------------------------
// ----------------------------------------------------------------------------

void afficherLune(int phaseIndex, bool zoom=false) {
  const char* filename = zoom ? rawZoomFiles[phaseIndex] : rawFiles[phaseIndex];
  int w = zoom ? IMG_ZOOM_W : IMG_WIDTH;
  int h = zoom ? IMG_ZOOM_H : IMG_HEIGHT;
  int x0 = (SCREEN_W - w)/2;
  int y0 = zoom ? 20 : IMG_Y;
  afficherImageRAW(filename, x0, y0, w, h);
}