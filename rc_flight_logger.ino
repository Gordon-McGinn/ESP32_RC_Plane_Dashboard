/*
  RC plane flight logger + round instrument display for ESP32 (ESP32-WROOM-32E)
  Sensors: BMP280 (I2C), MPU6050 (I2C), NEO-6M GPS (UART2)
  Display: Adafruit 1.28" 240x240 round TFT, GC9A01A (SPI)
  Storage: microSD card module (SPI, shares the display's SPI pins)

  The sketch is split into tabs (all files must sit in a folder named rc_flight_logger):
    rc_flight_logger.ino  settings, wiring, setup() and loop()      <- this file
    sensors.ino           barometer, IMU, GPS and the log file
    display.ino           sends pages to the screen, button and RC switch
    upload.ino            the plane's own WiFi network + the web server for the dashboard
    instruments.h         drawing of every display page
    dashboard.h           the dashboard web page, built into the sketch (copy of rc_dashboard.html)

  Libraries to install (Arduino IDE > Library Manager):
    - Adafruit BMP280 Library (also installs Adafruit Unified Sensor and BusIO)
    - Adafruit GC9A01A (also installs Adafruit GFX Library)
    - TinyGPSPlus (by Mikal Hart)
  (WiFi, WebServer and DNSServer come with the ESP32 board package. PubSubClient isn't needed any more.)
  Board: "ESP32 Dev Module"

  Wiring:
    BMP280 + MPU6050: VCC->3V3, GND->GND, SDA->GPIO21, SCL->GPIO22
    NEO-6M: TX->GPIO16, RX->GPIO17, VCC->3V3 (or 5V if your module needs it), GND->GND
    Display board: VIN->3V3, GND->GND, SCK->GPIO18, MOSI->GPIO23,
                   TFTCS->GPIO5, DC->GPIO27, RST->GPIO33
                   (leave its MISO, SDCS and Lite pins unconnected)
    SD card module: 3V3->3V3, GND->GND, CLK->GPIO18, MOSI->GPIO23, MISO->GPIO19, CS->GPIO4
                   (CLK and MOSI are shared with the display: both boards go to the same pins)
    Optional RC receiver channel for switching pages in flight: signal->GPIO34, GND->GND.
                   Set RC_MODE_PIN to 34 below. If the receiver outputs a 5 V signal,
                   use a divider (e.g. 10k / 20k) so GPIO34 sees 3.3 V max.

  SD card: microSD formatted FAT32 (32 GB or smaller). Every flight gets its own file
  (flight001.csv, flight002.csv, ...) with a header row, so you can open it straight in Excel.
  With no card in, it logs to the ESP32's own flash instead (one flight, erased at power-up).

  Mounting: MPU6050 flat, X axis toward the nose, Z axis up.
  Pitch: nose up is positive. Roll: right wing down is positive.

  Display pages (short press BOOT, or flip the RC switch, to go to the next page):
    1. Attitude indicator (artificial horizon)   5. Heading (GPS track)
    2. Altimeter (classic two-hand dial)          6. Temperature + pressure
    3. Climb rate (VSI)                           7. G-meter with min/max peaks
    4. Ground speed (GPS)                         8. Status (GPS, logging, sensors)
  Turn pages off in PAGE_ON below. The page you were on is remembered after power-off.

  How it works:
    1. Keep the plane still at power-up for about 1.5 s while it zeroes altitude and the gyro.
    2. Logs 5 samples per second from power-up.
    3. The plane makes its own WiFi network (AP_SSID below). No phone hotspot or internet needed.
       Join it with your phone or laptop: the dashboard pops up by itself, or go to http://192.168.4.1
       Dots at the bottom of the screen: GPS (green = fix, yellow = searching, red = no data from
       the GPS module) and blue = something is connected to the plane's WiFi.
       The WiFi switches off while it's flying and comes back about 3 s after it's on the ground.
    4. Dashboard, "Flight data" tab:
       "Collect now" stops the logging and downloads the flight. No need to touch the plane.
       Pressed while it's flying, the dashboard waits and collects it after landing.
       "New log" starts a fresh recording without power-cycling: it re-zeroes altitude and the gyro
       (keep the plane still for 2 s) and logs to a new file (SD card) or over the old one (flash).
       The pills at the top show GPS status, and whether the log is going to the SD card or flash.
    5. Dashboard, "Live" tab: the plane's readings as they happen (5 per second), for checking it on
       the ground. Logging carries on in the background. Live stops while it's flying (WiFi off).
    6. The old ways still work: when it detects landing (or you hold BOOT for 2 s) it stops logging,
       and the screen shows the WiFi name and address. The open dashboard downloads it by itself.
       "Get flight data" downloads it again, or an older flight picked from the list (SD card only).
       Once stopped, it stays stopped until "New log" or the next power-up.
    Tip: a phone may warn that the network has no internet. Choose to stay connected. If the page
    still won't load, switch off mobile data while you're on the plane's WiFi.
    The satellite map in the dashboard needs internet. On the plane's WiFi the track is drawn on a
    plain grid; leave the page open, go back to normal WiFi or mobile data, and the map fills in.
*/
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <FS.h>
#include <LittleFS.h>
#include <SD.h>
#include <Preferences.h>
#include <SPI.h>
#include <Adafruit_BMP280.h>
#include <TinyGPSPlus.h>
#include <Adafruit_GC9A01A.h>

// ---------- EDIT THESE ----------
const char AP_SSID[]   = "RC-Logger";   // name of the plane's own WiFi network
const char AP_PASS[]   = "flylogger";   // its password: 8 or more characters, or "" for an open network
#define AP_CHANNEL     6   // WiFi channel 1-11. Only change it if the field is crowded with other networks

#define AVIATION_UNITS 0   // 0 = metres, m/s, km/h    1 = feet, ft/min, knots (display only, the log stays metric)
#define TFT_ROTATION   0   // 0-3, turns the picture in 90 degree steps to suit how the display is mounted
#define RC_MODE_PIN   -1   // -1 = off. Set to 34 to switch pages from a receiver channel (each switch flip = next page)
#define SD_CS          4   // SD card module's CS pin. -1 = don't use an SD card
#define WIFI_IN_AIR    0   // 0 = WiFi off while flying (keeps it clear of the 2.4 GHz RC link). 1 = stay online in the air

// Pages to show (true = on). Order: attitude, altimeter, climb, speed, heading, temp, g-meter, status
const bool PAGE_ON[] = { true, true, true, true, true, true, true, true };
// --------------------------------

#define SDA_PIN 21
#define SCL_PIN 22
#define GPS_RX  16   // ESP32 RX2, connects to GPS TX
#define GPS_TX  17   // ESP32 TX2, connects to GPS RX
#define BOOT_BTN 0
#define LOG_HZ  5

#define TFT_CS   5   // SCK = GPIO18, MOSI = GPIO23, MISO = GPIO19 are the ESP32's default SPI pins
#define TFT_DC   27
#define TFT_RST  33
#define FRAME_MS 66  // display refresh period, about 15 frames per second

// Attitude filter tuning
const float ATT_TAU  = 1.5f;   // seconds. Larger = trusts the gyro longer, smaller = pulls to the accelerometer faster
const float ACC_GATE = 0.12f;  // ignore the accelerometer for leveling when |accel| differs from 1 g by more than this

#include "instruments.h"
static_assert(sizeof(PAGE_ON) / sizeof(PAGE_ON[0]) == P_COUNT, "PAGE_ON needs one entry per page");
static_assert(sizeof(AP_PASS) == 1 || sizeof(AP_PASS) >= 9, "AP_PASS must be 8 or more characters, or \"\" for an open network");

Adafruit_BMP280 bmp;
TinyGPSPlus gps;
HardwareSerial GPSSerial(2);
WebServer web(80);
DNSServer dns;
Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
Preferences prefs;

// log file (SD card if there is one, otherwise the ESP32's flash)
File logFile;
fs::FS *logFS = &LittleFS;
char logPath[20] = "/flight.csv";
bool onSD = false, logOk = false, logIsFull = false;
bool logErr = false;                 // a write to the log failed (SD card pulled out?)
uint32_t rows = 0, endSecs = 0; float flashPct = 0;

// Recent samples for the dashboard's Live tab: written 5 times a second by loop() (core 1),
// read by the web server (core 0). Sample number k sits at ring[k % RING_N].
struct Sample {
  uint32_t t; float alt, pres, temp, ax, ay, az, pitch, roll; double lat, lon; float spd, hdg; uint8_t sats;
};
#define RING_N 64                    // about 13 s at 5 Hz
Sample ring[RING_N];
volatile uint32_t ringSeq = 0;       // number of the newest sample
portMUX_TYPE ringMux = portMUX_INITIALIZER_UNLOCKED;

// GPS status (checkGPS)
uint8_t gpsState = GPS_SEARCH, gpsSats = 0;
float gpsHdop = 0;

// sensor state
uint8_t mpuAddr = 0;
float groundP = 1013.25;
float pitch = 0, roll = 0, gxBias = 0, gyBias = 0;
float imuAx = 0, imuAy = 0, imuAz = 1, gF = 1, gMin = 1, gMax = 1;
float presNow = 1013.25, tempNow = 0, altNow = 0, altF = 0, vsF = 0, spdMax = 0;
float altHist[10]; unsigned long altHistMs[10]; uint8_t altIdx = 0; bool altHistFull = false;
bool airborne = false;
float groundAlt = 0;                // slowly follows the barometer while on the ground (WiFi on/off)
unsigned long lowSince = 0;
volatile bool collectReq = false;   // "Collect now" from the dashboard
volatile bool newLogReq = false;    // "New log" from the dashboard
volatile bool flying = false;       // WiFi is kept off while this is true
volatile bool netOnline = false;    // a phone or laptop is on the plane's WiFi
bool bmpOk = false, mpuOk = false, dispOk = false;
unsigned long lastImuUs = 0, lastBaroMs = 0, lastLogMs = 0, lastTelemMs = 0, lastGpsChkMs = 0,
              landedSince = 0, lastFlush = 0, logStart = 0;

// shared with the display task (runs on the other CPU core)
volatile uint8_t page = P_ATTITUDE;
Telem shared;
portMUX_TYPE telemMux = portMUX_INITIALIZER_UNLOCKED;
volatile uint8_t phase = PH_LOGGING;
char uploadMsg[32] = "";
uint32_t upSent = 0, upTotal = 0;
float holdFrac = 0;
uint16_t palBE[256];   // palette, byte-swapped for the SPI transfer

void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN, INPUT_PULLUP);
#if SD_CS >= 0
  pinMode(SD_CS, OUTPUT); digitalWrite(SD_CS, HIGH);   // keep the SD card quiet while the display starts
#endif
  Wire.begin(SDA_PIN, SCL_PIN); Wire.setClock(400000);
  GPSSerial.setRxBufferSize(1024);
  GPSSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);
  prefs.begin("display", false);
  page = prefs.getUChar("page", P_ATTITUDE) % P_COUNT;
  if (!PAGE_ON[page]) nextPage();

  dispOk = initDisplay();
  bmpOk = initBMP();
  mpuOk = initMPU();
  openLog();
  if (!bmpOk) Serial.println("BMP280 NOT FOUND. Check wiring.");
  if (!mpuOk) Serial.println("MPU6050 NOT FOUND. Check wiring.");
  Serial.printf("Logging to %s%s\n", onSD ? "SD card " : "flash ", logPath);
  splash("Keep still...");
  calibrate();

  logStart = millis();
  lastImuUs = micros();
  publishTelem();
  if (dispOk) xTaskCreatePinnedToCore(displayTask, "display", 8192, nullptr, 1, nullptr, 0);
  xTaskCreatePinnedToCore(netTask, "net", 8192, nullptr, 1, nullptr, 0);   // the plane's WiFi + dashboard, from power-up
  startRcSwitch();
  Serial.println("Logging started.");
}

void loop() {
  feedGPS();
  unsigned long ms = millis();
  if (micros() - lastImuUs >= 10000) updateIMU();                          // 100 Hz
  if (ms - lastBaroMs >= 50) { lastBaroMs = ms; updateBaro(); }            // 20 Hz
  if (ms - lastLogMs >= 1000 / LOG_HZ) { lastLogMs = ms; logSample(); }    // 5 Hz
  if (ms - lastTelemMs >= 20) { lastTelemMs = ms; publishTelem(); }        // to the display
  if (ms - lastGpsChkMs >= 250) { lastGpsChkMs = ms; checkGPS(); }         // GPS dot / pill
  handleButton();
  handleRcSwitch();
  if (phase == PH_LOGGING && ((landedSince && millis() - landedSince > 15000) || logIsFull || collectReq)) stopLog();
  if (newLogReq) startNewLog();
}
