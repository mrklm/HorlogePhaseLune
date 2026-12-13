// -----------------------------------------------------------------------------
// ---- Afficher horloge et capteurs (layout stable comme V14/V11) ------------
// -----------------------------------------------------------------------------

void afficherHorloge() {
  DateTime nowUTC  = rtc.now();     // pour la lune (fonction qui ajoute déjà +1/+2)
  DateTime now     = nowLocal();    // pour l'affichage (heure locale)

  int h  = now.hour();
  int m  = now.minute();
  int s  = now.second();
  int d  = now.day();
  int mo = now.month();
  int y  = now.year();

  int phaseIndex = calculerPhaseLunePrecise(
    nowUTC.day(), nowUTC.month(), nowUTC.year(),
    nowUTC.hour(), nowUTC.minute(), nowUTC.second()
  );

  // --------------------------------------------------------------------------
  // --------------------- Surprise anniversaire : coeurs ----------------------
  // --------------------------------------------------------------------------
  if (isBirthdayToday(now)) {
    drawHeartWallpaper();
  }
  myGLCD.setColor(0,0,0);
  myGLCD.fillRect(0,0,SCREEN_W,60);
  myGLCD.fillRect(0,IMG_Y+IMG_HEIGHT+5, SCREEN_W, 40);
    // Pour que les textes restent lisibles sur la tapisserie
  myGLCD.setBackColor(0, 0, 0);

  afficherLune(phaseIndex, false);

  // --------------------------------------------------------------------------
  // ----------------------------------Heure-----------------------------------
  // --------------------------------------------------------------------------

  myGLCD.setFont(SevenSegNumFont);
  myGLCD.setColor(TXT_COLOR_R,TXT_COLOR_G,TXT_COLOR_B);
  char hoursStr[3], minutesStr[3];
  sprintf(hoursStr,"%02d",h);
  sprintf(minutesStr,"%02d",m);
  int charW = myGLCD.getFontXsize();
  int charH = myGLCD.getFontYsize();
  int colonWidth = 8;
  int totalWidth = charW*4 + colonWidth;
  int timeY = 5;
  int startX = (SCREEN_W-totalWidth)/2;
  if(h>=10 && h<20) startX -=4;
  myGLCD.print(hoursStr,startX,timeY);
  int colonX = startX + charW*2;
  int colonY = timeY + charH/2;
  for(int dx=0;dx<4;dx++) for(int dy=-2;dy<=2;dy++){
    myGLCD.drawPixel(colonX+dx,colonY-6+dy);
    myGLCD.drawPixel(colonX+dx,colonY+6+dy);
  }
  int minutesX = colonX + colonWidth;
  myGLCD.print(minutesStr,minutesX,timeY);

  // --------------------------------------------------------------------------
  // ------------------------------------Date----------------------------------
  // --------------------------------------------------------------------------

  myGLCD.setFont(SmallFont);
  char dateStr[11];
  sprintf(dateStr,"%02d/%02d/%04d",d,mo,y);
  int dateWidth = myGLCD.getFontXsize()*strlen(dateStr);
  int dateX = (SCREEN_W - dateWidth)/2 + myGLCD.getFontXsize() - 5;
  myGLCD.print(dateStr,dateX,45+GLOBAL_OFFSET_Y);

  // --------------------------------------------------------------------------
  // --------------------------------Temp--------------------------------------
  // --------------------------------------------------------------------------

  myGLCD.setFont(BigFont);
  char tempStr[10];
  dtostrf(lastTemp,2,0,tempStr);
  myGLCD.print(tempStr, TEMP_X - myGLCD.getFontXsize(), TEMP_Y);
  int degX = (TEMP_X - myGLCD.getFontXsize()) + myGLCD.getFontXsize()*strlen(tempStr) + 7;
  int degY = TEMP_Y + myGLCD.getFontYsize()/2 - 3;
  myGLCD.fillCircle(degX,degY,3);

  // --------------------------------------------------------------------------
  // ------------------------------------Hum-----------------------------------
  // --------------------------------------------------------------------------

  myGLCD.setFont(BigFont);
  char humStr[10];
  itoa(lastHum,humStr,10);
  myGLCD.print(humStr, HUM_X, HUM_Y);
  int percentX = HUM_X + myGLCD.getFontXsize()*strlen(humStr)+8;
  int percentY = HUM_Y + myGLCD.getFontYsize()/2 - 2;
  myGLCD.drawLine(percentX, percentY+3, percentX+6, percentY-3);
  myGLCD.fillCircle(percentX+1, percentY-3, 2);
  myGLCD.fillCircle(percentX+5, percentY+3, 2);

  // --------------------------------------------------------------------------
  // -------------------------------Nom de phase-------------------------------
  // --------------------------------------------------------------------------

  if (phaseIndex != lastPhase) {  // on ne réaffiche que si la phase change

    // 1️⃣ Effacer proprement l'ancienne ligne
    int fontH = myGLCD.getFontYsize();
    myGLCD.setColor(0,0,0); // fond noir
    myGLCD.fillRect(
        0,
        IMG_Y + IMG_HEIGHT + 20,
        SCREEN_W,
        IMG_Y + IMG_HEIGHT + 20 + fontH + 5  // hauteur du texte + marge
    );

    // 2️⃣ Afficher le nouveau nom centré
    myGLCD.setFont(SmallFont);
    const char* phaseNom = phasesLune[phaseIndex];
    int phaseTextWidth = myGLCD.getFontXsize() * strlen(phaseNom);
    int phaseTextX = (SCREEN_W - phaseTextWidth) / 2;
    // Couleur dynamique selon la température
    myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);
    myGLCD.print(phaseNom, phaseTextX, IMG_Y + IMG_HEIGHT + 25);

    // 3️⃣ Mémoriser la nouvelle phase
    lastPhase = phaseIndex;

    }

  // --------------------------------------------------------------------------
  // ----------------------------Dessin des graphs-----------------------------
  // --------------------------------------------------------------------------

  afficherMiniGraphs();
    // ------------------------------------------------
    // -------- Marée précédente : haut gauche --------
    // ------------------------------------------------
  if (prevTide.valid) {

    myGLCD.setFont(SmallFont);

    const int yTop = 2;
    const int margin = 2;

    char tbuf[8];
    sprintf(tbuf, "%02dH%02d", prevTide.hour, prevTide.minute);

    int fontW = myGLCD.getFontXsize();
    int fontH = myGLCD.getFontYsize();

    int waveW  = 14;
    int arrowW = 12;
    int spacing = 2;

    int textW  = strlen(tbuf) * fontW;
    int totalW = waveW + spacing + arrowW + spacing + textW;

    int xStart = margin;

    // Effacement zone haut gauche
    myGLCD.setColor(0,0,0);
    myGLCD.fillRect(0, 0, xStart + totalW + 2, fontH + 12);

    // Bleu clair
    myGLCD.setColor(120, 200, 255);

    bool isHigh = (prevTide.type == 'H');

    // Vague
    drawWaveIcon(xStart, yTop + 2);

    // Flèche
    drawTideArrow(isHigh, xStart + waveW + spacing, yTop);

    // Texte
    myGLCD.print(tbuf, xStart + waveW + spacing + arrowW + spacing, yTop);
  }

  // ------------------------------------------------
  // -------- Prochaine marée : haut droite ---------
  // ------------------------------------------------
  if (nextTide.valid) {

    myGLCD.setFont(SmallFont);

    const int yTop = 2;
    const int margin = 2;

    char tbuf[8];
    sprintf(tbuf, "%02dH%02d", nextTide.hour, nextTide.minute);

    int fontW = myGLCD.getFontXsize();
    int fontH = myGLCD.getFontYsize();

    int waveW  = 14;
    int arrowW = 12;
    int spacing = 2;

    int textW  = strlen(tbuf) * fontW;
    int totalW = waveW + spacing + arrowW + spacing + textW;


    int xStart = SCREEN_W - totalW - margin;

    // Effacement zone haut droite
    myGLCD.setColor(0,0,0);
    myGLCD.fillRect(xStart-2, 0, SCREEN_W-1, fontH+12);

    // Bleu clair
    myGLCD.setColor(120, 200, 255);

    bool isHigh = (nextTide.type == 'H');

    // Vague
    drawWaveIcon(xStart, yTop + 2);

    // Flèche
    drawTideArrow(isHigh, xStart + waveW + spacing, yTop);

    // Texte
    myGLCD.print(tbuf, xStart + waveW + spacing + arrowW + spacing, yTop);
    ;
  }
}  

  // --------------------------------------------------------------------------------------------------------
  // -- Patch minimal : refresh périodique + hystérésis, mais uniquement zone Temp/Hum de l'écran général. --
  // --------------------------------------------------------------------------------------------------------
void updateTempHumGeneral(bool force) {
  const unsigned long GENERAL_TH_REFRESH_MS = 10000UL;   // 10s
  const unsigned long GENERAL_TH_FORCE_MS   = 120000UL;  // 2 min (sécurité)

  unsigned long nowMs = millis();
  if (!force) {
    if (nowMs - lastGeneralTHMs < GENERAL_TH_REFRESH_MS) return;
  }
  lastGeneralTHMs = nowMs;

  // Valeurs candidates
  int temp10 = (int)lround(lastTemp * 10.0f); // température *10 (ex: 215 = 21.5°C)
  int humInt = lastHum;

  // Plus d'hystérésis : on met à jour à chaque appel (toutes les 10s via GENERAL_TH_REFRESH_MS)
  // Premier affichage : idem, on force
  bool need = true;
  if (force) need = true;
  if (lastDisplayedTemp10General == 9999 || lastDisplayedHumGeneral == 9999) need = true;

  // Mémoriser ce qu'on affiche
  lastDisplayedTemp10General = temp10;
  lastDisplayedHumGeneral    = humInt;

  // --- Redessiner uniquement les zones Temp/Hum de l'écran général ---
  myGLCD.setFont(BigFont);
  int fontW = myGLCD.getFontXsize();
  int fontH = myGLCD.getFontYsize();

  // Décalage horizontal température (1/2 caractère vers la gauche)
  int xTemp = (TEMP_X - fontW) - (fontW / 2);

  // Effacer zone Temp
  myGLCD.setColor(0,0,0);
  myGLCD.fillRect(xTemp - 6, TEMP_Y - 2, (TEMP_X - fontW) + (fontW * 6) + 30 - (fontW * 3), GRAPH_TEMP_Y - 1);

  // Afficher Temp (1 décimale)
  myGLCD.setBackColor(0, 0, 0);
  myGLCD.setColor(TXT_COLOR_R,TXT_COLOR_G,TXT_COLOR_B);

  char tempStr[12];
  int whole = lastDisplayedTemp10General / 10;
  int frac  = abs(lastDisplayedTemp10General % 10);
  snprintf(tempStr, sizeof(tempStr), "%d.%d", whole, frac);
  myGLCD.print(tempStr, xTemp, TEMP_Y);

  // Rond du degré
  int degX = xTemp + fontW * strlen(tempStr) + 7;
  int degY = TEMP_Y + fontH/2 - 3;
  myGLCD.fillCircle(degX, degY, 3);

  // Effacer zone Hum
  myGLCD.setColor(0,0,0);
  myGLCD.fillRect(HUM_X - 6, HUM_Y - 2, HUM_X + (fontW * 3) + 22, GRAPH_HUM_Y - 1);

  // Afficher Hum
  myGLCD.setColor(TXT_COLOR_R,TXT_COLOR_G,TXT_COLOR_B);

  char humStr[10];
  itoa(lastDisplayedHumGeneral, humStr, 10);
  myGLCD.print(humStr, HUM_X, HUM_Y);

  // Symbole %
  int percentX = HUM_X + fontW * strlen(humStr) + 8;
  int percentY = HUM_Y + fontH/2 - 2;
  myGLCD.drawLine(percentX, percentY+3, percentX+6, percentY-3);
  myGLCD.fillCircle(percentX+1, percentY-3, 2);
  myGLCD.fillCircle(percentX+5, percentY+3, 2);
}