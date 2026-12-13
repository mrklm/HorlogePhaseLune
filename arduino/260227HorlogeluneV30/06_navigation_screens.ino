// --------------------------------------------------------
// ---------------- MENU TOURNANT PLEIN ÉCRAN  ------------
// --------------------------------------------------------
void showScreen(ScreenId s) {
  currentScreen = s;
  myGLCD.clrScr();
  delay(80); // petit temps de stabilisation TFT

  switch (currentScreen) {
    case SCR_GENERAL:
      lastPhase = -1; // force le texte phase lune à se redessiner proprement
      afficherHorloge();
      break;

    case SCR_COURBES:
      graphZoomLevel = 0;  // retour sur "sur 10 jours" à chaque entrée écran courbes
      graphCacheSlot[0] = 0xFFFFFFFFUL; // vide le cache
      afficherGraphHistorique10J();
      lastGraphMs = millis();
      break;

    case SCR_MAREES:
      maregrammeOffsetEvents = 0;   // retour sur "maintenant" à chaque entrée écran marées
      afficherMaregramme();
      lastMaregrammeMs = millis();
      break;


    case SCR_ZOOM_LUNE:
      navRequest = 0; // permet d'interrompre le chargement RAW avec un bouton
      afficherLune(lastPhase, true);

      // Si un bouton a été pressé pendant le dessin : navigation immédiate
      if (navRequest == 2) {
        showScreen(SCR_GENERAL);
        return;
      }
      if (navRequest == +1) {
        cycleScreen(+1);
        return;
      }
      if (navRequest == -1) {
        cycleScreen(-1);
        return;
      }

      lastZoomLuneMs = millis();
      break;

  case SCR_TEMPERATURE:
  lastDisplayedTempInt = 9999;     // (garde, même si plus utilisé ailleurs)
  lastDisplayedTemp10Full = 9999;  // force un redraw à l'entrée (au dixième)
  afficherTemperaturePleinEcran();
  lastTempScreenMs = millis();
  break;

  }
}

void cycleScreen(int dir) {
  int s = (int)currentScreen + dir;
  if (s < 0) s = 4;
  if (s > 4) s = 0;
  showScreen((ScreenId)s);
}
