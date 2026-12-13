// ---------------------------------------------------------------------------------------
// Couleur dynamique en fonction de la température (même logique que l'échelle du graphe)
// - de 15° = bleu /entre 15° et 25° = vert / entre 25° et 35° = orange /+ de 35° = rouge
// ----------------------------------------------------------------------------------------
int couleurTemp(float tempC) {

  if (tempC < 15.0f) {
    return VGA_BLUE;                     // Bleu
  }

  if (tempC < 25.0f) {
    return VGA_GREEN;                    // Vert
  }

  if (tempC < 35.0f) {
    return color565(255, 140, 0);         // Orange (RGB 255,140,0)
  }

  return VGA_RED;                        // Rouge
}

// ---------------------------------------------------------------------------------------
// Couleur dynamique en fonction de l'humidité
// <33%  : gris
// 33-65 : bleu foncé (plus sombre que VGA_BLUE)
// 66-89 : violet
// 90-100: rouge
// ---------------------------------------------------------------------------------------
int couleurHum(float humPct) {

  if (humPct < 33.0f) {
    return color565(130, 130, 130);      // Gris
  }

  if (humPct <= 65.0f) {
    return color565(0, 0, 180);          // Bleu foncé (plus sombre que VGA_BLUE)
  }

  if (humPct <= 89.0f) {
    return color565(160, 0, 220);        // Violet
  }

  return VGA_RED;                        // Rouge
}


// -----------------------------------------------------------------------------
// ------------------------ Flèche marée (haut/bas) ----------------------------
// -----------------------------------------------------------------------------
void drawTideArrow(bool isHigh, int x, int y) {

  const int cx = x + 4;

  if (isHigh) {
    // hampe
    myGLCD.drawLine(cx, y + 2, cx, y + 10);
    // tête
    myGLCD.drawLine(cx, y, cx - 3, y + 3);
    myGLCD.drawLine(cx, y, cx + 3, y + 3);
  } else {
    // hampe
    myGLCD.drawLine(cx, y, cx, y + 8);
    // tête
    myGLCD.drawLine(cx, y + 10, cx - 3, y + 7);
    myGLCD.drawLine(cx, y + 10, cx + 3, y + 7);
  }

}   // ← CETTE accolade ferme drawTideArrow


// -----------------------------------------------------------------------------
// --------------------------- Petite vague ------------------------------------
// -----------------------------------------------------------------------------
void drawWaveIcon(int x, int y) {
  // ~ 14x10
  // vague du haut
  myGLCD.drawLine(x+0,  y+4, x+3,  y+2);
  myGLCD.drawLine(x+3,  y+2, x+6,  y+4);
  myGLCD.drawLine(x+6,  y+4, x+9,  y+2);
  myGLCD.drawLine(x+9,  y+2, x+12, y+4);

  // vague du bas (décalée)
  myGLCD.drawLine(x+1,  y+8, x+4,  y+6);
  myGLCD.drawLine(x+4,  y+6, x+7,  y+8);
  myGLCD.drawLine(x+7,  y+8, x+10, y+6);
  myGLCD.drawLine(x+10, y+6, x+13, y+8);
}
