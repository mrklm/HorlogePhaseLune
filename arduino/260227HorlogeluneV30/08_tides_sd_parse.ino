// -----------------------------------------------------------------------------
// ---------------------------- Marées : parsing ligne -------------------------
// -----------------------------------------------------------------------------
bool parseTideLine(const char* line, TideEvent &e) {
  if (!line || line[0] == '\0') return false;
  if (line[0] == '#') return false;

  char buf[80];
  strncpy(buf, line, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';

  size_t n = strlen(buf);
  if (n > 0 && buf[n - 1] == '\r') buf[n - 1] = '\0';

  char* tokDate   = strtok(buf, ";");
  char* tokTime   = strtok(NULL, ";");
  char* tokType   = strtok(NULL, ";");
  char* tokHeight = strtok(NULL, ";");
  char* tokCoef   = strtok(NULL, ";");

  if (!tokDate || !tokTime || !tokType || !tokHeight) return false;

  int yy, mo, dd;
  int hh, mm;

  if (sscanf(tokDate, "%d-%d-%d", &yy, &mo, &dd) != 3) return false;
  if (sscanf(tokTime, "%d:%d", &hh, &mm) != 2) return false;

  char t = tokType[0];
  if (!(t == 'H' || t == 'L')) return false;

  e.year   = (uint16_t)yy;
  e.month  = (uint8_t)mo;
  e.day    = (uint8_t)dd;
  e.hour   = (uint8_t)hh;
  e.minute = (uint8_t)mm;
  e.type   = t;
  e.height = atof(tokHeight);
  e.coef   = tokCoef ? atoi(tokCoef) : 0;
  e.valid  = true;

  return true;
}

// -----------------------------------------------------------------------------
// ----------------------- Marées : comparaison date/heure ---------------------
// -----------------------------------------------------------------------------
bool isEventAfterOrEqual(const DateTime &now, const TideEvent &e) {

  uint32_t nowKey =
    (uint32_t)now.year()  * 100000000UL +
    (uint32_t)now.month() * 1000000UL   +
    (uint32_t)now.day()   * 10000UL     +
    (uint32_t)now.hour()  * 100UL       +
    (uint32_t)now.minute();

  uint32_t eKey =
    (uint32_t)e.year  * 100000000UL +
    (uint32_t)e.month * 1000000UL   +
    (uint32_t)e.day   * 10000UL     +
    (uint32_t)e.hour  * 100UL       +
    (uint32_t)e.minute;

  return (eKey >= nowKey);
}
// ----------------------------------------------------------------------------
// -------- Marées : conversion TideEvent -> DateTime --------------------------
// ----------------------------------------------------------------------------
DateTime tideEventToDateTime(const TideEvent &e) {
  return DateTime(e.year, e.month, e.day, e.hour, e.minute, 0);
}

// ----------------------------------------------------------------------------
// -------- Marées : événement le plus proche (entre prev et next) -------------
// ----------------------------------------------------------------------------
bool getClosestTideEventFromSD(const DateTime &now, TideEvent &outClosest) {

  TideEvent p, n;
  p.valid = false;
  n.valid = false;

  if (!getPrevNextTideFromSD(now, p, n)) return false;

  // Si l'un manque, on prend l'autre
  if (p.valid && !n.valid) { outClosest = p; return true; }
  if (!p.valid && n.valid) { outClosest = n; return true; }
  if (!p.valid && !n.valid) return false;

  DateTime dp = tideEventToDateTime(p);
  DateTime dn = tideEventToDateTime(n);

  int32_t dPrev = (int32_t)now.unixtime() - (int32_t)dp.unixtime(); // >= 0
  int32_t dNext = (int32_t)dn.unixtime() - (int32_t)now.unixtime(); // >= 0

  if (dPrev <= dNext) outClosest = p;
  else                outClosest = n;

  return true;
}

// ----------------------------------------------------------------------------
// -------- Marées : sélection = closest (offset 0) + offsetEvents -------------
// ----------------------------------------------------------------------------
bool getTideEventFromClosestWithOffset(const DateTime &now, int16_t offsetEvents, TideEvent &outSel) {

  TideEvent cur;
  if (!getClosestTideEventFromSD(now, cur)) return false;
  if (!cur.valid) return false;

  if (offsetEvents == 0) {
    outSel = cur;
    return true;
  }

  DateTime curDt = tideEventToDateTime(cur);

  if (offsetEvents > 0) {
    for (int16_t k = 0; k < offsetEvents; k++) {
      TideEvent nxt;
      DateTime afterCur = curDt + TimeSpan(60); // +60s pour éviter de retomber sur le même
      if (!getNextTideEventFromSD(afterCur, nxt)) return false;
      cur = nxt;
      curDt = tideEventToDateTime(cur);
    }
  } else {
    for (int16_t k = 0; k < (-offsetEvents); k++) {
      TideEvent prv;
      DateTime beforeCur = curDt - TimeSpan(60); // -60s pour éviter de retomber sur le même
      if (!getPrevTideEventFromSD(beforeCur, prv)) return false;
      cur = prv;
      curDt = tideEventToDateTime(cur);
    }
  }

  outSel = cur;
  return true;
}

// -----------------------------------------------------------------------------
// ----------------------- Marées : lire le prochain event ---------------------
// -----------------------------------------------------------------------------
bool getNextTideEventFromSD(const DateTime &now, TideEvent &out) {

  File f = SD.open(getTideFileName(), FILE_READ);
  if (!f) {
    Serial.print("Fichier marées introuvable: ");
    Serial.println(getTideFileName());

    return false;
  }
  
  char line[90];

  while (f.available()) {

    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';

    TideEvent e;
    e.valid = false;

    if (!parseTideLine(line, e)) continue;

    if (isEventAfterOrEqual(now, e)) {
      out = e;
      f.close();
      return true;
    }
  }

  f.close();
  return false;
}

bool getPrevTideEventFromSD(const DateTime &now, TideEvent &out) {

  File f = SD.open(getTideFileName(), FILE_READ);
  if (!f) {
    Serial.print("Fichier marées introuvable: ");
    Serial.println(getTideFileName());
    return false;
  }

  uint32_t nowKey =
    (uint32_t)now.year()  * 100000000UL +
    (uint32_t)now.month() * 1000000UL   +
    (uint32_t)now.day()   * 10000UL     +
    (uint32_t)now.hour()  * 100UL       +
    (uint32_t)now.minute();

  char line[90];

  bool found = false;
  uint32_t bestKey = 0;
  TideEvent best;
  best.valid = false;

  while (f.available()) {

    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';

    TideEvent e;
    e.valid = false;

    if (!parseTideLine(line, e)) continue;

    uint32_t eKey =
      (uint32_t)e.year  * 100000000UL +
      (uint32_t)e.month * 1000000UL   +
      (uint32_t)e.day   * 10000UL     +
      (uint32_t)e.hour  * 100UL       +
      (uint32_t)e.minute;

    // On garde le dernier évènement <= maintenant (le plus proche dans le passé)
    if (eKey <= nowKey) {
      if (!found || eKey > bestKey) {
        best = e;
        bestKey = eKey;
        found = true;
      }
    }
  }

  f.close();

  if (found) {
    out = best;
    return true;
  }

  return false;
}

bool getPrevNextTideFromSD(const DateTime &now, TideEvent &prevOut, TideEvent &nextOut) {

  prevOut.valid = false;
  nextOut.valid = false;

  File f = SD.open(getTideFileName(), FILE_READ);
  if (!f) {
    Serial.print("Fichier marées introuvable: ");
    Serial.println(getTideFileName());
    return false;
  }

  char line[90];
  TideEvent last;
  last.valid = false;

  while (f.available()) {

    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';

    // Si le fichier vient de Windows (CRLF), on supprime le '\r' final
    if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

    TideEvent e;
    e.valid = false;

    if (!parseTideLine(line, e)) continue;

    if (isEventAfterOrEqual(now, e)) {
      // Premier event >= now : NEXT
      nextOut = e;
      nextOut.valid = true;

      // Dernier event < now (dans le fichier) : PREV si on en a un
      if (last.valid) {
        prevOut = last;
        prevOut.valid = true;
      }

      f.close();
      return true;
    }

    // e est encore dans le passé : mémoriser
    last = e;
    last.valid = true;
  }

  f.close();

  // now après le dernier event du fichier : prev = dernier event, next invalide
  if (last.valid) {
    prevOut = last;
    prevOut.valid = true;
  }

  return prevOut.valid;
}

  //-------------------------------------------------------------------------------------
  //----------------------------- Moteur Marégramme -------------------------------------
  //-------------------------------------------------------------------------------------

float tideHeightInterpolated(uint32_t t, uint32_t t0, float h0, uint32_t t1, float h1) {
  if (t1 <= t0) return h0;
  float frac = (float)(t - t0) / (float)(t1 - t0);  // 0..1
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;

  // Interpolation cosinus demi-période : lisse et “marée-like”
  float mid = (h0 + h1) * 0.5f;
  float amp = (h0 - h1) * 0.5f;
  float h = mid + amp * cosf(3.1415926f * frac);
  return h;
}

bool loadTideEventsAround(const DateTime &center, int hoursBefore, int hoursAfter,
                          TideEvent *events, int maxEvents, int &count) {

  count = 0;

  DateTime start = center - TimeSpan((int32_t)hoursBefore * 3600L);
  DateTime end   = center + TimeSpan((int32_t)hoursAfter  * 3600L);

  // Marge pour garantir un point avant/après pour l'interpolation
  DateTime startPad = start - TimeSpan(8L * 3600L);
  DateTime endPad   = end   + TimeSpan(8L * 3600L);

  uint32_t startU = startPad.unixtime();
  uint32_t endU   = endPad.unixtime();

  File f = SD.open(getTideFileName(), FILE_READ);
  if (!f) {
    Serial.print("Fichier marées introuvable: ");
    Serial.println(getTideFileName());
    return false;
  }

  char line[90];

  while (f.available()) {
    int len = f.readBytesUntil('\n', line, sizeof(line) - 1);
    line[len] = '\0';
    if (len > 0 && line[len - 1] == '\r') line[len - 1] = '\0';

    TideEvent e;
    e.valid = false;
    if (!parseTideLine(line, e)) continue;

    DateTime dt(e.year, e.month, e.day, e.hour, e.minute, 0);
    uint32_t u = dt.unixtime();

    if (u < startU) continue;
    if (u > endU) break; // fichier chronologique

    if (count < maxEvents) {
      events[count++] = e;
    } else {
      break;
    }
  }

  f.close();

  return (count >= 2);
}