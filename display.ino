// display.ino - sends the pages to the screen, plus the BOOT button and the optional RC switch

// Copy the latest sensor values into the snapshot the display task reads
void publishTelem() {
  Telem t;
  t.alt = altF; t.vs = vsF; t.pres = presNow; t.temp = tempNow; t.groundP = groundP;
  t.pitch = pitch; t.roll = roll; t.g = gF; t.gMin = gMin; t.gMax = gMax;
  t.fix = gps.location.isValid() && gps.location.age() < 3000;
  t.lat = gps.location.isValid() ? gps.location.lat() : 0;
  t.lon = gps.location.isValid() ? gps.location.lng() : 0;
  t.spd = gps.speed.isValid() ? gps.speed.kmph() : 0;
  t.spdMax = spdMax;
  t.hdg = gps.course.isValid() ? gps.course.deg() : 0;
  t.hdgValid = gps.course.isValid() && gps.course.age() < 3000 && t.spd > 3;  // track is meaningless when slow
  t.sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  t.gps = gpsState;
  t.airborne = airborne; t.bmpOk = bmpOk; t.mpuOk = mpuOk; t.logOk = logOk && !logErr; t.onSD = onSD;
  t.rows = rows; t.logSecs = (millis() - logStart) / 1000; t.flashPct = flashPct;
  strncpy(t.logName, logPath + 1, sizeof(t.logName) - 1);          // without the leading '/'
  char *dot = strchr(t.logName, '.'); if (dot) *dot = 0;            // and without ".csv"
  t.holdFrac = holdFrac; t.phase = phase; t.sent = upSent; t.total = upTotal;
  strncpy(t.msg, uploadMsg, sizeof(t.msg) - 1);
  t.online = netOnline;
  portENTER_CRITICAL(&telemMux);
  shared = t;
  portEXIT_CRITICAL(&telemMux);
}

// Send the 8-bit off-screen buffer to the display, converting each colour index to RGB565
void pushCanvas() {
  static uint16_t line[240];
  const uint8_t *buf = cv->getBuffer();
  tft.startWrite();
  tft.setAddrWindow(0, 0, 240, 240);
  for (int y = 0; y < 240; y++) {
    const uint8_t *row = buf + y * 240;
    for (int x = 0; x < 240; x++) line[x] = palBE[row[x]];
    tft.writePixels(line, 240, true, true);
  }
  tft.endWrite();
}

// Runs forever on the other CPU core, so drawing never slows down logging
void displayTask(void *) {
  for (;;) {
    unsigned long t0 = millis();
    Telem t;
    portENTER_CRITICAL(&telemMux);
    t = shared;
    portEXIT_CRITICAL(&telemMux);
    renderFrame(t, page);
    pushCanvas();
    unsigned long el = millis() - t0;
    vTaskDelay(pdMS_TO_TICKS(el < FRAME_MS ? FRAME_MS - el : 2));   // always yield a little
  }
}

bool initDisplay() {
  tft.begin();                  // 40 MHz SPI
  tft.setRotation(TFT_ROTATION);
  tft.fillScreen(GC9A01A_BLACK);
  cv = new GFXcanvas8(240, 240);
  if (!cv->getBuffer()) { Serial.println("Not enough RAM for the display buffer"); return false; }
  cv->setTextWrap(false);
  for (int i = 0; i < 256; i++) {
    uint16_t c = i < C_COUNT ? PALETTE[i] : 0;
    palBE[i] = (c >> 8) | (c << 8);
  }
  return true;
}

void splash(const char *msg) {
  if (!dispOk) return;
  Telem t; t.bmpOk = bmpOk; t.mpuOk = mpuOk; t.logOk = logOk; t.onSD = onSD;
  drawSplash(t, msg);
  pushCanvas();
}

// Next page that is switched on in PAGE_ON
void nextPage() {
  for (int i = 0; i < P_COUNT; i++) {
    page = (page + 1) % P_COUNT;
    if (PAGE_ON[page]) break;
  }
  prefs.putUChar("page", page);
}

// Short press = next page. Hold 2 s = stop logging and upload.
// Does nothing once logging has stopped (the screen shows the WiFi details then).
void handleButton() {
  static bool prev = false;
  static unsigned long downAt = 0;
  bool pressed = digitalRead(BOOT_BTN) == LOW;
  unsigned long ms = millis();
  if (phase != PH_LOGGING) { prev = pressed; downAt = ms; holdFrac = 0; return; }
  if (pressed && !prev) downAt = ms;
  if (pressed) {
    unsigned long held = ms - downAt;
    holdFrac = held > 400 ? fminf(1.0f, held / 2000.0f) : 0;
    if (held > 2000) { holdFrac = 0; stopLog(); }
  } else {
    if (prev && ms - downAt > 30 && ms - downAt < 800) nextPage();
    holdFrac = 0;
  }
  prev = pressed;
}

#if RC_MODE_PIN >= 0
volatile uint32_t rcRiseUs = 0, rcWidthUs = 0, rcStampUs = 0;
void IRAM_ATTR rcIsr() {
  uint32_t now = micros();
  if (digitalRead(RC_MODE_PIN)) rcRiseUs = now;
  else { uint32_t w = now - rcRiseUs; if (w > 800 && w < 2200) { rcWidthUs = w; rcStampUs = now; } }
}
void startRcSwitch() {
  pinMode(RC_MODE_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(RC_MODE_PIN), rcIsr, CHANGE);
}
// Each flip of the switch (low <-> high) moves to the next page
void handleRcSwitch() {
  static int8_t lastPos = -1;
  if (micros() - rcStampUs > 100000) return;          // no receiver signal
  uint32_t w = rcWidthUs;
  int8_t pos = lastPos;
  if (w > 1650) pos = 1; else if (w < 1350) pos = 0;
  if (lastPos >= 0 && pos != lastPos) nextPage();
  lastPos = pos;
}
#else
void startRcSwitch() {}
void handleRcSwitch() {}
#endif
