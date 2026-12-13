// -----------------------------------------------------------------------------
// ---------------- Mini-graph utilities: effacement et dessin -----------------
// -----------------------------------------------------------------------------

void effacerGraphTemp() {
  myGLCD.setColor(0,0,0);
  myGLCD.fillRect(GRAPH_TEMP_X, GRAPH_TEMP_Y, GRAPH_TEMP_X + GRAPH_W, GRAPH_TEMP_Y + GRAPH_H);
}
void effacerGraphHum() {
  myGLCD.setColor(0,0,0);
  myGLCD.fillRect(GRAPH_HUM_X, GRAPH_HUM_Y, GRAPH_HUM_X + GRAPH_W, GRAPH_HUM_Y + GRAPH_H);
}

// mapFloat: mappe une valeur float de [inMin,inMax] -> [outMin,outMax]

int mapFloatToInt(float v, float inMin, float inMax, int outMin, int outMax) {
  if (inMax == inMin) return outMax;
  float ratio = (v - inMin) / (inMax - inMin);
  if (ratio < 0) ratio = 0;
  if (ratio > 1) ratio = 1;
  return outMin + (int)((outMax - outMin) * ratio + 0.5);
}

// -----------------------------------------------------------------------------
// -----------Dessine le mini-graph pour la température (10 jours)-------------
// ----------------------------------------------------------------------------

void dessinerGraphTemp() {
  effacerGraphTemp();

  myGLCD.setColor(120,120,120);
  myGLCD.drawRect(GRAPH_TEMP_X, GRAPH_TEMP_Y, GRAPH_TEMP_X + GRAPH_W, GRAPH_TEMP_Y + GRAPH_H);

  float minV = tempDailyAvg[0], maxV = tempDailyAvg[0];
  for (int i=0;i<DAYS_HISTORY;i++){
    if (tempDailyAvg[i] < minV) minV = tempDailyAvg[i];
    if (tempDailyAvg[i] > maxV) maxV = tempDailyAvg[i];
  }
  if (maxV - minV < 1.0) { minV -= 1.0; maxV += 1.0; }

  int stepX = (GRAPH_W) / (DAYS_HISTORY - 1);
  for (int i=0;i<DAYS_HISTORY-1;i++){
    int x1 = GRAPH_TEMP_X + i*stepX;
    int x2 = GRAPH_TEMP_X + (i+1)*stepX;
    int y1 = mapFloatToInt(tempDailyAvg[i], minV, maxV, GRAPH_TEMP_Y + GRAPH_H, GRAPH_TEMP_Y);
    int y2 = mapFloatToInt(tempDailyAvg[i+1], minV, maxV, GRAPH_TEMP_Y + GRAPH_H, GRAPH_TEMP_Y);

    myGLCD.setColor(couleurTemp(lastTemp));  // couleur basée sur la température temps réel
    myGLCD.drawLine(x1,y1,x2,y2);
  }
}

// ----------------------------------------------------------
// ----Dessine le mini-graph pour l'humidité (10 jours),----- 
// ---------- couleur dynamique selon humidité ---------------
// ----------------------------------------------------------

void dessinerGraphHum() {
  effacerGraphHum();

  myGLCD.setColor(120,120,120);
  myGLCD.drawRect(GRAPH_HUM_X, GRAPH_HUM_Y, GRAPH_HUM_X + GRAPH_W, GRAPH_HUM_Y + GRAPH_H);

  float minV = humDailyAvg[0], maxV = humDailyAvg[0];
  for (int i=0;i<DAYS_HISTORY;i++){
    if (humDailyAvg[i] < minV) minV = humDailyAvg[i];
    if (humDailyAvg[i] > maxV) maxV = humDailyAvg[i];
  }
  if (maxV - minV < 2.0) { minV -= 2.0; maxV += 2.0; }

  int stepX = (GRAPH_W) / (DAYS_HISTORY - 1);
  for (int i=0;i<DAYS_HISTORY-1;i++){
    int x1 = GRAPH_HUM_X + i*stepX;
    int x2 = GRAPH_HUM_X + (i+1)*stepX;
    int y1 = mapFloatToInt(humDailyAvg[i], minV, maxV, GRAPH_HUM_Y + GRAPH_H, GRAPH_HUM_Y);
    int y2 = mapFloatToInt(humDailyAvg[i+1], minV, maxV, GRAPH_HUM_Y + GRAPH_H, GRAPH_HUM_Y);

    myGLCD.setColor(couleurHum((float)lastHum));  // couleur basée sur l'humidité temps réel
    myGLCD.drawLine(x1,y1,x2,y2);
  }
}

// --------------------------------------------
// ----------- redessine les deux graph -------
// --------------------------------------------
void afficherMiniGraphs() {
  dessinerGraphTemp();
  dessinerGraphHum();
}
