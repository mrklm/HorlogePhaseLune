
// ----------------------------------------------------------------------------
// ---------------- Température plein écran -----------------------------------
// ----------------------------------------------------------------------------

// ----------------------------------------------------------------------------
// --- UTFT: impression SevenSeg agrandie (scale x2/x3...) ---------------------
// --- Compatible avec les polices UTFT au format PROGMEM (monospace) ----------
// ----------------------------------------------------------------------------
int sevenSegTextWidth(const char* s, uint8_t scale) {
  // Format UTFT: [0]=w, [1]=h, [2]=firstChar, [3]=charCount, puis bitmaps
  uint8_t w = pgm_read_byte(&SevenSegNumFont[0]);
  return (int)strlen(s) * (int)w * (int)scale;
}

int sevenSegTextHeight(uint8_t scale) {
  uint8_t h = pgm_read_byte(&SevenSegNumFont[1]);
  return (int)h * (int)scale;
}

// -----------------------------------------------------------------------------
// --- UTFT: impression SevenSeg agrandie + anti-aliasing (bords en gris) -------
// --- AA léger : pixels voisins des segments en gris pour adoucir les marches --
// -----------------------------------------------------------------------------
static inline uint16_t _dim565(uint16_t c, uint8_t num, uint8_t den) {
  uint16_t r = (c >> 11) & 0x1F;
  uint16_t g = (c >> 5)  & 0x3F;
  uint16_t b =  c        & 0x1F;
  r = (uint16_t)((r * num) / den);
  g = (uint16_t)((g * num) / den);
  b = (uint16_t)((b * num) / den);
  return (uint16_t)((r << 11) | (g << 5) | b);
}

static inline bool _sevenSegPixelOn(const uint8_t* font, uint32_t off, uint8_t bytesPerRow,
                                   uint8_t row, uint8_t col) {
  uint16_t byteIndex = (uint16_t)(off + (uint16_t)row * bytesPerRow + (col >> 3));
  uint8_t  b = pgm_read_byte(&font[byteIndex]);
  uint8_t  mask = 0x80 >> (col & 7);
  return (b & mask) != 0;
}

void printSevenSegScaled(const char* s, int x, int y, uint8_t scale, uint16_t fg565) {
  if (!s || scale == 0) return;

  const uint8_t* font = SevenSegNumFont;
  const uint8_t w     = pgm_read_byte(&font[0]);
  const uint8_t h     = pgm_read_byte(&font[1]);
  const uint8_t first = pgm_read_byte(&font[2]);
  const uint8_t count = pgm_read_byte(&font[3]);

  const uint8_t bytesPerRow = (w + 7) / 8;
  const uint16_t bytesPerChar = (uint16_t)bytesPerRow * (uint16_t)h;
  const uint16_t base = 4; // en-tête UTFT

  // Couleur des bords (gris) = couleur texte assombrie
  //Plus discret : 1,4 ---> Plus visible : 1,2
  const uint16_t edge565 = _dim565(fg565, 1, 1);

  int cursorX = x;

  for (size_t i = 0; s[i]; i++) {
    char c = s[i];
    if (c < (char)first || c >= (char)(first + count)) {
      cursorX += (int)w * (int)scale;
      continue;
    }

    uint16_t idx = (uint16_t)(c - first);
    uint32_t off = base + (uint32_t)idx * (uint32_t)bytesPerChar;

    // 1) Dessin des segments (plein)
    myGLCD.setColor(fg565);
    for (uint8_t row = 0; row < h; row++) {
      for (uint8_t col = 0; col < w; col++) {
        if (_sevenSegPixelOn(font, off, bytesPerRow, row, col)) {
          int px0 = cursorX + (int)col * (int)scale;
          int py0 = y       + (int)row * (int)scale;
          myGLCD.fillRect(px0, py0, px0 + (int)scale - 1, py0 + (int)scale - 1);
        }
      }
    }

    // 2) Anti-aliasing : pixels OFF voisins d'un pixel ON -> petit point gris
    //    (léger, pour éviter d'épaissir les segments)
    myGLCD.setColor(edge565);
    for (uint8_t row = 0; row < h; row++) {
      for (uint8_t col = 0; col < w; col++) {
        if (_sevenSegPixelOn(font, off, bytesPerRow, row, col)) continue;

        bool nearOn = false;
        for (int8_t dy = -1; dy <= 1 && !nearOn; dy++) {
          int16_t rr = (int16_t)row + dy;
          if (rr < 0 || rr >= (int16_t)h) continue;
          for (int8_t dx = -1; dx <= 1; dx++) {
            if (dx == 0 && dy == 0) continue;
            int16_t cc = (int16_t)col + dx;
            if (cc < 0 || cc >= (int16_t)w) continue;
            if (_sevenSegPixelOn(font, off, bytesPerRow, (uint8_t)rr, (uint8_t)cc)) { nearOn = true; break; }
          }
        }

        if (nearOn) {
          int px0 = cursorX + (int)col * (int)scale;
          int py0 = y       + (int)row * (int)scale;

          // point AA au centre du bloc (plus fin qu'un bloc complet)
          int ex0 = px0 + ((scale >= 3) ? 1 : 0);
          int ey0 = py0 + ((scale >= 3) ? 1 : 0);
          int ex1 = px0 + ((scale >= 3) ? ((int)scale - 2) : 0);
          int ey1 = py0 + ((scale >= 3) ? ((int)scale - 2) : 0);
          if (ex1 < ex0) ex1 = ex0;
          if (ey1 < ey0) ey1 = ey0;

          myGLCD.fillRect(ex0, ey0, ex1, ey1);
        }
      }
    }

    cursorX += (int)w * (int)scale;
  }
}

void afficherTemperaturePleinEcran() {
  myGLCD.clrScr();

  // Met à jour si besoin (lecture DHT temporisée)
  updateDHTIfNeeded();

  // Température avec 1 décimale (plein écran)
  int t10 = (int)lround(lastTemp * 10.0f); // ex: 215 = 21.5°C
  int whole = t10 / 10;
  int frac  = abs(t10 % 10);

  char wholeStr[8];
  itoa(whole, wholeStr, 10);

  char fracStr[2];
  fracStr[0] = (char)('0' + frac);
  fracStr[1] = '\0';

  // Couleur dynamique selon la température
  uint16_t tempColor = (uint16_t)couleurTemp(lastTemp);
  myGLCD.setColor(tempColor);

  // SevenSeg agrandi (scale x3) avec fallback automatique si ça dépasse
  uint8_t scale = 3;

  while (scale >= 2) {
    // Décimale à taille /2 (échelle entière)
    uint8_t fracScale = (uint8_t)(scale / 2);
    if (fracScale < 1) fracScale = 1;

    int wWhole  = sevenSegTextWidth(wholeStr, scale);
    int wFrac   = sevenSegTextWidth(fracStr,  fracScale);

    int hWhole  = sevenSegTextHeight(scale);
    int hFrac   = sevenSegTextHeight(fracScale);

    int dotR  = (int)scale + 2;      // rayon du point décimal (plus visible)
    int dotW  = 2 * dotR;            // largeur point
    int gap   = (int)scale;          // petits espacements

    int rDeg = (int)scale * 2 + 2;   // rayon du ° (plus grand)
    int totalDigitsW = wWhole + gap + dotW + gap + wFrac;
    int totalW = totalDigitsW + gap + (2 * rDeg);

    if (totalW <= SCREEN_W) {
      int x = (SCREEN_W - totalW) / 2;

      // On centre verticalement sur la hauteur du "gros" (whole)
      int yWhole = (SCREEN_H - hWhole) / 2;

      // Décimale alignée en bas avec le gros chiffre
      int yFrac  = yWhole + (hWhole - hFrac);

      // entier (gros)
      printSevenSegScaled(wholeStr, x, yWhole, scale, tempColor);

      // point décimal (en bas à droite de l'entier)
      int dotCx = x + wWhole + gap + dotR;
      int dotCy = yWhole + hWhole - dotR - 2;
      myGLCD.fillCircle(dotCx, dotCy, dotR);

      // décimale (petite)
      int xFrac = x + wWhole + gap + dotW + gap;
      printSevenSegScaled(fracStr, xFrac, yFrac, fracScale, tempColor);

      // ° au-dessus de la décimale (au-dessus du petit chiffre)
      int degX = xFrac + (wFrac / 2);
      int degY = yFrac - rDeg - (int)scale * 30;  // remonte le ° (avant: -2)
      myGLCD.drawCircle(degX, degY, rDeg);
      myGLCD.drawCircle(degX, degY, rDeg - 1);
      myGLCD.drawCircle(degX, degY, rDeg + 1);
      return;
    }

    scale--;
  }

  // Fallback : BigFont si ça ne passe pas en SevenSeg
  char tempStr[12];
  snprintf(tempStr, sizeof(tempStr), "%d.%d", whole, frac);

  myGLCD.setFont(BigFont);
  int charW = myGLCD.getFontXsize();
  int charH = myGLCD.getFontYsize();
  int w = charW * strlen(tempStr);

  int x = (SCREEN_W - w) / 2;
  int y = (SCREEN_H - charH) / 2;

  myGLCD.print(tempStr, x, y);

  int rDeg = 6; // ° plus grand (fallback BigFont)
  int dotPos = (int)strlen(wholeStr); // dans "%d.%d", le '.' est après wholeStr
  int degX = x + (dotPos + 1) * charW + (charW / 2); // au-dessus de la décimale
  int degY = y - 2; // légèrement au-dessus du texte
  myGLCD.drawCircle(degX, degY, rDeg);
  myGLCD.drawCircle(degX, degY, rDeg - 1);
  myGLCD.drawCircle(degX, degY, rDeg + 1);
}
