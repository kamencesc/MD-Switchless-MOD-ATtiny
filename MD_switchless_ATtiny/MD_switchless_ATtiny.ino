// Switchless MOD clàssic per a Mega Drive (ATtiny25 / ATtiny45 / ATtiny85)
//
//                 __  __
// RST      5/A0 -| 1  8 |- VCC
// BTN      3/A3 -| 2  7 |- 2/A1    LANGUAGE (country)
// HERZ     4/A2 -| 3  6 |- 1       LED1
//           GND -|_4__5_|- 0       LED2
//
// Taula de regions (connexió directa a JP1-JP4 sense inversors):
//   1 = EU    : Language HIGH (ENG), Herz LOW  (50Hz) -> LED1
//   2 = USA   : Language HIGH (ENG), Herz HIGH (60Hz) -> LED1 + LED2
//   3 = JAPAN : Language LOW  (JAP), Herz HIGH (60Hz) -> LED2

#include <EEPROM.h>

// ====================================================================
// CONFIGURACIÓ D'USUARI
// ====================================================================
// Tipus de LED bicolor de 3 potes:
//   0 = Càtode comú (pota comuna a GND; el LED s'encén amb HIGH)
//   1 = Ànode comú  (pota comuna a VCC; el LED s'encén amb LOW)
#define LED_COMMON_ANODE 0

// ====================================================================
// PINS I CONSTANTS
// ====================================================================
const uint8_t PIN_BTN     = 3; // Polsador de reset a GND (usa INPUT_PULLUP)
const uint8_t PIN_RST     = 5; // Sortida open-drain a la consola (requereix RSTDISBL)
const uint8_t PIN_LED1    = 1;
const uint8_t PIN_LED2    = 0;
const uint8_t PIN_COUNTRY = 2; // JP1/JP2 (HIGH = Anglès, LOW = Japonès)
const uint8_t PIN_HERZ    = 4; // JP3/JP4 (HIGH = 60Hz, LOW = 50Hz)

const uint8_t LED_ON  = LED_COMMON_ANODE ? LOW  : HIGH;
const uint8_t LED_OFF = LED_COMMON_ANODE ? HIGH : LOW;

// Temps en mil·lisegons
const uint16_t HOLD_THRESHOLD_MS = 600;  // Temps per entrar en selecció de regió
const uint16_t CYCLE_INTERVAL_MS = 1000; // Temps entre cada color en mantenir premut
const uint16_t RESET_PULSE_MS    = 200;  // Durada del pols de reset a GND
const uint8_t  DEBOUNCE_MS       = 30;

const uint8_t EEPROM_ADDR = 0;

// Regió activa (1 = EU, 2 = USA, 3 = JAPAN)
uint8_t region = 1;

// ====================================================================
// FUNCIONS AUXILIARS
// ====================================================================
void setLed(bool on1, bool on2) {
  digitalWrite(PIN_LED1, on1 ? LED_ON : LED_OFF);
  digitalWrite(PIN_LED2, on2 ? LED_ON : LED_OFF);
}

void setRegionLed(uint8_t reg) {
  switch (reg) {
    case 1: setLed(true,  false); break; // EU
    case 2: setLed(true,  true);  break; // USA
    case 3: setLed(false, true);  break; // JAPAN
  }
}

uint8_t nextRegion(uint8_t reg) {
  return (reg >= 3) ? 1 : (reg + 1);
}

void releaseReset() {
  pinMode(PIN_RST, INPUT);       // Alta impedància (no interfereix amb la consola)
  digitalWrite(PIN_RST, LOW);    // Pull-up intern desactivat
}

void triggerReset() {
  digitalWrite(PIN_RST, LOW);
  pinMode(PIN_RST, OUTPUT);      // Estira la línia de reset a GND
  delay(RESET_PULSE_MS);
  releaseReset();                // Allibera la línia
}

void applyRegion(uint8_t reg, bool saveEeprom) {
  switch (reg) {
    case 1: // EU (50Hz, Anglès)
      digitalWrite(PIN_COUNTRY, HIGH);
      digitalWrite(PIN_HERZ, LOW);
      break;

    case 2: // USA (60Hz, Anglès)
      digitalWrite(PIN_COUNTRY, HIGH);
      digitalWrite(PIN_HERZ, HIGH);
      break;

    case 3: // JAPAN (60Hz, Japonès)
      digitalWrite(PIN_COUNTRY, LOW);
      digitalWrite(PIN_HERZ, HIGH);
      break;
  }

  setRegionLed(reg);

  if (saveEeprom && EEPROM.read(EEPROM_ADDR) != reg) {
    EEPROM.write(EEPROM_ADDR, reg);
  }
}

// ====================================================================
// SETUP I LOOP
// ====================================================================
void setup() {
  // Alliberar reset immediatament en arrencar
  releaseReset();

  // Inicialitzar LEDs apagats abans de posar-los en OUTPUT (evita flaix en ànode comú)
  digitalWrite(PIN_LED1, LED_OFF);
  digitalWrite(PIN_LED2, LED_OFF);
  pinMode(PIN_LED1, OUTPUT);
  pinMode(PIN_LED2, OUTPUT);

  pinMode(PIN_BTN, INPUT_PULLUP);
  pinMode(PIN_COUNTRY, OUTPUT);
  pinMode(PIN_HERZ, OUTPUT);

  // Recuperar l'última regió guardada a l'EEPROM
  uint8_t saved = EEPROM.read(EEPROM_ADDR);
  if (saved >= 1 && saved <= 3) {
    region = saved;
  } else {
    region = 1;
    EEPROM.write(EEPROM_ADDR, region);
  }

  applyRegion(region, false);
}

void loop() {
  if (digitalRead(PIN_BTN) == LOW) {
    delay(DEBOUNCE_MS);

    if (digitalRead(PIN_BTN) == LOW) {
      uint16_t heldMs       = DEBOUNCE_MS;
      uint16_t cycleMs      = 0;
      bool selectingRegion  = false;
      uint8_t previewRegion = region;

      while (digitalRead(PIN_BTN) == LOW) {
        delay(20);

        if (!selectingRegion) {
          heldMs += 20;
          if (heldMs >= HOLD_THRESHOLD_MS) {
            selectingRegion = true;
            cycleMs = 0;
            previewRegion = nextRegion(previewRegion);
            setRegionLed(previewRegion);
          }
        } else {
          cycleMs += 20;
          if (cycleMs >= CYCLE_INTERVAL_MS) {
            cycleMs = 0;
            previewRegion = nextRegion(previewRegion);
            setRegionLed(previewRegion);
          }
        }
      }

      if (selectingRegion) {
        // Aplica la regió escollida en deixar anar el botó
        region = previewRegion;
        applyRegion(region, true);
      } else {
        // Pulsació curta: reset normal de la consola
        setLed(false, false);
        triggerReset();
        setRegionLed(region);
      }

      delay(50); // Antirebots en alliberar el botó
    }
  }
}
