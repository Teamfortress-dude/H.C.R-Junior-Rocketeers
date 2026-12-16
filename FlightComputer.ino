#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_BME280.h>
#include <LittleFS.h>

// ---------------- Configuration ----------------
const int   PIN_SDA            = 5;
const int   PIN_SCL            = 6;
const int   PIN_SERVO          = 4;

const float LAUNCH_G           = 3.0;    // launch threshold (g)
const unsigned long LAUNCH_CONFIRM_MS = 100;  // must stay above LAUNCH_G this long
const float BURNOUT_G          = 1.5;    // burnout threshold (g)

const bool  SEPARATE_AT_APOGEE = true;   // see header comment
const float APOGEE_DROP_M      = 2.0;    // altitude must fall this far below peak...
const int   APOGEE_CONFIRM_N   = 5;      // ...for this many samples in a row
const unsigned long MIN_FLIGHT_MS    = 1500;   // no separation before this (from launch)
const unsigned long BACKUP_TIMER_MS  = 12000;  // forced separation (set from your sim!)

const int   SERVO_LOCKED_DEG   = 0;
const int   SERVO_RELEASE_DEG  = 90;

const unsigned long LOG_INTERVAL_MS = 20;     // 50 Hz logging
const int   LOG_MAX_SAMPLES    = 3000;        // 60 s at 50 Hz (~48 KB RAM)
const char* LOG_FILE           = "/flight.csv";

// ---------------- Hardware objects ----------------
// 0.42" OLED on the SuperMini: SSD1306 72x40, HW I2C (clock = 6, data = 5)
U8G2_SSD1306_72X40_ER_F_HW_I2C oled(U8G2_R0, U8X8_PIN_NONE, PIN_SCL, PIN_SDA);
Adafruit_MPU6050 mpu;
Adafruit_BME280  bme;

// ---------------- State ----------------
enum FlightState { PAD, BOOST, COAST, SEPARATED, SENSOR_ERROR };
FlightState state = PAD;

float groundPressureHPa = 1013.25;
float altitudeM = 0;        // current altitude above the pad
float maxAltitudeM = 0;
float accelG = 1.0;         // magnitude of total acceleration (g)
int   apogeeCount = 0;

unsigned long launchCandidateMs = 0;
unsigned long launchMs = 0;
unsigned long separationMs = 0;
unsigned long lastLogMs = 0;
unsigned long lastDisplayMs = 0;
String separationReason = "";

struct LogSample {
  uint32_t tMs;      // ms since launch
  float    altM;
  float    accelG;
  uint8_t  state;
};
LogSample logBuf[LOG_MAX_SAMPLES];
int logCount = 0;
bool fsReady = false;

// ---------------- Servo (LEDC, 50 Hz) ----------------
const int SERVO_RES_BITS = 14;
const int SERVO_CHANNEL  = 0;   // only used by esp32 core 2.x
void servoWriteDeg(int deg) {
  deg = constrain(deg, 0, 180);
  uint32_t pulseUs = 500 + (uint32_t)deg * 2000 / 180;         // 500-2500 us
  uint32_t duty = pulseUs * ((1UL << SERVO_RES_BITS) - 1) / 20000;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(PIN_SERVO, duty);      // core 3.x addresses LEDC by pin
#else
  ledcWrite(SERVO_CHANNEL, duty);  // core 2.x addresses LEDC by channel
#endif
}

// ---------------- Sensors ----------------
float readAccelG() {
  sensors_event_t a, g, t;
  mpu.getEvent(&a, &g, &t);
  float mag = sqrtf(a.acceleration.x * a.acceleration.x +
                    a.acceleration.y * a.acceleration.y +
                    a.acceleration.z * a.acceleration.z);
  return mag / 9.80665f;
}

float readAltitudeM() {
  return bme.readAltitude(groundPressureHPa);   // metres above the pad
}

void calibrateGround() {
  float sum = 0;
  const int n = 50;
  for (int i = 0; i < n; i++) {
    sum += bme.readPressure() / 100.0f;
    delay(20);
  }
  groundPressureHPa = sum / n;
}

// ---------------- Display ----------------
void drawScreen() {
  char line[16];
  oled.clearBuffer();
  oled.setFont(u8g2_font_5x8_tr);

  const char* label = "";
  float shown = altitudeM;
  switch (state) {
    case PAD:          label = "READY";           break;
    case BOOST:        label = "BOOST";           break;
    case COAST:        label = "COAST";           break;
    case SEPARATED:    label = "MAX ALT";  shown = maxAltitudeM; break;
    case SENSOR_ERROR: label = "SENSOR ERR";      break;
  }
  oled.drawStr(0, 8, label);

  if (state == SENSOR_ERROR) {
    oled.drawStr(0, 22, separationReason.c_str());
  } else {
    oled.setFont(u8g2_font_logisoso16_tn);
    snprintf(line, sizeof(line), "%.0f", shown);
    oled.drawStr(0, 30, line);
    oled.setFont(u8g2_font_5x8_tr);
    oled.drawStr(62, 30, "m");
  }

  oled.setFont(u8g2_font_5x8_tr);
  snprintf(line, sizeof(line), "%.1fg", accelG);
  oled.drawStr(0, 40, line);
  oled.sendBuffer();
}

// ---------------- Logging ----------------
void logSample(unsigned long now) {
  if (logCount >= LOG_MAX_SAMPLES) return;
  logBuf[logCount++] = { (uint32_t)(now - launchMs), altitudeM, accelG, (uint8_t)state };
}

void saveLog() {
  if (!fsReady) return;
  File f = LittleFS.open(LOG_FILE, "w");
  if (!f) return;
  f.printf("# ground_hPa=%.2f max_alt_m=%.1f separation=%s sep_t_ms=%lu\n",
           groundPressureHPa, maxAltitudeM, separationReason.c_str(),
           separationMs - launchMs);
  f.println("t_ms,alt_m,accel_g,state");
  for (int i = 0; i < logCount; i++) {
    f.printf("%lu,%.2f,%.2f,%u\n", (unsigned long)logBuf[i].tMs,
             logBuf[i].altM, logBuf[i].accelG, logBuf[i].state);
  }
  f.close();
}

void handleSerial() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'd') {
    File f = LittleFS.open(LOG_FILE, "r");
    if (!f) { Serial.println("No saved flight."); return; }
    while (f.available()) Serial.write(f.read());
    f.close();
  } else if (c == 'x') {
    LittleFS.remove(LOG_FILE);
    Serial.println("Saved flight erased.");
  }
}

// ---------------- Separation ----------------
void separate(const char* reason, unsigned long now) {
  servoWriteDeg(SERVO_RELEASE_DEG);
  separationMs = now;
  separationReason = reason;
  state = SEPARATED;
  logSample(now);           // final sample, then tracking stops
  saveLog();
  Serial.printf("SEPARATION (%s) at T+%lu ms, max alt %.1f m\n",
                reason, now - launchMs, maxAltitudeM);
}

// ---------------- Setup ----------------
void setup() {
  Serial.begin(115200);

  // Servo first, so the latch is held locked from power-up
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(PIN_SERVO, 50, SERVO_RES_BITS);
#else
  ledcSetup(SERVO_CHANNEL, 50, SERVO_RES_BITS);
  ledcAttachPin(PIN_SERVO, SERVO_CHANNEL);
#endif
  servoWriteDeg(SERVO_LOCKED_DEG);

  oled.begin();                     // also starts Wire on SDA 5 / SCL 6
  oled.setBusClock(400000);
  oled.clearBuffer();
  oled.setFont(u8g2_font_5x8_tr);
  oled.drawStr(0, 10, "BOOTING");
  oled.sendBuffer();

  fsReady = LittleFS.begin(true);   // format on first use

  bool mpuOk = mpu.begin(0x68, &Wire);
  bool bmeOk = bme.begin(0x76, &Wire) || bme.begin(0x77, &Wire);
  if (!mpuOk || !bmeOk) {
    state = SENSOR_ERROR;
    separationReason = !mpuOk ? "MPU6050" : "BME280";
    drawScreen();
    Serial.printf("Sensor error: %s not found\n", separationReason.c_str());
    return;
  }

  // MPU6050 defaults to +/-2 g, which saturates under thrust. Use +/-16 g.
  mpu.setAccelerometerRange(MPU6050_RANGE_16_G);
  mpu.setGyroRange(MPU6050_RANGE_2000_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_44_HZ);

  // BME280: fast, light filtering for flight
  bme.setSampling(Adafruit_BME280::MODE_NORMAL,
                  Adafruit_BME280::SAMPLING_X1,    // temperature
                  Adafruit_BME280::SAMPLING_X4,    // pressure
                  Adafruit_BME280::SAMPLING_NONE,  // humidity
                  Adafruit_BME280::FILTER_X2,
                  Adafruit_BME280::STANDBY_MS_0_5);

  oled.clearBuffer();
  oled.drawStr(0, 10, "CALIBRATING");
  oled.drawStr(0, 22, "keep still");
  oled.sendBuffer();
  delay(500);
  calibrateGround();

  Serial.printf("Ready. Ground pressure %.2f hPa\n", groundPressureHPa);
  Serial.println("Commands: d = dump last flight, x = erase");
}

// ---------------- Loop ----------------
void loop() {
  unsigned long now = millis();

  if (state == SENSOR_ERROR) { delay(200); return; }

  accelG = readAccelG();

  switch (state) {
    case PAD:
      handleSerial();
      altitudeM = readAltitudeM();      // live display only, not logged
      if (accelG > LAUNCH_G) {
        if (launchCandidateMs == 0) launchCandidateMs = now;
        if (now - launchCandidateMs >= LAUNCH_CONFIRM_MS) {
          launchMs = launchCandidateMs;  // T=0 is the first sample over 3 g
          maxAltitudeM = 0;
          logCount = 0;
          state = BOOST;
          Serial.println("LAUNCH");
        }
      } else {
        launchCandidateMs = 0;           // a bump, not a launch
      }
      break;

    case BOOST:
    case COAST: {
      altitudeM = readAltitudeM();
      if (altitudeM > maxAltitudeM) maxAltitudeM = altitudeM;
      unsigned long sinceLaunch = now - launchMs;

      if (state == BOOST && accelG < BURNOUT_G) {
        state = COAST;
        Serial.printf("BURNOUT at T+%lu ms\n", sinceLaunch);
        if (!SEPARATE_AT_APOGEE) { separate("burnout", now); break; }
      }

      if (now - lastLogMs >= LOG_INTERVAL_MS) {
        lastLogMs = now;
        logSample(now);

        // Apogee check on the logging tick so the sample rate is steady
        if (state == COAST && sinceLaunch >= MIN_FLIGHT_MS) {
          if (altitudeM < maxAltitudeM - APOGEE_DROP_M) apogeeCount++;
          else apogeeCount = 0;
          if (apogeeCount >= APOGEE_CONFIRM_N) { separate("apogee", now); break; }
        }
      }

      if (sinceLaunch >= BACKUP_TIMER_MS) separate("timer", now);
      break;
    }

    case SEPARATED:
      handleSerial();
      break;

    default:
      break;
  }

  if (now - lastDisplayMs >= 200) {   // 5 Hz display; I2C time stays off the sensors
    lastDisplayMs = now;
    drawScreen();
  }
}
