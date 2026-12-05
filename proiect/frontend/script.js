// ==================================================
//   INFORMATII DESPRE MELODII
// ==================================================
// Cheia = numele fisierului de pe card, FARA ".mp3", cu litere mici.
// Durata o scrii tu (Arduino nu stie cat dureaza o melodie).
// "culoare" = culoarea patratului cand nu avem coperta.
// "album"   = in ce album apare melodia (scrii ce nume vrei; acelasi nume = acelasi album).
const INFO = {
  "brenda": { titlu: "Rockin' Around The Christmas Tree",      artist: "Brenda Lee",  durata: "2:09", culoare: "#FF8A65", album: "Crăciun / Colinde" },
  "dean":   { titlu: "Let It Snow! Let It Snow! Let It Snow!", artist: "Dean Martin", durata: "1:56", culoare: "#7FB7FF", album: "Crăciun / Colinde" },
  "jingle": { titlu: "Jingle Bells",                           artist: "Cântec de Crăciun", durata: "1:46", culoare: "#F5C451", album: "Crăciun / Colinde",
              cauta: "Jingle Bells christmas" },
  "sia":    { titlu: "Snowman",                                artist: "Sia",         durata: "2:52", culoare: "#B9E4F2", album: "Crăciun / Colinde" },
  "wham":   { titlu: "Last Christmas",                         artist: "Wham!",       durata: "4:38", culoare: "#FF6F8E", album: "Crăciun / Colinde" },
  "colinde": { titlu: "Colaj colinde",                         artist: "Snowlume Christmas Music", durata: "2:03:07", culoare: "#C0392B", album: "Crăciun / Colinde" },
  "skibidi": { titlu: "Skibidi Toilet (Full Song)",           artist: "Skibidi Toilet", durata: "2:06", culoare: "#C6F35E", album: "Meme" },
  "hello":   { titlu: "Hello",                                artist: "OMFG",          durata: "3:45", culoare: "#9B8CFF", album: "Electronic" },
  "billie":  { titlu: "Billie Jean",                          artist: "Michael Jackson", durata: "4:55", culoare: "#E8E8E8", album: "Michael Jackson" },
  "smooth":  { titlu: "Smooth Criminal",                      artist: "Michael Jackson", durata: "9:25", culoare: "#F2F2F2", album: "Michael Jackson" },
  "blackw":  { titlu: "Black Or White",                       artist: "Michael Jackson", durata: "6:22", culoare: "#D9D9D9", album: "Michael Jackson" },
  "scream":  { titlu: "Scream",                               artist: "Michael Jackson & Janet Jackson", durata: "4:47", culoare: "#7DD3FC", album: "Michael Jackson" },
};

// Ce inseamna codurile telecomenzii (aceleasi ca in codul Arduino)
const TASTE = { "85": "● mijloc", "B1": "→ dreapta", "B3": "← stânga", "B0": "↑ sus", "B2": "↓ jos" };

// COPERTI: 1) poza ta din folderul "coperti" (brenda.mp3 -> coperti/brenda.jpg)
//          2) altfel o cautam pe internet (iTunes)
//          3) altfel ramane patratul colorat cu numele melodiei


let port, scriitor;    // legatura cu Arduino (cablul USB)
let melodii = [];      // numele fisierelor de pe card
let listaNoua = [];    // aici adunam melodiile cand vin de la Arduino
let curenta = -1;      // ce melodie canta acum
let canta = false;     // canta sau e pe pauza?
let secunde = 0;       // de cat timp canta melodia curenta
let volum = 20;        // ca pe Arduino: 0 = cel mai tare, 100 = foarte incet
let albumAles = "Toate";   // ce album e deschis in lista

function $(id) { return document.getElementById(id); }


// ==================================================
//   LEGATURA CU ARDUINO
// ==================================================

// 1. Ne conectam la Arduino prin cablul USB
async function conecteaza() {
  if (scriitor) { trimite("LISTA"); return; }       // deja conectat -> reincarcam lista
  if (!("serial" in navigator)) { alert("Deschide pagina în Chrome sau Edge!"); return; }

  try { port = await navigator.serial.requestPort(); }
  catch (e) { return; }                             // a apasat Cancel

  try { await port.open({ baudRate: 9600 }); }
  catch (e) { alert("Portul e ocupat. Închide Serial Monitor din Arduino IDE și încearcă din nou."); return; }

  scriitor = port.writable.getWriter();
  document.body.classList.remove("deconectat");
  $("punct").style.background = "#4ADE80";
  $("text-stare").innerText = "Conectat";
  $("conecteaza").innerText = "Reîncarcă lista";
  $("stare-melodie").innerText = "SE ÎNCARCĂ...";
  $("titlu").innerText = "Aștept melodiile...";
  citesteMesaje();
  setTimeout(() => trimite("LISTA"), 3000);         // Arduino reporneste cand ne conectam
}

// 2. Trimitem o comanda catre Arduino (ex: "PAUZA")
async function trimite(comanda) {
  if (!scriitor) { alert("Apasă întâi pe Conectează Arduino!"); return; }
  await scriitor.write(new TextEncoder().encode(comanda + "\n"));
}

// 3. Citim tot ce ne trimite Arduino, linie cu linie
async function citesteMesaje() {
  const cititor = port.readable.pipeThrough(new TextDecoderStream()).getReader();
  let rest = "";
  while (true) {
    const { value, done } = await cititor.read();
    if (done) break;
    rest += value;
    const linii = rest.split("\n");
    rest = linii.pop();                             // ultima bucata poate fi incompleta
    for (const linie of linii) primeste(linie.trim());
  }
}

// 4. Ce facem cu fiecare mesaj de la Arduino
function primeste(mesaj) {
  if (mesaj.startsWith("MELODIE:")) {
    listaNoua.push(mesaj.substring(8));             // adaugam melodia in lista
  }
  else if (mesaj == "GATA") {
    melodii = listaNoua;                            // lista e completa
    listaNoua = [];
    deseneazaLista();
    arataMelodia();
  }
  else if (mesaj.startsWith("CANTA:")) {
    curenta = parseInt(mesaj.substring(6));
    canta = true;
    secunde = 0;
    arataMelodia();
    deseneazaLista();
  }
  else if (mesaj == "PAUZA")  { canta = false; arataStarea(); }
  else if (mesaj == "PORNIT") { canta = true;  arataStarea(); }
  else if (mesaj.startsWith("VOLUM:")) {
    volum = parseInt(mesaj.substring(6));
    arataVolumul();
  }
  else if (mesaj.startsWith("COD:0x")) {
    const cod = mesaj.substring(6);
    $("tasta").innerText = TASTE[cod] || ("cod 0x" + cod);
  }
  else if (mesaj.startsWith("EROARE")) {
    $("stare-melodie").innerText = "EROARE";
    $("titlu").innerText = mesaj.substring(8);
  }
}

// Butoanele - si + : un pas = 10 (atentie: numar MIC = sunet TARE)
function schimbaVolum(directie) {
  const nou = Math.max(0, Math.min(100, volum + directie * 10));
  trimite("VOLUM:" + nou);
}


// ==================================================
//   DESENAREA PAGINII
// ==================================================

// "BRENDA.MP3" -> titlu, artist, durata, culoare, cheie ("brenda")
function infoPentru(nume) {
  const cheie = nume.toLowerCase().replace(".mp3", "");
  const i = INFO[cheie] || {};
  return {
    cheie:   cheie,
    titlu:   i.titlu   || cheie,
    artist:  i.artist  || "Artist necunoscut",
    durata:  i.durata  || "",
    culoare: i.culoare || "#FF8A65",
    album:   i.album   || "Fără album"
  };
}

// Sus: coperta, titlul, artistul
function arataMelodia() {
  const nume = melodii[curenta];
  if (!nume) return;                                // inca nu avem lista
  const info = infoPentru(nume);
  $("titlu").innerText = info.titlu;
  $("artist").innerText = info.artist + " · " + info.album;
  $("coperta-text").innerText = info.titlu;
  $("coperta").style.background = info.culoare;
  $("eticheta").style.background = info.culoare;
  puneCoperta($("coperta-poza"), info.cheie);
  arataStarea();
  arataTimpul();
}

// Butonul mare (play / pauza), discul care se invarte, textul de sus
function arataStarea() {
  $("icon-play").innerHTML = canta
    ? '<path d="M6 5h4v14H6zM14 5h4v14h-4z"/>'
    : '<path d="M8 5v14l11-7z"/>';
  $("disc").classList.toggle("canta", canta);
  $("stare-melodie").innerText = canta ? "ACUM CÂNTĂ" : "PE PAUZĂ";
}

// Cele 10 trepte de volum
function arataVolumul() {
  const aprinse = 10 - Math.round(volum / 10);      // volum 0 -> 10 trepte, 100 -> 0
  let html = "";
  for (let i = 0; i < 10; i++) {
    html += `<div class="${i < aprinse ? "aprinsa" : ""}" style="height:${8 + i * 2}px"></div>`;
  }
  $("trepte").innerHTML = html;
}

// Butoanele cu albume: "Toate" + fiecare album gasit in lista
function deseneazaAlbumele() {
  const numar = { "Toate": melodii.length };          // cate melodii are fiecare album
  for (const nume of melodii) {
    const album = infoPentru(nume).album;
    numar[album] = (numar[album] || 0) + 1;
  }
  if (!(albumAles in numar)) albumAles = "Toate";
  let html = "";
  for (const album in numar) {
    html += `<button class="album ${album == albumAles ? "ales" : ""}" onclick="alegeAlbum('${album}')">
               <i>${numar[album]}</i>${album}</button>`;
  }
  $("albume").innerHTML = html;
}

function alegeAlbum(album) {
  albumAles = album;
  deseneazaLista();
}

// Lista din dreapta (fiecare rand e un buton) - doar melodiile din albumul ales
function deseneazaLista() {
  $("cate").innerText = melodii.length + " melodii · card SD";
  deseneazaAlbumele();
  if (melodii.length == 0) {
    $("lista").innerHTML = '<div class="gol">Nu am găsit melodii pe card.</div>';
    return;
  }
  let html = "";
  for (let i = 0; i < melodii.length; i++) {
    const info = infoPentru(melodii[i]);
    if (albumAles != "Toate" && info.album != albumAles) continue;   // nu e din albumul ales
    html += `
      <button class="rand ${i == curenta ? "activ" : ""}" onclick="trimite('CANTA:${i}')">
        <span class="patratel" style="background:${info.culoare}">
          ${info.titlu.replace(/[^A-Za-z]/g, "").charAt(0)}
          <img data-cheie="${info.cheie}" alt="">
        </span>
        <span class="text"><b>${info.titlu}</b><span>${info.artist}</span></span>
        <span class="durata">${info.durata}</span>
      </button>`;
  }
  $("lista").innerHTML = html;
  document.querySelectorAll("#lista img").forEach(img => puneCoperta(img, img.dataset.cheie));
}

// Bara de progres si timpul
function arataTimpul() {
  const nume = melodii[curenta];
  const total = nume ? inSecunde(infoPentru(nume).durata) : 0;
  $("trecut").innerText = formateaza(secunde);
  $("total").innerText = total ? formateaza(total) : "--:--";
  $("umplere").style.width = total ? Math.min(100, secunde / total * 100) + "%" : "0";
}

// In fiecare secunda: daca melodia canta, creste timpul
setInterval(() => { if (canta) { secunde++; arataTimpul(); } }, 1000);

function inSecunde(text) {                          // "2:09" -> 129,  "2:03:07" -> 7387
  if (!text) return 0;
  let total = 0;
  for (const bucata of text.split(":")) total = total * 60 + Number(bucata);
  return total;
}
function formateaza(sec) {                          // 129 -> "2:09",  7387 -> "2:03:07"
  const ore = Math.floor(sec / 3600);
  const min = Math.floor(sec / 60) % 60;
  const s = String(sec % 60).padStart(2, "0");
  return ore ? ore + ":" + String(min).padStart(2, "0") + ":" + s : min + ":" + s;
}


// ==================================================
//   COPERTI
// ==================================================

// Pune coperta intr-o poza: intai din folderul "coperti", apoi de pe internet.
// Daca nu gaseste nimic, poza ramane ascunsa si se vede patratul colorat.
function puneCoperta(img, cheie) {
  const variante = ["coperti/" + cheie + ".jpg", "coperti/" + cheie + ".png", "INTERNET"];
  let i = 0;
  img.style.display = "none";
  img.onload = () => { img.style.display = "block"; };

  function incearca() {
    if (i >= variante.length) return;               // n-am gasit nimic
    if (variante[i] == "INTERNET") {
      cautaPeInternet(cheie, (adresa) => { if (adresa) img.src = adresa; });
    } else {
      img.src = variante[i];
    }
  }

  img.onerror = () => { i++; incearca(); };
  incearca();
}

// Cauta coperta pe iTunes (Apple). Tine minte ce a gasit, ca sa nu caute de doua ori.
const copertiGasite = {};   // cheie -> adresa pozei (sau lista de cine asteapta raspunsul)

function cautaPeInternet(cheie, gata) {
  const info = INFO[cheie];
  if (!info) return gata(null);                     // nu stim ce melodie e

  const memorat = copertiGasite[cheie];
  if (Array.isArray(memorat)) { memorat.push(gata); return; }   // deja cautam
  if (memorat !== undefined)  { gata(memorat); return; }        // deja am gasit

  copertiGasite[cheie] = [gata];
  function termina(adresa) {
    const asteapta = copertiGasite[cheie];
    copertiGasite[cheie] = adresa;
    asteapta.forEach(f => f(adresa));
  }

  // iTunes ne raspunde apeland functia asta, cu rezultatele cautarii
  const numeFunctie = "coperta_" + cheie.replace(/\W/g, "_");
  window[numeFunctie] = (raspuns) => {
    const rezultat = raspuns.results[0];
    // poza vine 100x100; cerem una mai mare, 600x600
    termina(rezultat ? rezultat.artworkUrl100.replace("100x100", "600x600") : null);
  };

  const cautare = info.cauta || (info.artist + " " + info.titlu);
  const script = document.createElement("script");
  script.src = "https://itunes.apple.com/search?entity=song&limit=1&term=" +
               encodeURIComponent(cautare) + "&callback=" + numeFunctie;
  script.onerror = () => termina(null);             // fara internet
  document.head.appendChild(script);
}

arataVolumul();
