#include "Firmware.h"

UpdateState updateState = UPDATE_IDLE;
int updatePercent = 0;
std::string updateError;

// Steht in jeder Firmware. Das erste Zeichen darf im Rest nicht noch einmal vorkommen.
static const char marker[] = "#Taglichtwecker/JC4827W543/" FIRMWARE_VERSION;
static const size_t MARKER_LENGTH = 27;  // Bis vor die Version

void FirmwareCheck::begin() {
  position = matched = 0;
  found = false;
}

bool FirmwareCheck::feed(const uint8_t *data, size_t size) {
  // Kopf: 0xE9 am Anfang, Kennung der Programmbeschreibung ab Byte 32.
  // Die fehlt bei der Gesamtdatei (ab 0x0), die mit dem Bootloader beginnt.
  static const uint8_t description[] = {0x32, 0x54, 0xCD, 0xAB};
  for (size_t i = 0; i < size; i++, position++) {
    if (position == 0 && data[i] != 0xE9) return false;
    if (position >= 32 && position < 36 && data[i] != description[position - 32]) return false;
    if (found) continue;
    if (data[i] == (uint8_t)marker[matched]) matched++;
    else matched = data[i] == (uint8_t)marker[0];
    found = matched == MARKER_LENGTH;
  }
  return true;
}

std::string updatePage() {
  return std::string(
    "<!DOCTYPE html><html lang=de><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
    "<title>Taglichtwecker</title><style>body{font:17px/1.5 system-ui,sans-serif;max-width:34rem;margin:auto;padding:1rem;"
    "background:#101828;color:#eef}h1{font-size:1.4rem}input,button{font:inherit;width:100%;box-sizing:border-box;padding:.7rem;"
    "border-radius:.6rem;border:1px solid #456;background:#1c2840;color:#fff}button{background:#3d8bff;border:0;margin-top:1.2rem;font-weight:600}"
    "button:disabled{opacity:.4}progress{width:100%;margin-top:1.2rem}</style>"
    "<h1>Taglichtwecker aktualisieren</h1><p>Installiert ist Version ") + (marker + MARKER_LENGTH) +
    ".</p><p>Update-Datei (.bin) auswählen:</p><input type=file id=f accept=.bin><button id=b disabled>Installieren</button>"
    "<progress id=p max=100 value=0 hidden></progress><p id=t></p><script>"
    "const $=i=>document.getElementById(i),f=$('f'),b=$('b'),p=$('p'),t=$('t');f.onchange=()=>b.disabled=!f.files.length;"
    "b.onclick=()=>{const d=new FormData,x=new XMLHttpRequest,k=f.files[0];d.append('firmware',k);b.disabled=f.disabled=true;p.hidden=false;"
    "t.textContent='Wird übertragen. Bitte nicht ausschalten.';x.upload.onprogress=e=>p.value=e.loaded/e.total*100;"
    "x.onload=()=>{t.textContent=x.responseText;if(x.status!=200)b.disabled=f.disabled=false};"
    "x.onerror=()=>{t.textContent='Verbindung abgebrochen. Schau auf den Wecker, ob das Update angekommen ist.';b.disabled=f.disabled=false};"
    "x.open('POST','/update?size='+k.size);x.send(d)}</script>";
}
