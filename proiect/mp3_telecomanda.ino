// ==================================================
//   MP3 PLAYER cu Arduino + TELECOMANDA + BROWSER
// ==================================================
//  Placa:   Arduino UNO + VS1053 MP3 Shield (HW-281)
//  Senzor:  KY-022 (senzor de telecomanda)
//           S      -> pinul 3
//           mijloc -> 5V
//           "-"    -> GND
//
//  Biblioteci de instalat (Sketch > Include Library > Manage Libraries):
//    1. "Adafruit VS1053"
//    2. "IRremote"   (autor: Armin Joachimsmeyer)
//
//  Melodiile: pe cardul microSD, cu nume scurte!
//  Exemplu: melodie1.mp3, rock.mp3, manele2.mp3 (maxim 8 litere + .mp3)
// ==================================================

#include <SPI.h>
#include <SD.h>
#include <Adafruit_VS1053.h>
#include <IRremote.hpp>

// ---- Pinii shield-ului MP3 (sunt scrisi pe placa rosie) ----
#define PIN_RESET  8   // X_RESET
#define PIN_CS     6   // X_CS
#define PIN_DCS    7   // X_DCS
#define PIN_DREQ   2   // DREQ
#define PIN_CARD   9   // CS (cardul SD)

// ---- Pinul senzorului de telecomanda ----
#define PIN_IR     3

// ---- Codurile tastelor de pe telecomanda ----
// Fiecare telecomanda are alte coduri!
// Apasa o tasta si uita-te in browser (sau in Serial Monitor) la "COD:".
// Apoi scrie aici codul pe care l-ai vazut.
#define TASTA_1  0x0C   // tasta 1 = melodia urmatoare
#define TASTA_2  0x18   // tasta 2 = pauza / porneste
#define TASTA_3  0x5E   // tasta 3 = melodia de dinainte

// Playerul MP3
Adafruit_VS1053_FilePlayer player(PIN_RESET, PIN_CS, PIN_DCS, PIN_DREQ, PIN_CARD);

// Lista cu melodii: maxim 20 de melodii, fiecare nume are maxim 12 caractere
char melodii[20][13];
int numarMelodii = 0;     // cate melodii am gasit pe card
int melodiaCurenta = 0;   // ce melodie canta acum


// --------------------------------------------------
// Citeste de pe card toate fisierele .MP3
// --------------------------------------------------
void citesteMelodiile() {
  File folder = SD.open("/");
  while (true) {
    File fisier = folder.openNextFile();
    if (!fisier) break;                    // nu mai sunt fisiere -> ne oprim

    String nume = fisier.name();
    nume.toUpperCase();

    // pastram doar fisierele .MP3 (cele care incep cu _ sunt fisiere ascunse)
    if (nume.endsWith(".MP3") && nume[0] != '_' && numarMelodii < 20) {
      nume.toCharArray(melodii[numarMelodii], 13);
      numarMelodii++;
    }
    fisier.close();
  }
  folder.close();
}


// --------------------------------------------------
// Trimite lista de melodii catre browser
// --------------------------------------------------
void trimiteLista() {
  for (int i = 0; i < numarMelodii; i++) {
    Serial.print("MELODIE:");
    Serial.println(melodii[i]);
  }
  Serial.println("GATA");
}


// --------------------------------------------------
// Canta melodia cu numarul dat
// --------------------------------------------------
void canta(int numar) {
  if (numarMelodii == 0) return;                 // nu avem melodii

  if (numar >= numarMelodii) numar = 0;          // dupa ultima -> prima
  if (numar < 0) numar = numarMelodii - 1;       // inainte de prima -> ultima

  melodiaCurenta = numar;
  player.stopPlaying();                          // oprim ce canta
  player.startPlayingFile(melodii[numar]);       // pornim melodia noua

  Serial.print("CANTA:");                        // anuntam browserul
  Serial.println(numar);
}


// --------------------------------------------------
// Pauza / porneste din nou
// --------------------------------------------------
void pauza() {
  if (player.paused()) {
    player.pausePlaying(false);   // era pe pauza -> porneste
    Serial.println("PORNIT");
  } else {
    player.pausePlaying(true);    // canta -> pune pauza
    Serial.println("PAUZA");
  }
}


// ==================================================
//   SETUP - se executa o singura data, la pornire
// ==================================================
void setup() {
  Serial.begin(9600);

  if (!player.begin()) {
    Serial.println("EROARE: nu gasesc shield-ul MP3");
    while (true);                 // ne oprim aici
  }
  if (!SD.begin(PIN_CARD)) {
    Serial.println("EROARE: nu gasesc cardul SD");
    while (true);
  }

  player.setVolume(20, 20);       // volum: 0 = cel mai tare, 100 = foarte incet
  player.useInterrupt(VS1053_FILEPLAYER_PIN_INT);   // muzica merge "singura"

  IrReceiver.begin(PIN_IR, DISABLE_LED_FEEDBACK);   // pornim senzorul IR

  citesteMelodiile();
  trimiteLista();
  canta(0);                       // pornim prima melodie
}


// ==================================================
//   LOOP - se repeta la nesfarsit
// ==================================================
void loop() {

  // ---- 1. A apasat cineva o tasta pe telecomanda? ----
  if (IrReceiver.decode()) {
    int cod = IrReceiver.decodedIRData.command;
    bool tinutApasat = IrReceiver.decodedIRData.flags & IRDATA_FLAGS_IS_REPEAT;

    if (!tinutApasat) {                     // ignoram tasta tinuta apasata
      Serial.print("COD:0x");
      Serial.println(cod, HEX);             // afisam codul tastei

      if (cod == TASTA_1) canta(melodiaCurenta + 1);   // urmatoarea
      if (cod == TASTA_2) pauza();                     // pauza
      if (cod == TASTA_3) canta(melodiaCurenta - 1);   // dinainte
    }
    IrReceiver.resume();                    // asteptam urmatoarea tasta
  }

  // ---- 2. A trimis browserul o comanda? ----
  if (Serial.available()) {
    String comanda = Serial.readStringUntil('\n');
    comanda.trim();

    if (comanda == "LISTA")   trimiteLista();
    if (comanda == "INAINTE") canta(melodiaCurenta + 1);
    if (comanda == "PAUZA")   pauza();
    if (comanda == "INAPOI")  canta(melodiaCurenta - 1);
    if (comanda.startsWith("CANTA:")) {
      int numar = comanda.substring(6).toInt();   // ex: "CANTA:3" -> 3
      canta(numar);
    }
    if (comanda.startsWith("VOLUM:")) {
      int volum = comanda.substring(6).toInt();   // ex: "VOLUM:20" -> 20 (0 = cel mai tare)
      player.setVolume(volum, volum);
    }
  }

  // ---- 3. S-a terminat melodia? Trecem la urmatoarea ----
  if (player.stopped()) {
    canta(melodiaCurenta + 1);
  }
}
