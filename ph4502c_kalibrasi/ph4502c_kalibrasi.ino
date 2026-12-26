/*
  Kalibrasi dan Pembacaan Sensor pH-4502C
  Dibuat oleh : Mohamad Zulfa Zakariya
  Board       : Arduino Uno

  Fitur:
  - Kalibrasi 2 atau 3 titik lewat Serial Monitor, tanpa upload ulang
  - Hasil kalibrasi tersimpan di EEPROM
  - Filter median + moving average
  - Kompensasi suhu untuk sensitivitas elektroda
  - Pemeriksaan sensitivitas dan batas tegangan
  - Data berformat CSV

  Koneksi: VCC -> 5V, kedua GND -> GND, PO -> A0
  Serial Monitor: 9600 baud, akhiran baris "Newline"
  Ketik BANTUAN untuk melihat perintah.

  EEPROM adalah library bawaan Arduino, tidak perlu dipasang.
*/

#include <EEPROM.h>

// SESUAIKAN DENGAN ALATMU
const int PH_PIN = A0;
const float ADC_REF_VOLT = 5.00; // tegangan pin 5V hasil pengukuran

// Nilai pH pada label buffer
const float BUFFER_PH_4 = 4.00;
const float BUFFER_PH_7 = 7.00;
const float BUFFER_PH_10 = 10.00;

// Penguatan modul. Hanya untuk menilai kondisi probe, bukan menghitung pH.
const float MODULE_GAIN = 3.0;

// PENGATURAN
const int READS_PER_SAMPLE = 10; // 10 x 2 ms = satu gelombang 50 Hz
const unsigned long READ_INTERVAL_MS = 2;
const int MEDIAN_SIZE = 5; // membuang lonjakan sesaat
const int WINDOW_SIZE = 20; // moving average sekitar 2 detik
const int HISTORY_SIZE = 30; // pengamatan stabil 30 detik
const float STABLE_RANGE_VOLT = 0.010;
const unsigned long PRINT_INTERVAL_MS = 1000;

const float MIN_CAL_DIFF_VOLT = 0.10; // selisih minimum antarbuffer
const float MAX_CAL_TEMP_DIFF = 2.0; // beda suhu maksimum antarbuffer
const float VOLT_LOW_LIMIT = 0.10;
const float VOLT_HIGH_LIMIT = 4.90;
const float NERNST_MV_25C = 59.16;
const float SLOPE_MIN_PERCENT = 85.0;
const float SLOPE_MAX_PERCENT = 105.0;

// DATA KALIBRASI
const unsigned int CAL_MAGIC = 0x5048;
const int CAL_ADDRESS = 0;

struct Calibration {
  unsigned int magic;
  float volt7;
  float volt4;
  float volt10;
  float tempC;
  byte has7;
  byte has4;
  byte has10;
  byte checksum;
};

Calibration active; // dipakai untuk menghitung pH
Calibration draft; // kalibrasi yang sedang dikerjakan

// VARIABEL
unsigned int readTotal = 0;
int readCount = 0;
unsigned long lastRead = 0;

unsigned int medianBuffer[MEDIAN_SIZE];
int medianCount = 0;

unsigned int window[WINDOW_SIZE];
unsigned long windowTotal = 0;
int windowIndex = 0;
int windowCount = 0;

float history[HISTORY_SIZE];
int historyIndex = 0;
int historyCount = 0;

float liquidTempC = 25.0;
float currentVolt = 0.0;
unsigned long lastPrint = 0;

char command[16];
byte commandLength = 0;

// PEMBACAAN DAN FILTER
void addToWindow(unsigned int value) {
  if (windowCount == WINDOW_SIZE) {
    windowTotal -= window[windowIndex];
  } else {
    windowCount++;
  }
  window[windowIndex] = value;
  windowTotal += value;
  windowIndex = (windowIndex + 1) % WINDOW_SIZE;
}

// Menyisipkan nilai secara berurutan, lalu mengambil nilai tengah
void addToMedian(unsigned int value) {
  int i = medianCount;
  while (i > 0 && medianBuffer[i - 1] > value) {
    medianBuffer[i] = medianBuffer[i - 1];
    i--;
  }
  medianBuffer[i] = value;
  medianCount++;

  if (medianCount == MEDIAN_SIZE) {
    addToWindow(medianBuffer[MEDIAN_SIZE / 2]);
    medianCount = 0;
  }
}

void readSensor(unsigned long now) {
  if (now - lastRead < READ_INTERVAL_MS) return;
  lastRead = now;

  readTotal += analogRead(PH_PIN);
  readCount++;
  if (readCount == READS_PER_SAMPLE) {
    addToMedian(readTotal);
    readTotal = 0;
    readCount = 0;
  }
}

float averageVoltage() {
  float adc = (float)windowTotal / ((float)windowCount * READS_PER_SAMPLE);
  return adc * ADC_REF_VOLT / 1023.0;
}

void addHistory(float volt) {
  history[historyIndex] = volt;
  historyIndex = (historyIndex + 1) % HISTORY_SIZE;
  if (historyCount < HISTORY_SIZE) historyCount++;
}

bool isStable() {
  if (historyCount < HISTORY_SIZE) return false;
  float lowest = history[0];
  float highest = history[0];
  for (int i = 1; i < HISTORY_SIZE; i++) {
    if (history[i] < lowest) lowest = history[i];
    if (history[i] > highest) highest = history[i];
  }
  return (highest - lowest) <= STABLE_RANGE_VOLT;
}

bool voltageInRange(float volt) {
  return volt >= VOLT_LOW_LIMIT && volt <= VOLT_HIGH_LIMIT;
}

// PERHITUNGAN pH
bool isCalibrated() {
  return active.has7 && (active.has4 || active.has10);
}

// Perubahan tegangan per satuan pH pada suhu kalibrasi
float slopeAcid() {
  return (active.volt4 - active.volt7) / (BUFFER_PH_4 - BUFFER_PH_7);
}

float slopeBase() {
  return (active.volt10 - active.volt7) / (BUFFER_PH_10 - BUFFER_PH_7);
}

float voltageToPH(float volt) {
  float difference = volt - active.volt7;
  float slope;

  if (active.has4 && active.has10) {
    // Pilih sisi asam atau basa sesuai arah tegangan dari titik pH 7
    bool acidSide = (difference > 0) == (active.volt4 > active.volt7);
    slope = acidSide ? slopeAcid() : slopeBase();
  } else {
    slope = active.has4 ? slopeAcid() : slopeBase();
  }

  // Sensitivitas elektroda sebanding dengan suhu mutlak (Kelvin)
  float tempFactor = (liquidTempC + 273.15) / (active.tempC + 273.15);
  return BUFFER_PH_7 + difference / (slope * tempFactor);
}

float slopePercent(float slope) {
  float idealMv = NERNST_MV_25C * MODULE_GAIN * (active.tempC + 273.15) / 298.15;
  return fabs(slope) * 1000.0 / idealMv * 100.0;
}

// EEPROM
byte draftChecksum() {
  return checksumOf((const byte *)&draft);
}

byte checksumOf(const byte *data) {
  byte sum = 0x5A;
  for (unsigned int i = 0; i < offsetof(Calibration, checksum); i++) {
    sum = (sum << 1 | sum >> 7) ^ data[i];
  }
  return sum;
}

void clearCalibration() {
  memset(&active, 0, sizeof(active));
  memset(&draft, 0, sizeof(draft));
}

void loadCalibration() {
  EEPROM.get(CAL_ADDRESS, draft);
  if (draft.magic == CAL_MAGIC && draft.checksum == draftChecksum()) {
    active = draft;
  } else {
    clearCalibration();
  }
}

void saveCalibration() {
  draft.magic = CAL_MAGIC;
  draft.checksum = draftChecksum();
  EEPROM.put(CAL_ADDRESS, draft);
  active = draft;
}

// PESAN
void printSlope(const __FlashStringHelper *label, float slope) {
  float percent = slopePercent(slope);
  Serial.print(label);
  Serial.print(fabs(slope) * 1000.0, 1);
  Serial.print(F(" mV/pH ("));
  Serial.print(percent, 0);
  Serial.print(F("%)"));
  if (percent < SLOPE_MIN_PERCENT || percent > SLOPE_MAX_PERCENT) {
    Serial.print(F(" - periksa probe, buffer, dan nilai MODULE_GAIN"));
  }
  Serial.println();
}

void printInfo() {
  Serial.print(F("# Suhu cairan: "));
  Serial.print(liquidTempC, 1);
  Serial.println(F(" C"));

  if (!isCalibrated()) {
    Serial.println(F("# Belum dikalibrasi. Mulai dengan CAL7."));
    return;
  }
  Serial.print(F("# Suhu kalibrasi: "));
  Serial.print(active.tempC, 1);
  Serial.println(F(" C"));
  Serial.print(F("# Tegangan pH 7: "));
  Serial.println(active.volt7, 3);
  if (active.has4) {
    Serial.print(F("# Tegangan pH 4: "));
    Serial.println(active.volt4, 3);
    printSlope(F("# Sensitivitas sisi asam: "), slopeAcid());
  }
  if (active.has10) {
    Serial.print(F("# Tegangan pH 10: "));
    Serial.println(active.volt10, 3);
    printSlope(F("# Sensitivitas sisi basa: "), slopeBase());
  }
}

void printHelp() {
  Serial.println(F("# CAL7      simpan titik pH 7 dan mulai kalibrasi baru"));
  Serial.println(F("# CAL4      simpan titik pH 4"));
  Serial.println(F("# CAL10     simpan titik pH 10"));
  Serial.println(F("# SUHU 28.5 atur suhu cairan dalam Celsius"));
  Serial.println(F("# INFO      tampilkan data kalibrasi"));
  Serial.println(F("# HAPUS     hapus kalibrasi dari EEPROM"));
  Serial.println(F("# BANTUAN   tampilkan daftar ini"));
}

// KALIBRASI
bool readyToCalibrate() {
  if (!isStable()) {
    Serial.println(F("# DITOLAK: pembacaan belum stabil, tunggu lalu ulangi."));
    return false;
  }
  if (!voltageInRange(currentVolt)) {
    Serial.println(F("# DITOLAK: tegangan di luar batas, periksa offset dan kabel."));
    return false;
  }
  return true;
}

void calibratePH7() {
  if (!readyToCalibrate()) return;
  memset(&draft, 0, sizeof(draft));
  draft.volt7 = currentVolt;
  draft.tempC = liquidTempC;
  draft.has7 = 1;
  Serial.print(F("# pH 7 dicatat: "));
  Serial.print(currentVolt, 3);
  Serial.println(F(" V. Bilas probe, lalu lanjutkan dengan CAL4 atau CAL10."));
}

void calibrateSecondPoint(bool acid) {
  if (!draft.has7) {
    Serial.println(F("# DITOLAK: lakukan CAL7 dulu."));
    return;
  }
  if (!readyToCalibrate()) return;
  if (fabs(liquidTempC - draft.tempC) > MAX_CAL_TEMP_DIFF) {
    Serial.println(F("# DITOLAK: samakan suhu semua buffer, lalu ulangi dari CAL7."));
    return;
  }

  float difference = currentVolt - draft.volt7;
  if (fabs(difference) < MIN_CAL_DIFF_VOLT) {
    Serial.println(F("# DITOLAK: tegangan terlalu dekat dengan pH 7. Periksa buffer dan probe."));
    return;
  }

  // pH 4 dan pH 10 harus berada di sisi tegangan yang berlawanan
  bool hasOther = acid ? draft.has10 : draft.has4;
  float otherDifference = (acid ? draft.volt10 : draft.volt4) - draft.volt7;
  if (hasOther && (difference > 0) == (otherDifference > 0)) {
    Serial.println(F("# DITOLAK: arah tegangan pH 4 dan pH 10 sama. Buffer mungkin tertukar."));
    return;
  }

  if (acid) {
    draft.volt4 = currentVolt;
    draft.has4 = 1;
  } else {
    draft.volt10 = currentVolt;
    draft.has10 = 1;
  }
  saveCalibration();
  Serial.println(F("# Kalibrasi tersimpan di EEPROM."));
  printInfo();
}

void setTemperature(const char *text) {
  float value = atof(text);
  if (value <= 0.0 || value > 60.0) {
    Serial.println(F("# DITOLAK: isi suhu di atas 0 sampai 60. Contoh: SUHU 28.5"));
    return;
  }
  liquidTempC = value;
  Serial.print(F("# Suhu cairan: "));
  Serial.print(liquidTempC, 1);
  Serial.println(F(" C"));
}

// PERINTAH SERIAL
void runCommand() {
  if (strcmp(command, "CAL7") == 0) {
    calibratePH7();
  } else if (strcmp(command, "CAL4") == 0) {
    calibrateSecondPoint(true);
  } else if (strcmp(command, "CAL10") == 0) {
    calibrateSecondPoint(false);
  } else if (strncmp(command, "SUHU ", 5) == 0) {
    setTemperature(command + 5);
  } else if (strcmp(command, "INFO") == 0) {
    printInfo();
  } else if (strcmp(command, "HAPUS") == 0) {
    clearCalibration();
    EEPROM.put(CAL_ADDRESS, draft);
    Serial.println(F("# Kalibrasi dihapus."));
  } else if (strcmp(command, "BANTUAN") == 0) {
    printHelp();
  } else {
    Serial.println(F("# Perintah tidak dikenal. Ketik BANTUAN."));
  }
}

void readCommand() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (commandLength > 0) {
        command[commandLength] = '\0';
        runCommand();
        commandLength = 0;
      }
    } else if (commandLength < sizeof(command) - 1) {
      command[commandLength++] = toupper(c);
    }
  }
}

// PROGRAM UTAMA
void printData(unsigned long now, float volt) {
  bool inRange = voltageInRange(volt);

  Serial.print(now / 1000);
  Serial.print(',');
  Serial.print(volt, 3);
  Serial.print(',');
  Serial.print(liquidTempC, 1);
  Serial.print(',');
  if (isCalibrated() && inRange) Serial.print(voltageToPH(volt), 2);
  Serial.print(',');
  if (!inRange) {
    Serial.println(F("CEK_SENSOR"));
  } else if (isStable()) {
    Serial.println(F("STABIL"));
  } else {
    Serial.println(F("TUNGGU"));
  }
}

void setup() {
  Serial.begin(9600);
  loadCalibration();
  Serial.println(F("# Sensor pH-4502C"));
  printInfo();
  printHelp();
  Serial.println(F("detik,tegangan_V,suhu_C,pH,status"));
}

void loop() {
  unsigned long now = millis();
  readSensor(now);
  readCommand();

  if (windowCount < WINDOW_SIZE) return;
  if (now - lastPrint < PRINT_INTERVAL_MS) return;
  lastPrint = now;

  currentVolt = averageVoltage();
  addHistory(currentVolt);
  printData(now, currentVolt);
}
