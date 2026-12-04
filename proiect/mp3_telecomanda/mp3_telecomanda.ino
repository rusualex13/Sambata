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

// ---- Pinii shield-ului MP3 (sunt scrisi pe placa rosie) ----
#define PIN_RESET  8   // X_RESET
#define PIN_CS     6   // X_CS
#define PIN_DCS    7   // X_DCS
#define PIN_DREQ   2   // DREQ
#define PIN_CARD   9   // CS (cardul SD)

// ---- Senzorul de telecomanda (pe pinul 3) ----
// Folosim varianta "mica" (Tiny) a bibliotecii IRremote: ocupa foarte putina memorie
#define IR_RECEIVE_PIN  3
#define USE_ATTACH_INTERRUPT
#define NO_LED_FEEDBACK_CODE
#include <TinyIRReceiver.hpp>

// ---- Codurile tastelor de pe telecomanda ----
// Fiecare telecomanda are alte coduri!
// Apasa o tasta si uita-te in browser (sau in Serial Monitor) la "COD:".
// Apoi scrie aici codul pe care l-ai vazut.
// Telecomanda: Epson Projector (sagetile + butonul din mijloc)
#define TASTA_MIJLOC   0x85   // butonul rotund din mijloc = pauza / porneste
#define TASTA_DREAPTA  0xB1   // sageata dreapta = melodia urmatoare
#define TASTA_STANGA   0xB3   // sageata stanga  = melodia de dinainte
#define TASTA_SUS      0xB0   // sageata sus     = volum mai tare
#define TASTA_JOS      0xB2   // sageata jos     = volum mai incet

// Playerul MP3
Adafruit_VS1053_FilePlayer player(PIN_RESET, PIN_CS, PIN_DCS, PIN_DREQ, PIN_CARD);

// Lista cu melodii: maxim 16 melodii, fiecare nume are maxim 12 caractere
char melodii[16][13];
int numarMelodii = 0;     // cate melodii am gasit pe card
int melodiaCurenta = 0;   // ce melodie canta acum
int volum = 20;           // volumul: 0 = cel mai tare, 100 = foarte incet
unsigned long ultimulSemnal = 0;   // cand am primit ultimul semnal de la telecomanda


// --------------------------------------------------
// Citeste de pe card toate fisierele .MP3
// --------------------------------------------------
void citesteMelodiile() {
  File folder = SD.open("/");
  while (true) {
    File fisier = folder.openNextFile();
    if (!fisier) break;                    // nu mai sunt fisiere -> ne oprim

    const char* nume = fisier.name();      // ex: "BRENDA.MP3"
    int lungime = strlen(nume);

    // se termina in ".MP3"? (strcasecmp compara fara sa conteze literele mari/mici)
    bool esteMP3 = lungime > 4 && strcasecmp(nume + lungime - 4, ".MP3") == 0;

    // pastram doar fisierele .MP3 (cele care incep cu _ sunt fisiere ascunse)
    if (esteMP3 && nume[0] != '_' && numarMelodii < 16) {
      strncpy(melodii[numarMelodii], nume, 12);   // copiem numele in lista
      melodii[numarMelodii][12] = 0;
      numarMelodii++;
    }
    fisier.close();
  }
  folder.close();

  Serial.print(F("Am gasit melodii: "));
  Serial.println(numarMelodii);
}


// --------------------------------------------------
// Trimite lista de melodii catre browser
// --------------------------------------------------
void trimiteLista() {
  for (int i = 0; i < numarMelodii; i++) {
    Serial.print(F("MELODIE:"));
    Serial.println(melodii[i]);
  }
  Serial.println(F("GATA"));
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

  Serial.print(F("CANTA:"));                        // anuntam browserul
  Serial.println(numar);
}


// --------------------------------------------------
// Schimba volumul (atentie: numar MIC = sunet TARE)
// --------------------------------------------------
void schimbaVolum(int nou) {
  if (nou < 0) nou = 0;           // nu putem mai tare de 0
  if (nou > 100) nou = 100;       // nici mai incet de 100
  volum = nou;
  player.setVolume(volum, volum);
  Serial.print(F("VOLUM:"));
  Serial.println(volum);
}


// --------------------------------------------------
// Pauza / porneste din nou
// --------------------------------------------------
void pauza() {
  if (player.paused()) {
    player.pausePlaying(false);   // era pe pauza -> porneste
    Serial.println(F("PORNIT"));
  } else {
    player.pausePlaying(true);    // canta -> pune pauza
    Serial.println(F("PAUZA"));
  }
}


// --------------------------------------------------
// Cata memorie RAM a mai ramas libera (doar pentru verificare)
// --------------------------------------------------
int memorieLibera() {
  extern int __heap_start, *__brkval;
  int v;
  return (int)&v - (__brkval == 0 ? (int)&__heap_start : (int)__brkval);
}


// ==================================================
//   SETUP - se executa o singura data, la pornire
// ==================================================
void setup() {
  Serial.begin(9600);
  Serial.println(F("Pornesc..."));

  if (!player.begin()) {
    Serial.println(F("EROARE: nu gasesc shield-ul MP3"));
    while (true);                 // ne oprim aici
  }
  Serial.println(F("Shield MP3 OK"));

  if (!SD.begin(PIN_CARD)) {
    Serial.println(F("EROARE: nu gasesc cardul SD"));
    while (true);
  }
  Serial.println(F("Card SD OK"));

  // ---- verificari (le poti sterge cand merge tot) ----
  Serial.print(F("Memorie libera: "));
  Serial.println(memorieLibera());
  Serial.print(F("BRENDA.MP3 exista pe card: "));
  Serial.println(SD.exists("BRENDA.MP3") ? F("DA") : F("NU"));

  player.setVolume(volum, volum); // volum: 0 = cel mai tare, 100 = foarte incet
  player.useInterrupt(VS1053_FILEPLAYER_PIN_INT);   // muzica merge "singura"

  initPCIInterruptForTinyIRReceiver();   // pornim senzorul IR

  citesteMelodiile();
  trimiteLista();
  canta(0);                       // pornim prima melodie
}


// ==================================================
//   LOOP - se repeta la nesfarsit
// ==================================================
void loop() {

  // ---- 1. A apasat cineva o tasta pe telecomanda? ----
  if (decodeTinyIRReceiver()) {
    int cod = TinyIRReceiverData.Command;

    // O singura apasare trimite semnalul de mai multe ori, foarte repede.
    // Il luam in seama doar daca a trecut o pauza de 300 ms de la semnalul de dinainte.
    bool apasareNoua = (millis() - ultimulSemnal > 150);
    ultimulSemnal = millis();

    if (apasareNoua) {
      Serial.print(F("COD:0x"));
      Serial.println(cod, HEX);             // afisam codul tastei

      if (cod == TASTA_MIJLOC)  pauza();                     // pauza / porneste
      if (cod == TASTA_DREAPTA) canta(melodiaCurenta + 1);   // urmatoarea
      if (cod == TASTA_STANGA)  canta(melodiaCurenta - 1);   // dinainte
      if (cod == TASTA_SUS)     schimbaVolum(volum - 10);    // mai tare
      if (cod == TASTA_JOS)     schimbaVolum(volum + 10);    // mai incet
    }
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
      schimbaVolum(comanda.substring(6).toInt());  // ex: "VOLUM:20" -> 20 (0 = cel mai tare)
    }
  }

  // ---- 3. S-a terminat melodia? Trecem la urmatoarea ----
  if (player.stopped()) {
    canta(melodiaCurenta + 1);
  }
}
