# ESP32_RC_Plane_Dashboard
ESP 32 flight data tracker for an ESP32-WROOM using MPU6050, BMP280, NEO-6M GPS, and GC9A01 display. Uploads flight data via ESP's own hosted Wi-Fi. Can be implemented on existing airframe structures.  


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
