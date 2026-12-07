// sensors.ino - barometer, IMU, GPS, and the log file

const char* CSV_HEADER = "time_ms,alt_m,pressure_hPa,temp_C,ax_g,ay_g,az_g,pitch_deg,roll_deg,"
                         "lat,lon,speed_kmh,heading_deg,sats";

bool initBMP() {
  const uint8_t addrs[] = {0x76, 0x77};
  const uint8_t ids[]   = {0x58, 0x60};   // 0x58 = BMP280, 0x60 = BME280 (often sold as BMP280)
  for (uint8_t a : addrs) for (uint8_t id : ids) {
    if (bmp.begin(a, id)) {
      Serial.printf("BMP/BME280 found at 0x%02X (chip id 0x%02X)\n", a, id);
      bmp.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X2,
                      Adafruit_BMP280::SAMPLING_X16, Adafruit_BMP280::FILTER_X16,
                      Adafruit_BMP280::STANDBY_MS_1);
      return true;
    }
  }
  return false;
}

bool initMPU() {
  const uint8_t addrs[] = {0x68, 0x69};
  for (uint8_t a : addrs) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) {
      mpuAddr = a;
      Wire.beginTransmission(a); Wire.write(0x6B); Wire.write(0x00); Wire.endTransmission(); // wake up
      Wire.beginTransmission(a); Wire.write(0x1C); Wire.write(0x10); Wire.endTransmission(); // accel +-8 g
      Wire.beginTransmission(a); Wire.write(0x1B); Wire.write(0x08); Wire.endTransmission(); // gyro +-500 dps
      Wire.beginTransmission(a); Wire.write(0x1A); Wire.write(0x04); Wire.endTransmission(); // low-pass filter
      Serial.printf("MPU6050 found at 0x%02X\n", a);
      return true;
    }
  }
  return false;
}

bool readMPU(float &ax, float &ay, float &az, float &gx, float &gy) {
  Wire.beginTransmission(mpuAddr); Wire.write(0x3B); Wire.endTransmission(false);
  if (Wire.requestFrom((int)mpuAddr, 14) < 14) return false;
  int16_t v[7];
  for (int i = 0; i < 7; i++) { int16_t hi = Wire.read(); int16_t lo = Wire.read(); v[i] = (hi << 8) | lo; }
  ax = v[0] / 4096.0; ay = v[1] / 4096.0; az = v[2] / 4096.0;
  gx = v[4] / 65.5;   gy = v[5] / 65.5;
  return true;
}

void feedGPS() { while (GPSSerial.available()) gps.encode(GPSSerial.read()); }

// GPS dot / pill, 4 times a second. Green = position fix, yellow = the module is talking but has
// no fix yet (normal for the first minute or so outside), red = nothing sensible from the module.
void checkGPS() {
  static uint32_t lastChars = 0, lastGood = 0;
  static unsigned long charsAt = 0, goodAt = 0;
  unsigned long ms = millis();
  uint32_t c = gps.charsProcessed(), g = gps.passedChecksum();
  if (c != lastChars) { lastChars = c; charsAt = ms; }
  if (g != lastGood)  { lastGood = g;  goodAt = ms; }
  if (gps.location.isValid() && gps.location.age() < 3000) gpsState = GPS_FIX;
  else if (goodAt && ms - goodAt < 3000)                   gpsState = GPS_SEARCH;   // proper sentences, no fix yet
  else if (ms < 5000)                                      gpsState = GPS_SEARCH;   // still starting up
  else if (charsAt && ms - charsAt < 3000)                 gpsState = GPS_GARBLED;  // bytes, but none make sense
  else                                                     gpsState = GPS_NODATA;   // nothing at all: wiring or power
  gpsSats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  gpsHdop = gps.hdop.isValid() ? gps.hdop.hdop() : 0;
}

float wrap180(float a) { while (a > 180) a -= 360; while (a < -180) a += 360; return a; }

// At power-up: ground pressure reference (altitude is measured above the launch point),
// gyro bias, and the starting attitude from the accelerometer. The plane must be still.
void calibrate() {
  float pSum = 0, gxSum = 0, gySum = 0, axSum = 0, aySum = 0, azSum = 0; int pN = 0, gN = 0;
  for (int i = 0; i < 60; i++) {
    if (bmpOk) { pSum += bmp.readPressure() / 100.0; pN++; }
    float ax, ay, az, gx, gy;
    if (mpuOk && readMPU(ax, ay, az, gx, gy)) { gxSum += gx; gySum += gy; axSum += ax; aySum += ay; azSum += az; gN++; }
    feedGPS();
    delay(25);
  }
  if (pN) { groundP = pSum / pN; presNow = groundP; }
  if (gN) {
    gxBias = gxSum / gN; gyBias = gySum / gN;
    float ax = axSum / gN, ay = aySum / gN, az = azSum / gN;
    pitch = atan2f(ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
    roll  = atan2f(ay, az) * RAD_TO_DEG;
  }
}

// 100 Hz attitude update (complementary filter). The accelerometer only levels the
// estimate when it reads close to 1 g, so pulls and turns don't drag the horizon around.
void updateIMU() {
  float ax, ay, az, gx, gy;
  if (!mpuOk || !readMPU(ax, ay, az, gx, gy)) return;
  unsigned long now = micros();
  float dt = (now - lastImuUs) / 1e6f; lastImuUs = now;
  if (dt <= 0 || dt > 0.2f) dt = 0.01f;
  gx -= gxBias; gy -= gyBias;
  imuAx = ax; imuAy = ay; imuAz = az;

  pitch -= gy * dt;
  roll  = wrap180(roll + gx * dt);
  float aMag = sqrtf(ax * ax + ay * ay + az * az);
  if (fabsf(aMag - 1.0f) < ACC_GATE) {
    float k = dt / (ATT_TAU + dt);
    float accPitch = atan2f(ax, sqrtf(ay * ay + az * az)) * RAD_TO_DEG;
    float accRoll  = atan2f(ay, az) * RAD_TO_DEG;
    pitch += k * (accPitch - pitch);
    roll   = wrap180(roll + k * wrap180(accRoll - roll));
  }
  gF += 0.3f * (az - gF);                // load factor, lightly smoothed
  if (gF > gMax) gMax = gF;
  if (gF < gMin) gMin = gF;
}

// 20 Hz barometer update: altitude and vertical speed (over a 0.5 s window, then smoothed)
void updateBaro() {
  if (!bmpOk) return;
  presNow = bmp.readPressure() / 100.0f;
  tempNow = bmp.readTemperature();
  altNow  = 44330.0f * (1.0f - powf(presNow / groundP, 0.1903f));
  altF += 0.25f * (altNow - altF);
  unsigned long ms = millis();
  float oldAlt = altHist[altIdx]; unsigned long oldMs = altHistMs[altIdx];
  altHist[altIdx] = altF; altHistMs[altIdx] = ms;
  altIdx = (altIdx + 1) % 10;
  if (altHistFull && ms > oldMs) vsF += 0.2f * ((altF - oldAlt) / ((ms - oldMs) / 1000.0f) - vsF);
  if (altIdx == 0) altHistFull = true;
}

// Open a log: a new numbered file on the SD card if there is one, otherwise the ESP32's flash.
// Called at power-up and again by "New log". If the card was pulled out or swapped since the last
// log, it tries to start it again, and falls back to flash if that fails.
void openLog() {
  rows = 0; logErr = false; logIsFull = false; flashPct = 0;
  onSD = false;
#if SD_CS >= 0
  static bool sdUp = false;
  if (!sdUp) sdUp = SD.begin(SD_CS, SPI, 10000000);   // shares the display's SPI wires
  for (int attempt = 0; sdUp && attempt < 2 && !onSD; attempt++) {
    for (int n = 1; n < 1000; n++) {                    // first unused name: flight001.csv, flight002.csv, ...
      snprintf(logPath, sizeof logPath, "/flight%03d.csv", n);
      if (!SD.exists(logPath)) break;
    }
    logFile = SD.open(logPath, "w");
    if (logFile) { onSD = true; logFS = &SD; }
    else if (attempt == 0) { SD.end(); sdUp = SD.begin(SD_CS, SPI, 10000000); }   // card swapped? start it again
  }
  if (!onSD) Serial.println("No SD card, logging to flash instead");
#endif
  if (!onSD) {
    static bool flashUp = false;
    if (!flashUp) flashUp = LittleFS.begin(true);
    if (!flashUp) { Serial.println("Flash filesystem failed"); logOk = false; return; }
    logFS = &LittleFS;
    strcpy(logPath, "/flight.csv");
    LittleFS.remove(logPath);                           // flash holds one flight: the newest
    logFile = LittleFS.open(logPath, "w");
  }
  logOk = (bool)logFile;
  if (logOk) logFile.println(CSV_HEADER);
}

// Stop logging and keep the file for the dashboard. Called from loop() (landing, flash full,
// Collect now) or handleButton() (BOOT held 2 s). The sensors keep running for the Live tab and the
// WiFi stays on, until "New log" or power-off.
void stopLog() {
  if (phase != PH_LOGGING) return;
  logFile.close();
  endSecs = (millis() - logStart) / 1000;
  collectReq = false;
  strlcpy(uploadMsg, netOnline ? "CONNECTED" : "WAITING", sizeof uploadMsg);
  phase = PH_UPLOAD;   // only now can /log hand out this file
  Serial.printf("Logging stopped: %s, %lu samples. Join WiFi \"%s\" and open http://192.168.4.1\n",
                logPath + 1, (unsigned long)rows, AP_SSID);
}

// "New log" from the dashboard: close the current log (it stays on the SD card; on flash the new
// one replaces it), re-zero altitude and gyro (the plane must be still for about 1.5 s), then log
// to a new file. Same as a power-up, without touching the plane.
void startNewLog() {
  newLogReq = false;
  collectReq = false;
  if (phase == PH_LOGGING) logFile.close();
  phase = PH_ZEROING;                 // the screen shows "Keep still..."
  publishTelem();
  calibrate();
  airborne = false; landedSince = 0; flying = false; lowSince = 0; groundAlt = 0;
  altNow = altF = vsF = 0; altIdx = 0; altHistFull = false;
  gF = gMin = gMax = 1; spdMax = 0;
  upSent = upTotal = 0; uploadMsg[0] = 0;
  openLog();
  logStart = lastFlush = millis();
  lastImuUs = micros();
  phase = PH_LOGGING;
  Serial.printf("New log: %s%s\n", onSD ? "SD card " : "flash ", logPath);
}

// One sample as a CSV line, without the newline. Same columns as CSV_HEADER.
int formatSample(const Sample &s, char *buf, size_t len) {
  return snprintf(buf, len, "%lu,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.1f,%.1f,%.6f,%.6f,%.1f,%.0f,%d",
                  (unsigned long)s.t, s.alt, s.pres, s.temp, s.ax, s.ay, s.az, s.pitch, s.roll,
                  s.lat, s.lon, s.spd, s.hdg, (int)s.sats);
}

// 5 Hz, from power-up to power-off. Each sample goes to the Live tab, and into the log file while
// logging. Same columns as before, so old logs and the dashboard still match.
void logSample() {
  bool fix = gps.location.isValid();
  Sample s;
  s.t = millis();
  s.alt = altNow; s.pres = presNow; s.temp = tempNow;
  s.ax = imuAx; s.ay = imuAy; s.az = imuAz; s.pitch = pitch; s.roll = roll;
  s.lat = fix ? gps.location.lat() : 0;
  s.lon = fix ? gps.location.lng() : 0;
  s.spd = gps.speed.isValid() ? gps.speed.kmph() : 0;
  s.hdg = gps.course.isValid() ? gps.course.deg() : 0;
  s.sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
  float spd = s.spd;
  if (fix && spd > spdMax) spdMax = spd;

  portENTER_CRITICAL(&ringMux);
  uint32_t k = ringSeq + 1;
  ring[k % RING_N] = s;
  ringSeq = k;
  portEXIT_CRITICAL(&ringMux);

  if (phase == PH_LOGGING && logOk) {
    char line[160];
    int n = formatSample(s, line, sizeof line - 1);
    if (n > (int)sizeof line - 2) n = sizeof line - 2;
    line[n++] = '\n'; line[n] = 0;
    if (logFile.print(line) != (size_t)n) logErr = true;   // card pulled out, or full
    rows++;
    if (millis() - lastFlush > 5000) { logFile.flush(); lastFlush = millis(); }
    if (!onSD && rows % 10 == 0) {       // flash is small, so check free space every 2 s
      size_t used = LittleFS.usedBytes(), total = LittleFS.totalBytes();
      flashPct = 100.0f * used / total;
      logIsFull = used > total - 20000;
    }
  }

  // landing detection: was above 15 m, now below 5 m and slow for 15 s
  if (altNow > 15) airborne = true;
  if (airborne && altNow < 5 && spd < 6) {
    if (!landedSince) landedSince = millis();
  } else landedSince = 0;

  // WiFi on/off: flying = more than 5 m above the ground or faster than 20 km/h; back on the
  // ground = within 3 m and slower than 6 km/h for 3 s. The ground height follows the barometer
  // slowly while sitting, so weather drift over a long session doesn't count as a climb.
  // GPS speed only counts with a current fix, so a GPS that is still finding itself on the bench
  // can't switch the WiFi off.
  float gspd = (fix && gps.location.age() < 3000) ? spd : 0;
  if (!flying) groundAlt += (altNow - groundAlt) * (0.2f / 60.0f);   // 60 s time constant at 5 Hz
  float agl = altNow - groundAlt;
  if (agl > 5 || gspd > 20) { flying = true; lowSince = 0; }
  else if (flying && agl < 3 && gspd < 6) {
    if (!lowSince) lowSince = millis();
    else if (millis() - lowSince > 3000) flying = false;
  } else lowSince = 0;
}
