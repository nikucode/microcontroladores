// HandSense: candidato final local ESP32 clasico. LEDs de sensores, buzzer de resultado.
#include <Arduino.h>
#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "Esta variante requiere un ESP32 clasico; no usar en C3/C6/S3."
#endif
#include "demo_banco_logic.h"
#include <Preferences.h>

#include "calibration_logic.h"
#include "gesture_logic.h"

constexpr int FLEX_PIN = 34;
constexpr int CONTACT_PIN = 35;
constexpr int FLEX_LED_PIN = 25;
constexpr int CONTACT_LED_PIN = 26;
constexpr int BUZZER_PIN = 27;
bool buzzerEnabled = false; // Habilitar con a solo con etapa electrica verificada.
constexpr bool ACTIVE_BUZZER = true;

constexpr int ADC_MAX = kAdcMax;
constexpr int ENTER_THRESHOLD = 2048; // 50 % normalizado
constexpr int EXIT_THRESHOLD = 1024;  // 25 % normalizado
constexpr int CONTACT_ENTER = 1229, CONTACT_EXIT = 614; // 30/15 %
constexpr int FILTER_SAMPLES = 21;
constexpr int CALIBRATION_SAMPLES = 100;
constexpr int SATURATION_MARGIN = 4;
constexpr int SATURATION_SAMPLES = 25;
constexpr uint32_t SAMPLE_MS = 20;
constexpr uint32_t TELEMETRY_MS = 250;
constexpr uint32_t ATTEMPT_TIMEOUT_MS = 8000;
constexpr uint32_t BEEP_SHORT_MS = 120, BEEP_LONG_MS = 700;

Preferences preferences;
CalibrationSet calibration{{0, 0}, {0, 0}};
bool calibrationFromMemory = false;
bool calibrationBlocked = false;
int pendingRestFlex = -1;
int pendingRestContact = -1;
int pendingRestFlexMin = ADC_MAX;
int pendingRestFlexMax = 0;
int pendingRestContactMin = ADC_MAX;
int pendingRestContactMax = 0;

enum class CaptureKind { NONE, REST, PINCH };
struct CalibrationCapture {
  CaptureKind kind = CaptureKind::NONE;
  int count = 0;
  int flexSamples[CALIBRATION_SAMPLES] = {};
  int contactSamples[CALIBRATION_SAMPLES] = {};
  int flexMin = ADC_MAX;
  int flexMax = 0;
  int contactMin = ADC_MAX;
  int contactMax = 0;
};
CalibrationCapture capture;

GestureDetector detector(ENTER_THRESHOLD, EXIT_THRESHOLD, CONTACT_ENTER,
                         CONTACT_EXIT, ATTEMPT_TIMEOUT_MS);
FlexOnlyCounter flexOnlyCounter(ENTER_THRESHOLD, EXIT_THRESHOLD);

int flexBuffer[FILTER_SAMPLES] = {};
int contactBuffer[FILTER_SAMPLES] = {};
int bufferIndex = 0;
int filterCount = 0;
long flexSum = 0;
long contactSum = 0;
int flexSaturationCount = 0;
int contactSaturationCount = 0;
uint32_t lastSample = 0;
uint32_t lastTelemetry = 0;
uint32_t buzzerUntil = 0;
bool buzzerOn = false;

void resetSession() {
  detector = GestureDetector(ENTER_THRESHOLD, EXIT_THRESHOLD, CONTACT_ENTER,
                             CONTACT_EXIT, ATTEMPT_TIMEOUT_MS);
  flexOnlyCounter = FlexOnlyCounter(ENTER_THRESHOLD, EXIT_THRESHOLD);
  digitalWrite(FLEX_LED_PIN, LOW);
  digitalWrite(CONTACT_LED_PIN, LOW);
  if (buzzerEnabled && buzzerOn) {
    if (!ACTIVE_BUZZER) noTone(BUZZER_PIN);
    digitalWrite(BUZZER_PIN, LOW);
    buzzerOn = false;
  }
  flexSum = contactSum = 0;
  bufferIndex = 0;
  filterCount = 0;
  flexSaturationCount = contactSaturationCount = 0;
  for (int i = 0; i < FILTER_SAMPLES; ++i) {
    flexBuffer[i] = 0;
    contactBuffer[i] = 0;
  }
}

bool readCalibration(CalibrationSet &value) {
  if (!preferences.begin("hsfilter", true))
    return false;
  const bool complete =
      preferences.getUChar("version", 0) == 2 && preferences.isKey("fRest") &&
      preferences.isKey("fPinch") && preferences.isKey("cRest") &&
      preferences.isKey("cPinch") && preferences.isKey("checksum");
  if (complete) {
    value = {
        {preferences.getInt("fRest", -1), preferences.getInt("fPinch", -1)},
        {preferences.getInt("cRest", -1), preferences.getInt("cPinch", -1)}};
  }
  const uint32_t storedChecksum = preferences.getUInt("checksum", 0);
  preferences.end();
  return complete && calibrationValid(value) &&
         storedChecksum == calibrationChecksum(value);
}

void loadCalibration() {
  CalibrationSet stored;
  calibrationFromMemory = readCalibration(stored);
  if (calibrationFromMemory) {
    calibration = stored;
  } else {
    calibration = {{1329, 1170}, {0, 4095}};
    calibrationFromMemory = calibrationValid(calibration);
    calibrationBlocked = !calibrationFromMemory;
    Serial.println("CAL RESPALDO HISTORICO DEMO");
  }
}

bool saveCalibration(const CalibrationSet &candidate) {
  if (!calibrationValid(candidate) || !preferences.begin("hsfilter", false))
    return false;
  bool written = preferences.putUChar("version", 2) == sizeof(uint8_t);
  written =
      preferences.putInt("fRest", candidate.flex.rest) == sizeof(int32_t) &&
      written;
  written =
      preferences.putInt("fPinch", candidate.flex.pinch) == sizeof(int32_t) &&
      written;
  written =
      preferences.putInt("cRest", candidate.contact.rest) == sizeof(int32_t) &&
      written;
  written = preferences.putInt("cPinch", candidate.contact.pinch) ==
                sizeof(int32_t) &&
            written;
  written = preferences.putUInt("checksum", calibrationChecksum(candidate)) ==
                sizeof(uint32_t) &&
            written;
  preferences.end();
  CalibrationSet verified;
  if (!written || !readCalibration(verified) ||
      !calibrationEqual(verified, candidate))
    return false;
  calibration = verified;
  calibrationFromMemory = true;
  calibrationBlocked = false;
  return true;
}

void printCalibration() {
  Serial.printf("CAL %s flex[%d,%d] contacto[%d,%d]\n",
                calibrationBlocked ? "BLOQUEADA" :
                    (calibrationFromMemory ? "MEMORIA" : "PROVISIONAL"),
                calibration.flex.rest, calibration.flex.pinch,
                calibration.contact.rest, calibration.contact.pinch);
}

void beginCapture(CaptureKind kind) {
  calibrationBlocked = true;
  capture = CalibrationCapture{};
  capture.kind = kind;
  if (kind == CaptureKind::REST) pendingRestFlex = pendingRestContact = -1;
  resetSession();
  Serial.println(kind == CaptureKind::REST
                     ? "CAL: mantén reposo mientras se toman muestras."
                     : "CAL: mantén la pinza mientras se toman muestras.");
}

void startFeedback(bool complete, uint32_t now);
void handleSerialCommand(char command) {
  if (command == '\r' || command == '\n') return;
  if (capture.kind != CaptureKind::NONE && command != 'v' && command != 'd') { Serial.println("CAP EN CURSO: espera"); return; }
  if (command == 'u') {
    CalibrationSet stored;
    if (readCalibration(stored)) {
      calibration = stored; calibrationFromMemory = true; calibrationBlocked = false;
      pendingRestFlex = pendingRestContact = -1; resetSession(); printCalibration();
    } else Serial.println("CAL ERROR: no hay referencias validas en memoria");
    return;
  }
  if (command == 'a') { buzzerEnabled = true; Serial.println("BUZZER HABILITADO"); return; }
  if (command == 'd') { buzzerEnabled = false; digitalWrite(BUZZER_PIN, LOW); buzzerOn = false; Serial.println("BUZZER OFF"); return; }
  if (command == 't' || command == 'l') { startFeedback(command == 't', millis()); return; }
  if (command == 'r') {
    beginCapture(CaptureKind::REST);
  } else if (command == 'p') {
    if (pendingRestFlex < 0 || capture.kind != CaptureKind::NONE) {
      Serial.println("CAL ERROR: primero envia r.");
      return;
    }
    beginCapture(CaptureKind::PINCH);
  } else if (command == 'v') {
    printCalibration();
  } else if (command == 'b') {
    const bool opened = preferences.begin("hsfilter", false);
    const bool cleared = opened && preferences.clear();
    if (opened)
      preferences.end();
    calibration = {{0, 0}, {0, 0}};
    calibrationFromMemory = false;
    calibrationBlocked = true;
    pendingRestFlex = pendingRestContact = -1;
    capture = CalibrationCapture{};
    resetSession();
    Serial.println(cleared ? "Calibracion borrada."
                           : "CAL ERROR: no se pudo borrar NVS.");
  }
}

void updateCalibrationCapture(int rawFlex, int rawContact) {
  if (capture.kind == CaptureKind::NONE)
    return;
  capture.flexSamples[capture.count] = rawFlex;
  capture.contactSamples[capture.count] = rawContact;
  capture.flexMin = min(capture.flexMin, rawFlex);
  capture.flexMax = max(capture.flexMax, rawFlex);
  capture.contactMin = min(capture.contactMin, rawContact);
  capture.contactMax = max(capture.contactMax, rawContact);
  if (++capture.count < CALIBRATION_SAMPLES)
    return;

  // Mediana y percentiles 10/90: no dejar que un pico aislado defina la referencia.
  const DemoStats f = demoStats(capture.flexSamples, capture.count);
  const DemoStats c = demoStats(capture.contactSamples, capture.count);
  const int flexAverage = f.median;
  const int contactAverage = c.median;
  capture.flexMin = f.low; capture.flexMax = f.high;
  capture.contactMin = c.low; capture.contactMax = c.high;
  Serial.printf("CAP DEMO flex=%d [%d,%d] contacto=%d [%d,%d]\n", f.median, f.low, f.high, c.median, c.low, c.high);
  if (capture.kind == CaptureKind::REST) {
    pendingRestFlex = flexAverage;
    pendingRestContact = contactAverage;
    pendingRestFlexMin = capture.flexMin;
    pendingRestFlexMax = capture.flexMax;
    pendingRestContactMin = capture.contactMin;
    pendingRestContactMax = capture.contactMax;
    Serial.println("Reposo registrado. Haz una pinza y envia p.");
  } else {
    const CalibrationSet candidate{{pendingRestFlex, flexAverage},
                                   {pendingRestContact, contactAverage}};
    const bool stable = demoCalibrationValid(candidate,
        pendingRestFlexMin, pendingRestFlexMax, capture.flexMin, capture.flexMax,
        pendingRestContactMin, pendingRestContactMax, capture.contactMin, capture.contactMax);
    Serial.printf("CAL SPAN flex=%d contacto=%d\n", absoluteSpan(candidate.flex), absoluteSpan(candidate.contact));
    if (!stable) {
      Serial.println("CAL ERROR: referencias inestables o rango insuficiente; "
                     "no se guardó. Evaluación bloqueada; repetir r y p.");
    } else if (!saveCalibration(candidate)) {
      Serial.println("CAL ERROR: NVS no confirmó la escritura; no se activó.");
    } else {
      resetSession();
      printCalibration();
    }
    pendingRestFlex = pendingRestContact = -1;
  }
  capture = CalibrationCapture{};
}

void startFeedback(bool complete, uint32_t now) {
  Serial.printf("FEEDBACK %s %lu ms buzzer=%s\n", complete ? "CORTO" : "LARGO", (unsigned long)(complete ? BEEP_SHORT_MS : BEEP_LONG_MS), buzzerEnabled ? "ON" : "OFF");
  if (!buzzerEnabled)
    return;
  if (ACTIVE_BUZZER)
    digitalWrite(BUZZER_PIN, HIGH);
  else
    tone(BUZZER_PIN, complete ? 2000 : 400);
  buzzerOn = true;
  buzzerUntil = now + (complete ? BEEP_SHORT_MS : BEEP_LONG_MS);
}

void updateFeedback(uint32_t now) {
  if (buzzerOn && (int32_t)(buzzerUntil - now) <= 0) {
    if (ACTIVE_BUZZER)
      digitalWrite(BUZZER_PIN, LOW);
    else
      noTone(BUZZER_PIN);
    buzzerOn = false;
  }
}

void setup() {
  pinMode(FLEX_LED_PIN, OUTPUT);
  pinMode(CONTACT_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(FLEX_LED_PIN, LOW);
  digitalWrite(CONTACT_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(FLEX_PIN, ADC_11db);
  analogSetPinAttenuation(CONTACT_PIN, ADC_11db);
  loadCalibration();
  // Demo local: BLE no iniciado.
  Serial.println("HandSense DEMO47 LOCAL: LED flex/contacto, buzzer OFF hasta a");
  Serial.println("Comandos: r=reposo p=pinza v=ver u=recuperar b=borrar a=habilitar buzzer d=deshabilitar t=corto l=largo");
  Serial.println("FSR: 0/4095 pueden ser reposo/contacto o falla de cableado. No mide fuerza.");
  printCalibration();
}

void loop() {
  while (Serial.available())
    handleSerialCommand(Serial.read());
  const uint32_t now = millis();
  updateFeedback(now);

  if (now - lastSample < SAMPLE_MS)
    return;
  lastSample = now;

  int fRaw[5], cRaw[5];
  for (int i = 0; i < 5; ++i) {
    fRaw[i] = analogRead(FLEX_PIN);
    cRaw[i] = analogRead(CONTACT_PIN);
  }
  const int rawFlex = demoStats(fRaw, 5).median;
  const int rawContact = demoStats(cRaw, 5).median;
  // Filtrar en ADC crudo antes de calibrar o normalizar.
  flexBuffer[bufferIndex] = rawFlex;
  contactBuffer[bufferIndex] = rawContact;
  bufferIndex = (bufferIndex + 1) % FILTER_SAMPLES;
  if (filterCount < FILTER_SAMPLES) ++filterCount;
  if (filterCount < FILTER_SAMPLES) return;
  int fWindow[FILTER_SAMPLES], cWindow[FILTER_SAMPLES];
  for (int i=0; i<FILTER_SAMPLES; ++i) {
    fWindow[i]=flexBuffer[i]; cWindow[i]=contactBuffer[i];
  }
  const int filteredFlex=demoStats(fWindow,FILTER_SAMPLES).median;
  const int filteredContact=demoStats(cWindow,FILTER_SAMPLES).median;
  if (capture.kind != CaptureKind::NONE) {
    if (filteredFlex <= 4 || filteredFlex >= 4091) {
      capture = CalibrationCapture{}; pendingRestFlex = pendingRestContact = -1;
      Serial.println("CAL ERROR: extremo flexivo durante captura; revisar conexion."); return;
    }
    updateCalibrationCapture(filteredFlex, filteredContact);
    return;
  }
  const int flex = calibrationFromMemory ? normalizeReading(filteredFlex,calibration.flex) : filteredFlex;
  const int contact = calibrationFromMemory ? normalizeReading(filteredContact,calibration.contact) : filteredContact;

  const bool flexAtRail = railSuspicious(rawFlex, calibration.flex, false, SATURATION_MARGIN);
  const bool contactAtRail = demoContactSuspicious(rawContact, calibration.contact,
                                           calibrationFromMemory);
  flexSaturationCount =
      flexAtRail ? min(flexSaturationCount + 1, SATURATION_SAMPLES) : 0;
  contactSaturationCount =
      contactAtRail ? min(contactSaturationCount + 1, SATURATION_SAMPLES) : 0;
  const bool signalSuspicious = flexSaturationCount >= SATURATION_SAMPLES ||
                                contactSaturationCount >= SATURATION_SAMPLES;

  if (!calibrationFromMemory || calibrationBlocked || capture.kind != CaptureKind::NONE ||
      pendingRestFlex >= 0 || signalSuspicious || railSuspicious(filteredFlex, calibration.flex, false, SATURATION_MARGIN) || contactAtRail ||
      filterCount < FILTER_SAMPLES) {
    digitalWrite(FLEX_LED_PIN, LOW);
    digitalWrite(CONTACT_LED_PIN, LOW);
    detector.invalidateAttempt();
    flexOnlyCounter.invalidateAttempt();
    if (uint32_t(now - lastTelemetry) >= TELEMETRY_MS) {
      lastTelemetry = now;

      Serial.printf(
          "SENAL NO EVALUABLE raw_flex=%d (%lu mV) raw_contacto=%d (%lu mV) "
          "estado=%s\n",
          rawFlex, static_cast<unsigned long>(analogReadMilliVolts(FLEX_PIN)),
          rawContact,
          static_cast<unsigned long>(analogReadMilliVolts(CONTACT_PIN)),
          signalSuspicious ? "EXTREMO_SOSTENIDO" :
          ((flexAtRail || contactAtRail) ? "EXTREMO_ADC" : "CALIBRACION_O_FILTRO_PENDIENTE"));
    }
    return;
  }

  flexOnlyCounter.update(flex);
  const GestureResult result = detector.update(flex, contact, now);

  digitalWrite(FLEX_LED_PIN, result.flexActive ? HIGH : LOW);
  digitalWrite(CONTACT_LED_PIN, result.contactActive ? HIGH : LOW);
  if (result.event != GestureEvent::NINGUNO) {
    startFeedback(result.event == GestureEvent::COMPLETA, now);

  }
  if (uint32_t(now - lastTelemetry) >= TELEMETRY_MS) {
    lastTelemetry = now;

    Serial.printf(
        "ADC raw/mV flex=%d/%lu contacto=%d/%lu\n", rawFlex,
        static_cast<unsigned long>(analogReadMilliVolts(FLEX_PIN)), rawContact,
        static_cast<unsigned long>(analogReadMilliVolts(CONTACT_PIN)));
  }
  if (result.event != GestureEvent::NINGUNO ||
      now - lastTelemetry < SAMPLE_MS) {
    Serial.printf(
        "F=%d C=%d estado=%s evento=%s fusion=%lu flex_solo=%lu inc=%lu LED_F=%d LED_C=%d\n",
        flex, contact, stateName(result.state), eventName(result.event),
        static_cast<unsigned long>(result.repetitions),
        static_cast<unsigned long>(flexOnlyCounter.count()),
        static_cast<unsigned long>(result.incomplete), result.flexActive, result.contactActive);
  }
}
