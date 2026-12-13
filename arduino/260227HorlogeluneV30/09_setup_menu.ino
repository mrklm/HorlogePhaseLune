// ----------------------------------------------------------------------------
// --------------------sauvegarde quotidienne: calculez la--------------------- 
// -----------------moy quotidienne à 00:01 ajout l'historique-----------------
// ----------------------------------------------------------------------------

void tryDailySaveIfNeeded(const DateTime &now) {
  if (now.hour() == 0 && now.minute() == 1) {
    if (lastSavedDayOfMonth != now.day()) {
      float avgT = (dayCountTemp == 0) ? lastTemp : daySumTemp / float(dayCountTemp);
      float avgH = (dayCountHum == 0) ? lastHum : float(daySumHum) / float(dayCountHum);
      pushDailyAverage(avgT, avgH);
      daySumTemp = 0.0; dayCountTemp = 0;
      daySumHum = 0.0; dayCountHum = 0;
      lastSavedDayOfMonth = now.day();
      EEPROM.put(EEPROM_ADDR_LAST_DAY, lastSavedDayOfMonth);
      Serial.print("Daily saved for day "); Serial.print(lastSavedDayOfMonth);
      Serial.print(" -> Tavg="); Serial.print(avgT); Serial.print(" Havg="); Serial.println(avgH);
      afficherMiniGraphs();
    }
  }
}

// -----------------------------------------------------------------------------
// -------------------------- Mode réglages horloge ----------------------------
// -----------------------------------------------------------------------------
void enterSetupMode(const DateTime &now) {
  setupMode = true;
  comboLock = true; // oblige un relâchement complet avant d'autoriser un nouveau combo
  // Réinitialise l'état des boutons pour éviter les états incohérents
  lastBtnMs = millis();
  lastMenuState  = digitalRead(BTN_MENU);
  lastPlusState  = digitalRead(BTN_PLUS);
  lastMinusState = digitalRead(BTN_MINUS);

  editHour  = now.hour();
  editMin   = now.minute();
  editDay   = now.day();
  editMonth = now.month();
  editYear  = now.year();

  // bornes année
  if (editYear < 2026) editYear = 2026;
  if (editYear > 2999) editYear = 2999;

  setupField = SF_HOUR;

  lastSetupActionMs = millis();
  lastBlinkMs = millis();
  blinkOn = true;

  drawSetupScreen(true);
}

void exitSetupMode(bool save) {
  setupMode = false;

  if (save) {
    // Ajuste RTC : secondes à 0
    // --- Le RTC stocke l'UTC : conversion heure locale -> UTC avant écriture ---
    int off = isHeureEte(editDay, editMonth, editYear) ? 2 : 1; // CET=+1 / CEST=+2

    DateTime localDt(editYear, editMonth, editDay, editHour, editMin, 0);
    DateTime utcDt = localDt - TimeSpan((int32_t)off * 3600L);

    rtc.adjust(DateTime(utcDt.year(), utcDt.month(), utcDt.day(),
                        utcDt.hour(), utcDt.minute(), 0));

    // Force un refresh immédiat en sortant
    lastMinute = -1;
  }

  // Redessine l'écran courant (retour visuel immédiat)
  showScreen(currentScreen);
}

void setupAdvanceField() {
  if (setupField == SF_YEAR) setupField = SF_HOUR;
  else setupField = (SetupField)((uint8_t)setupField + 1);

  lastSetupActionMs = millis();
  blinkOn = true;
  lastBlinkMs = millis();
  drawSetupScreen(true);
}

void setupChangeValue(int delta) {
  switch (setupField) {
    case SF_HOUR:
      editHour += delta;
      if (editHour < 0) editHour = 23;
      if (editHour > 23) editHour = 0;
      break;

    case SF_MIN:
      editMin += delta;
      if (editMin < 0) editMin = 59;
      if (editMin > 59) editMin = 0;
      break;

    case SF_DAY:
      editDay += delta;
      if (editDay < 1) editDay = 31;
      if (editDay > 31) editDay = 1;
      break;

    case SF_MONTH:
      editMonth += delta;
      if (editMonth < 1) editMonth = 12;
      if (editMonth > 12) editMonth = 1;
      break;

    case SF_YEAR:
      editYear += delta;
      if (editYear < 2026) editYear = 2999;
      if (editYear > 2999) editYear = 2026;
      break;
  }

  lastSetupActionMs = millis();
  blinkOn = true;
  lastBlinkMs = millis();
  drawSetupScreen(true);
}

void drawSetupScreen(bool forceRedraw) {
  static SetupField lastField = SF_HOUR;
  static bool lastBlink = true;
  static int lastH=-999, lastM=-999, lastD=-999, lastMo=-999, lastY=-999;

  if (!forceRedraw) {
    if (lastField == setupField && lastBlink == blinkOn &&
        lastH == editHour && lastM == editMin &&
        lastD == editDay && lastMo == editMonth && lastY == editYear) {
      return;
    }
  }

  lastField = setupField;
  lastBlink = blinkOn;
  lastH = editHour; lastM = editMin; lastD = editDay; lastMo = editMonth; lastY = editYear;

  myGLCD.clrScr();

  // Texte aide en bas
  myGLCD.setFont(SmallFont);
  myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);
  myGLCD.print(" + et - pour enregistrer et quitter", CENTER, 228);

  // Heures en SevenSeg (sans scale)
  myGLCD.setFont(SevenSegNumFont);
  int cw = myGLCD.getFontXsize();
  int ch = myGLCD.getFontYsize();

  // ---- Heure (HH:MM) en haut ----
  int timeDigitsW = 4 * cw;
  int colonW = cw; // espace pour le ":" visuel
  int totalTimeW = timeDigitsW + colonW;
  int xTime = (SCREEN_W - totalTimeW) / 2;
  int yTime = 30;

  char hh[3], mm[3];
  snprintf(hh, sizeof(hh), "%02d", editHour);
  snprintf(mm, sizeof(mm), "%02d", editMin);

  myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);
  myGLCD.print(hh, xTime, yTime);
  myGLCD.print(mm, xTime + 2*cw + colonW, yTime);

  // Dessine ":" (2 petits carrés) entre HH et MM
  int xColon = xTime + 2*cw + (colonW/2);
  myGLCD.fillRect(xColon, yTime + ch/3, xColon+2, yTime + ch/3 + 2);
  myGLCD.fillRect(xColon, yTime + (2*ch)/3, xColon+2, yTime + (2*ch)/3 + 2);

  // Clignotement champ (heure ou minute)
  if (!blinkOn) {
    myGLCD.setColor(0,0,0);
    if (setupField == SF_HOUR) {
      myGLCD.fillRect(xTime, yTime, xTime + 2*cw - 1, yTime + ch);
    } else if (setupField == SF_MIN) {
      int xMin = xTime + 2*cw + colonW;
      myGLCD.fillRect(xMin, yTime, xMin + 2*cw - 1, yTime + ch);
    }
  }

  // ---- Date (DD/MM/YYYY) en bas ----
  // Affiche 8 chiffres, séparateurs "/" dessinés
  int dateDigitsW = 8 * cw;
  int slashW = cw; // 2 slashes
  int totalDateW = dateDigitsW + 2*slashW;
  int xDate = (SCREEN_W - totalDateW) / 2;
  int yDate = 140;

  char dd[3], mo[3], yyyy[5];
  snprintf(dd, sizeof(dd), "%02d", editDay);
  snprintf(mo, sizeof(mo), "%02d", editMonth);
  snprintf(yyyy, sizeof(yyyy), "%04d", editYear);

  myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);
  myGLCD.print(dd, xDate, yDate);
  myGLCD.print(mo, xDate + 2*cw + slashW, yDate);
  myGLCD.print(yyyy, xDate + 4*cw + 2*slashW, yDate);

  // Dessine "/" (diagonale) après DD et après MM
  myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);
  int xS1 = xDate + 2*cw + (slashW/2);
  myGLCD.drawLine(xS1+2, yDate + ch - 2, xS1-2, yDate + 2);

  int xS2 = xDate + 4*cw + (2*slashW) - (slashW/2);
  myGLCD.drawLine(xS2+2, yDate + ch - 2, xS2-2, yDate + 2);

  // Clignotement champ (jour / mois / année)
  if (!blinkOn) {
    myGLCD.setColor(0,0,0);
    if (setupField == SF_DAY) {
      myGLCD.fillRect(xDate, yDate, xDate + 2*cw - 1, yDate + ch);
    } else if (setupField == SF_MONTH) {
      int xMo = xDate + 2*cw + slashW;
      myGLCD.fillRect(xMo, yDate, xMo + 2*cw - 1, yDate + ch);
    } else if (setupField == SF_YEAR) {
      int xY = xDate + 4*cw + 2*slashW;
      myGLCD.fillRect(xY, yDate, xY + 4*cw - 1, yDate + ch);
    }
  }
}

void drawSetupBlinkOnly() {
  // Ne touche qu'au champ actif (masque / ré-affiche).
  // IMPORTANT : ne pas imprimer ":" ou "/" avec SevenSegNumFont.

  myGLCD.setFont(SevenSegNumFont);
  int cw = myGLCD.getFontXsize();
  int ch = myGLCD.getFontYsize();

  // ---- Même géométrie que drawSetupScreen() ----
  int timeDigitsW = 4 * cw;
  int colonW = cw;
  int totalTimeW = timeDigitsW + colonW;
  int xTime = (SCREEN_W - totalTimeW) / 2;
  int yTime = 30;

  int dateDigitsW = 8 * cw;
  int slashW = cw;
  int totalDateW = dateDigitsW + 2 * slashW;
  int xDate = (SCREEN_W - totalDateW) / 2;
  int yDate = 140;

  char hh[3], mm[3], dd[3], mo[3], yyyy[5];
  snprintf(hh, sizeof(hh), "%02d", editHour);
  snprintf(mm, sizeof(mm), "%02d", editMin);
  snprintf(dd, sizeof(dd), "%02d", editDay);
  snprintf(mo, sizeof(mo), "%02d", editMonth);
  snprintf(yyyy, sizeof(yyyy), "%04d", editYear);

  // Positions exactes des champs (chiffres uniquement)
  int xHour = xTime;                       // HH
  int xMin  = xTime + 2*cw + colonW;       // MM

  int xDay  = xDate;                       // DD
  int xMon  = xDate + 2*cw + slashW;       // MM
  int xYear = xDate + 4*cw + 2*slashW;     // YYYY

  // blinkOn == true : on montre ; blinkOn == false : on masque
  if (blinkOn) {
    myGLCD.setColor(TXT_COLOR_R, TXT_COLOR_G, TXT_COLOR_B);

    if (setupField == SF_HOUR) {
      myGLCD.print(hh, xHour, yTime);
    } else if (setupField == SF_MIN) {
      myGLCD.print(mm, xMin, yTime);
    } else if (setupField == SF_DAY) {
      myGLCD.print(dd, xDay, yDate);
    } else if (setupField == SF_MONTH) {
      myGLCD.print(mo, xMon, yDate);
    } else if (setupField == SF_YEAR) {
      myGLCD.print(yyyy, xYear, yDate);
    }
  } else {
    myGLCD.setColor(0, 0, 0);

    if (setupField == SF_HOUR) {
      myGLCD.fillRect(xHour, yTime, xHour + 2*cw - 1, yTime + ch);
    } else if (setupField == SF_MIN) {
      myGLCD.fillRect(xMin, yTime, xMin + 2*cw - 1, yTime + ch);
    } else if (setupField == SF_DAY) {
      myGLCD.fillRect(xDay, yDate, xDay + 2*cw - 1, yDate + ch);
    } else if (setupField == SF_MONTH) {
      myGLCD.fillRect(xMon, yDate, xMon + 2*cw - 1, yDate + ch);
    } else if (setupField == SF_YEAR) {
      myGLCD.fillRect(xYear, yDate, xYear + 4*cw - 1, yDate + ch);
    }
  }
}

// ------------------------------------------------------------------------
// - Gère + / - , MENU court et combo PLUS+MINUS pendant le mode réglages -
// ------------------------------------------------------------------------
void handleSetupModeButtons(unsigned long nowMs) {
  // Timeout inactivité -> quitter sans sauver
  if (nowMs - lastSetupActionMs >= SETUP_TIMEOUT_MS) {
    exitSetupMode(false);
    return;
  }

  // Blink
  if (nowMs - lastBlinkMs >= SETUP_BLINK_MS) {
    lastBlinkMs = nowMs;
    blinkOn = !blinkOn;
    drawSetupBlinkOnly();
  }

  uint8_t menuNow  = digitalRead(BTN_MENU);
  uint8_t plusNow  = digitalRead(BTN_PLUS);
  uint8_t minusNow = digitalRead(BTN_MINUS);

  // --------------------------------------------------------------------------------------
  // ------------ Combo PLUS+MINUS (maintenir) -> quitter réglages (sauver) ---------------
  // ----------- (Style V21) + Snapshot pour éviter le décalage à la sortie ---------------
  // --- Anti-boucle : après un combo, on attend que + et - soient relâchés (HIGH/HIGH) ---
  // --------------------------------------------------------------------------------------
  static int comboSnapHour  = 0;
  static int comboSnapMin   = 0;
  static int comboSnapDay   = 1;
  static int comboSnapMonth = 1;
  static int comboSnapYear  = 2026;

  if (comboLock) {
    if (plusNow == HIGH && minusNow == HIGH) {
      comboLock = false;
    }
  }

  if (!comboLock && plusNow == LOW && minusNow == LOW) {

    // Snapshot au tout début du combo (première détection LOW/LOW)
    if (!comboPressing) {
      comboSnapHour  = editHour;
      comboSnapMin   = editMin;
      comboSnapDay   = editDay;
      comboSnapMonth = editMonth;
      comboSnapYear  = editYear;

      comboPressing = true;
      comboFired = false;
      comboPressStartMs = nowMs;
    } else if (!comboFired && (nowMs - comboPressStartMs >= COMBO_HOLD_MS)) {
      comboFired = true;
      comboPressing = false;
      comboLock = true;
      lastBtnMs = nowMs;

      // Restaure les valeurs figées (évite que l'appui simultané décale le réglage)
      editHour  = comboSnapHour;
      editMin   = comboSnapMin;
      editDay   = comboSnapDay;
      editMonth = comboSnapMonth;
      editYear  = comboSnapYear;

      exitSetupMode(true);  // sauver + quitter
      lastMenuState  = menuNow;
      lastPlusState  = plusNow;
      lastMinusState = minusNow;
      return;
    }

    // Tant que + et - sont maintenus, aucune action individuelle
    lastMenuState  = menuNow;
    lastPlusState  = plusNow;
    lastMinusState = minusNow;
    return;

  } else {
    comboPressing = false;
  }

  // Boutons (anti-rebond simple)
  if (nowMs - lastBtnMs <= BTN_DEBOUNCE_MS) return;


  // MENU court uniquement -> champ suivant (front descendant)
  if (lastMenuState == HIGH && menuNow == LOW) {
    lastBtnMs = nowMs;
    setupAdvanceField();
  }


  // -------------------------------------------------------------------------
  // PLUS / MINUS : gestion "accord" (+ et -) pour éviter le décalage à la sortie
  // - On attend une courte fenêtre avant de valider un +1/-1
  // - Si l'autre bouton arrive pendant la fenêtre -> c'était un combo -> aucun tick
  // -------------------------------------------------------------------------
  static bool pendingTick = false;
  static int pendingDelta = 0;
  static unsigned long pendingStartMs = 0;
  const unsigned long CHORD_WINDOW_MS = 120UL;

  // Si un tick est en attente, on regarde s'il devient un combo ou s'il doit s'appliquer
  if (pendingTick) {

    // Si les deux sont LOW => accord / combo : on annule le tick individuel
    if (plusNow == LOW && minusNow == LOW) {
      pendingTick = false;
      pendingDelta = 0;
    }
    // Sinon, si la fenêtre est passée => on applique le tick
    else if (nowMs - pendingStartMs >= CHORD_WINDOW_MS) {
      lastBtnMs = nowMs;
      setupChangeValue(pendingDelta);
      pendingTick = false;
      pendingDelta = 0;
    }
  }

  // Front sur PLUS : on met en attente au lieu d'appliquer immédiatement
  if (!pendingTick && lastPlusState == HIGH && plusNow == LOW) {
    pendingTick = true;
    pendingDelta = +1;
    pendingStartMs = nowMs;
  }
  // Front sur MINUS : on met en attente au lieu d'appliquer immédiatement
  else if (!pendingTick && lastMinusState == HIGH && minusNow == LOW) {
    pendingTick = true;
    pendingDelta = -1;
    pendingStartMs = nowMs;
  }


  lastMenuState  = menuNow;
  lastPlusState  = plusNow;
  lastMinusState = minusNow;
}