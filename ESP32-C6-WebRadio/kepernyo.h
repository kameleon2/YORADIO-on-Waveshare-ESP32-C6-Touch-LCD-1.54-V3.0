#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include "Wire.h"
#include <Arduino_GFX_Library.h>

#define GFX_BL     6
#define TOUCH_ADDR 0x15

Arduino_DataBus* bus = new Arduino_HWSPI(3, 5, 1, 2, -1);
Arduino_GFX* gfx = new Arduino_ST7789(bus, 4, 0, true, 240, 240);

// Winamp spektrum állapotváltozók (12 sáv)
uint8_t savAktualis[12] = {0};
uint8_t savCsucs[12]    = {0};
int marqueeX = 225;

bool olvasErintes(int &x, int &y) {
  Wire.beginTransmission(TOUCH_ADDR);
  Wire.write(0x02);
  if (Wire.endTransmission(false) != 0) return false;
  Wire.requestFrom(TOUCH_ADDR, 5);
  if (Wire.available() < 5) return false;
  uint8_t pontok = Wire.read();
  uint8_t xh = Wire.read();
  uint8_t xl = Wire.read();
  uint8_t yh = Wire.read();
  uint8_t yl = Wire.read();
  if (pontok == 0 || pontok > 2) return false;
  x = ((xh & 0x0F) << 8) | xl;
  y = ((yh & 0x0F) << 8) | yl;
  return true;
}

void varjUjjElengedesre() {
  int x, y;
  while (olvasErintes(x, y)) delay(20);
  delay(80);
}

String beirJelszoKepernyon(String halozatNev) {
  const char kar[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-!@#$%&*+? ";
  int karSzam = strlen(kar);
  int idx = 0;
  String jelszo = "";
  bool rajzol = true;

  while (true) {
    if (rajzol) {
      rajzol = false;
      gfx->fillScreen(0x0841);
      gfx->fillRect(0, 0, 240, 28, 0x0353);
      gfx->setTextColor(RGB565_WHITE);
      gfx->setTextSize(1);
      gfx->setCursor(8, 10);
      gfx->print("WiFi: " + halozatNev.substring(0, 28));

      gfx->fillRoundRect(10, 36, 220, 34, 6, 0x18E3);
      gfx->drawRoundRect(10, 36, 220, 34, 6, 0x07FF);
      gfx->setTextSize(2);
      gfx->setCursor(16, 45);
      String lathato = jelszo.length() > 16 ? jelszo.substring(jelszo.length() - 16) : jelszo;
      gfx->print(lathato + "_");

      gfx->fillRoundRect(10, 80, 62, 52, 8, 0x2965);
      gfx->setTextSize(3);
      gfx->setCursor(32, 95);
      gfx->print("<");

      gfx->fillRoundRect(80, 80, 80, 52, 8, 0x31A6);
      gfx->drawRoundRect(80, 80, 80, 52, 8, 0xFFE0);
      gfx->setTextColor(0xFFE0);
      gfx->setCursor(111, 95);
      gfx->print(kar[idx] == ' ' ? '_' : kar[idx]);

      gfx->fillRoundRect(168, 80, 62, 52, 8, 0x2965);
      gfx->setTextColor(RGB565_WHITE);
      gfx->setCursor(190, 95);
      gfx->print(">");

      gfx->fillRoundRect(10, 140, 105, 42, 8, 0x8800);
      gfx->setTextSize(2);
      gfx->setCursor(32, 154);
      gfx->print("TOROL");

      gfx->fillRoundRect(125, 140, 105, 42, 8, 0x0353);
      gfx->setCursor(152, 154);
      gfx->print("BEIR");

      gfx->fillRoundRect(10, 190, 220, 42, 8, 0x0482);
      gfx->setCursor(54, 204);
      gfx->print("CSATLAKOZAS");
    }

    int tx, ty;
    if (olvasErintes(tx, ty)) {
      if (ty >= 80 && ty <= 132) {
        if (tx < 76) idx = (idx - 1 + karSzam) % karSzam;
        else if (tx > 164) idx = (idx + 1) % karSzam;
        else jelszo += kar[idx];
        rajzol = true;
      } else if (ty >= 140 && ty <= 182) {
        if (tx < 120) { if (jelszo.length() > 0) jelszo.remove(jelszo.length() - 1); }
        else jelszo += kar[idx];
        rajzol = true;
      } else if (ty >= 190) {
        varjUjjElengedesre();
        return jelszo;
      }
      varjUjjElengedesre();
    }
    delay(15);
  }
}

void wifiValasztoMenu(Preferences &prefs) {
  while (true) {
    gfx->fillScreen(0x0841);
    gfx->fillRect(0, 0, 240, 32, 0x0353);
    gfx->setTextColor(RGB565_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(22, 8);
    gfx->print("WIFI KERESES...");

    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);
    int n = min((int)WiFi.scanNetworks(), 4);

    gfx->fillScreen(0x0841);
    gfx->fillRect(0, 0, 240, 32, 0x0353);
    gfx->setTextColor(RGB565_WHITE);
    gfx->setTextSize(2);
    gfx->setCursor(16, 8);
    gfx->print("VALASSZ WIFI-T:");

    for (int i = 0; i < n; i++) {
      int yPos = 40 + i * 38;
      gfx->fillRoundRect(10, yPos, 220, 32, 6, 0x18E3);
      gfx->drawRoundRect(10, yPos, 220, 32, 6, 0x4A69);
      gfx->setTextColor(RGB565_WHITE);
      gfx->setTextSize(1);
      gfx->setCursor(18, yPos + 12);
      gfx->print(WiFi.SSID(i).substring(0, 22) + " (" + String(WiFi.RSSI(i)) + "dBm)");
    }

    gfx->fillRoundRect(10, 196, 220, 36, 8, 0x2965);
    gfx->setTextColor(0x07FF);
    gfx->setTextSize(2);
    gfx->setCursor(48, 206);
    gfx->print("UJRAKERESES");

    bool ujra = false;
    while (!ujra) {
      int tx, ty;
      if (olvasErintes(tx, ty)) {
        varjUjjElengedesre();
        if (ty >= 196) ujra = true;
        else if (ty >= 40 && ty < 192) {
          int v = (ty - 40) / 38;
          if (v >= 0 && v < n) {
            String s = WiFi.SSID(v);
            String p = beirJelszoKepernyon(s);
            gfx->fillScreen(0x0841);
            gfx->setTextColor(RGB565_WHITE);
            gfx->setTextSize(2);
            gfx->setCursor(25, 100);
            gfx->print("Csatlakozas...");
            WiFi.begin(s.c_str(), p.c_str());
            int proba = 0;
            while (WiFi.status() != WL_CONNECTED && proba++ < 25) delay(400);
            if (WiFi.status() == WL_CONNECTED) {
              prefs.begin("webradio", false);
              prefs.putString("ssid", s);
              prefs.putString("pass", p);
              prefs.end();
              WiFi.setSleep(false);
              return;
            } else {
              gfx->fillScreen(0x8800);
              gfx->setTextColor(RGB565_WHITE);
              gfx->setTextSize(2);
              gfx->setCursor(22, 100);
              gfx->print("HIBAS JELSZO!");
              delay(1800);
              ujra = true;
            }
          }
        }
      }
      delay(20);
    }
  }
}

// Teljes képernyő alaprajza (csak váltáskor/hangerőállításkor fut!)
void rajzolKijelzo(const char* st, uint16_t szin, const char* teljesNev, int akt, int maxA, int vol, bool mute, bool vanAdo) {
  marqueeX = 225;
  gfx->fillScreen(0x0841);

  // 1. Felső státusz sáv
  gfx->fillRect(0, 0, 240, 28, szin);
  gfx->setTextColor(RGB565_WHITE);
  gfx->setTextSize(2);
  gfx->setCursor(max(5, (240 - (int)strlen(st) * 12) / 2), 6);
  gfx->print(st);

  // 2. Winamp spektrum keret (fent: y = 34..98)
  gfx->fillRect(8, 34, 224, 62, 0x0000);
  gfx->drawRect(8, 34, 224, 62, 0x31A6);

  // 3. Fényújság és infó kártya (lentebb: y = 102..172)
  gfx->fillRoundRect(8, 102, 224, 70, 10, 0x18E3);
  gfx->drawRoundRect(8, 102, 224, 70, 10, 0x4A69);

  if (vanAdo) {
    char info[24];
    snprintf(info, sizeof(info), "%d/%d   VOL:%d%%", akt + 1, maxA, mute ? 0 : vol);
    gfx->setTextColor(0xFFE0);
    gfx->setTextSize(2);
    gfx->setCursor(max(12, (240 - (int)strlen(info) * 12) / 2), 148);
    gfx->print(info);
  }

  // 4. Alsó érintőgombok
  gfx->fillRoundRect(10, 180, 65, 50, 10, 0x2965);
  gfx->setTextColor(RGB565_WHITE);
  gfx->setTextSize(3);
  gfx->setCursor(34, 194);
  gfx->print("-");

  gfx->fillRoundRect(82, 180, 76, 50, 10, mute ? 0xB800 : 0x2965);
  gfx->setTextSize(2);
  gfx->setCursor(96, 198);
  gfx->print("MUTE");

  gfx->fillRoundRect(165, 180, 65, 50, 10, 0x2965);
  gfx->setTextSize(3);
  gfx->setCursor(189, 194);
  gfx->print("+");
}

// Villódzásmentes Winamp spektrum + fényújság frissítés (35 ms-onként)
void frissitWinampEsFenyujsag(const char* szoveg, const uint8_t* celErtekek, bool mute) {
  // A) 12 sávos Winamp spektrumanalizátor (y: 36..94)
  for (int i = 0; i < 12; i++) {
    uint8_t cel = mute ? 0 : celErtekek[i];
    if (cel > savAktualis[i]) savAktualis[i] = cel;
    else if (savAktualis[i] >= 3) savAktualis[i] -= 3;
    else savAktualis[i] = 0;

    if (savAktualis[i] > savCsucs[i]) savCsucs[i] = savAktualis[i];
    else if (savCsucs[i] > 0) savCsucs[i] -= 1;

    int x = 14 + i * 18;
    int maxMag = 54;
    int aktMag = map(savAktualis[i], 0, 100, 0, maxMag);
    int csucsMag = map(savCsucs[i], 0, 100, 0, maxMag);

    // Felső fekete rész törlése
    gfx->fillRect(x, 38, 14, maxMag - aktMag, 0x0000);

    // Szegmentált Winamp oszlop (zöld -> sárga -> piros)
    for (int y = 0; y < aktMag; y += 4) {
      uint16_t szin = (y < 28) ? 0x07E0 : ((y < 42) ? 0xFFE0 : 0xF800);
      gfx->fillRect(x, 92 - y - 2, 14, 3, szin);
    }

    // Fehér csúcstartó pötty (Winamp peak dot)
    if (csucsMag > 2) {
      gfx->fillRect(x, 92 - csucsMag, 14, 2, RGB565_WHITE);
    }
  }

  // B) Egysoros görgetett fényújság (y: 110..136, x: 14..226)
  gfx->setTextWrap(false);
  gfx->setTextSize(3);
  int szovegSzelesseg = strlen(szoveg) * 18;

  // Csak a fényújság sávját töröljük át
  gfx->fillRect(12, 108, 216, 30, 0x18E3);
  gfx->setTextColor(0x07FF, 0x18E3);
  gfx->setCursor(marqueeX, 112);
  gfx->print(szoveg);

  // Oldalsó keretek visszazárása, hogy a kilógó betűk ne lógjanak ki a kártyából
  gfx->fillRect(0, 105, 11, 36, 0x0841);
  gfx->fillRect(229, 105, 11, 36, 0x0841);
  gfx->drawRoundRect(8, 102, 224, 70, 10, 0x4A69);

  marqueeX -= 4;
  if (marqueeX < -szovegSzelesseg) {
    marqueeX = 225;
  }
}
