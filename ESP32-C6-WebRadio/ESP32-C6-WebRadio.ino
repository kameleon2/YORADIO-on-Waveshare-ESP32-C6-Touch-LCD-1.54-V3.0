#include <WiFi.h>
#include "driver/i2s_std.h"
#include "es8311.h"
#include "MP3DecoderHelix.h"
#include "kepernyo.h"

using namespace libhelix;

#define I2C_SDA      8
#define I2C_SCL      7
#define I2S_MCK_PIN  19
#define I2S_BCK_PIN  20
#define I2S_LRCK_PIN 22
#define I2S_DOUT_PIN 23
#define PA_CTRL      15
#define USER_BTN     9

// Egysoros nevek a fényújsághoz (ide kerülhet majd az előadó/dalcím is!)
const char* adokNeve[]  = { "RADIO 1 HUNGARY", "PETOFI RADIO", "RETRO RADIO", "KOSSUTH RADIO" };
const char* hostok[]    = { "icast.connectmedia.hu", "mr-stream.mediaconnect.hu", "icast.connectmedia.hu", "mr-stream.mediaconnect.hu" };
const char* utvonalak[] = { "/5202/live.mp3", "/4738/mr2.mp3", "/5002/live.mp3", "/4736/mr1.mp3" };

int aktualis = 0;
const int maxAllomas = 4;
int hangero = 65;
bool nemitva = false;

Preferences prefs;
i2s_chan_handle_t tx_handle = nullptr;
MP3DecoderHelix mp3;
WiFiClient radioClient;
es8311_handle_t es_handle = nullptr;

#define CACHE_SIZE 131072
uint8_t* cacheBuf = nullptr;
volatile size_t cHead = 0;
volatile size_t cTail = 0;
bool cacheKesz = false;

int16_t stereoBuffer[2304];
uint32_t aktualisMintavetel = 44100;
String utolsoSt = "INDITAS";
uint16_t utolsoSzin = 0x0353;
uint8_t spektrumSavok[12] = {0};

size_t cacheElerheto() { return (cHead >= cTail) ? (cHead - cTail) : (CACHE_SIZE - cTail + cHead); }
size_t cacheSzabad()   { return CACHE_SIZE - cacheElerheto() - 1; }

void frissitUI(const char* st, uint16_t szin, bool vanAdo = true) {
  utolsoSt = st;
  utolsoSzin = szin;
  rajzolKijelzo(st, szin, adokNeve[aktualis], aktualis, maxAllomas, hangero, nemitva, vanAdo);
}

void frissitHangero() {
  if (es_handle != nullptr) es8311_voice_volume_set(es_handle, nemitva ? 0 : hangero, NULL);
  digitalWrite(PA_CTRL, nemitva ? LOW : HIGH);
  frissitUI(utolsoSt.c_str(), utolsoSzin, true);
}

void nativI2SInit(uint32_t sampleRate) {
  if (tx_handle != nullptr) {
    i2s_channel_disable(tx_handle);
    i2s_del_channel(tx_handle);
    tx_handle = nullptr;
  }
  i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
  chan_cfg.dma_desc_num = 16;
  chan_cfg.dma_frame_num = 512;
  chan_cfg.auto_clear = true;
  i2s_new_channel(&chan_cfg, &tx_handle, NULL);

  i2s_std_config_t std_cfg = {
    .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(sampleRate),
    .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
    .gpio_cfg = {
      .mclk = (gpio_num_t)I2S_MCK_PIN,
      .bclk = (gpio_num_t)I2S_BCK_PIN,
      .ws   = (gpio_num_t)I2S_LRCK_PIN,
      .dout = (gpio_num_t)I2S_DOUT_PIN,
      .din  = I2S_GPIO_UNUSED,
      .invert_flags = { false, false, false },
    },
  };
  i2s_channel_init_std_mode(tx_handle, &std_cfg);
  i2s_channel_enable(tx_handle);
}

void es8311_init_custom(uint32_t sampleRate, int volume) {
  if (es_handle != nullptr) es8311_delete(es_handle);
  es_handle = es8311_create(I2C_NUM_0, ES8311_ADDRRES_0);
  const es8311_clock_config_t es_clk = {
    .mclk_inverted = false,
    .sclk_inverted = false,
    .mclk_from_mclk_pin = true,
    .mclk_frequency = sampleRate * 256,
    .sample_frequency = sampleRate
  };
  es8311_init(es_handle, &es_clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16);
  es8311_voice_volume_set(es_handle, volume, NULL);
  es8311_microphone_config(es_handle, false);
}

void audioDataCallback(MP3FrameInfo &info, int16_t *pwm_buffer, size_t len, void* ref) {
  if (info.samprate > 0 && (uint32_t)info.samprate != aktualisMintavetel) {
    aktualisMintavetel = info.samprate;
    nativI2SInit(aktualisMintavetel);
    es8311_init_custom(aktualisMintavetel, nemitva ? 0 : hangero);
  }

  // Gyors, 0% CPU-terhelésű Winamp spektrum számítás a hangmintákból
  size_t lepes = max((size_t)1, len / 12);
  for (int b = 0; b < 12; b++) {
    int32_t csucs = 0;
    size_t start = b * lepes;
    for (size_t k = 0; k < lepes && (start + k) < len; k += 4) {
      int32_t v = abs(pwm_buffer[start + k]);
      if (v > csucs) csucs = v;
    }
    // Enyhe sáv-súlyozás, hogy mélytől magasig élénken mozogjon
    uint8_t szint = min(100, (int)(csucs / 220));
    if (szint > spektrumSavok[b]) spektrumSavok[b] = szint;
  }

  size_t bytes_written = 0;
  if (info.nChans == 1) {
    size_t maxM = min(len, (size_t)1152);
    for (size_t i = 0; i < maxM; i++) {
      stereoBuffer[i * 2]     = pwm_buffer[i];
      stereoBuffer[i * 2 + 1] = pwm_buffer[i];
    }
    i2s_channel_write(tx_handle, stereoBuffer, maxM * 4, &bytes_written, portMAX_DELAY);
  } else {
    i2s_channel_write(tx_handle, pwm_buffer, len * 2, &bytes_written, portMAX_DELAY);
  }
}

void inditAllomas(int index) {
  // 1. Azonnali némítás váltás közben (megszünteti a pattanást/kuttyogást!)
  digitalWrite(PA_CTRL, LOW);

  radioClient.stop();
  cHead = cTail = 0;
  cacheKesz = false;
  memset(spektrumSavok, 0, sizeof(spektrumSavok));

  mp3.end();
  mp3.begin();
  if (tx_handle != nullptr) {
    i2s_channel_disable(tx_handle);
    i2s_channel_enable(tx_handle);
  }

  frissitUI("PUFFERELES...", 0xC300);

  if (!radioClient.connect(hostok[index], 80)) {
    frissitUI("SZERVER HIBA", 0xB800);
    return;
  }
  radioClient.setNoDelay(true);

  radioClient.print(String("GET ") + utvonalak[index] + " HTTP/1.0\r\n" +
                    "Host: " + hostok[index] + "\r\n" +
                    "User-Agent: WinampMPEG/5.0\r\n" +
                    "Icy-MetaData: 0\r\n" +
                    "Connection: close\r\n\r\n");

  unsigned long t0 = millis();
  while (radioClient.connected() && millis() - t0 < 4000) {
    String sor = radioClient.readStringUntil('\n');
    if (sor == "\r" || sor.length() == 0) break;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(USER_BTN, INPUT_PULLUP);
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
  gfx->begin();

  cacheBuf = (uint8_t*)malloc(CACHE_SIZE);

  pinMode(PA_CTRL, OUTPUT);
  digitalWrite(PA_CTRL, LOW);
  Wire.begin(I2C_SDA, I2C_SCL);

  nativI2SInit(44100);
  es8311_init_custom(44100, hangero);

  mp3.setDataCallback(audioDataCallback);
  mp3.begin();

  prefs.begin("webradio", true);
  String s = prefs.getString("ssid", "");
  String p = prefs.getString("pass", "");
  prefs.end();

  bool ok = false;
  if (s.length() > 0) {
    rajzolKijelzo("WIFI CSATLAKOZAS", 0x0353, s.c_str(), 0, 4, hangero, false, false);
    WiFi.mode(WIFI_STA);
    WiFi.begin(s.c_str(), p.c_str());
    int proba = 0;
    while (WiFi.status() != WL_CONNECTED && proba++ < 20) delay(400);
    if (WiFi.status() == WL_CONNECTED) { WiFi.setSleep(false); ok = true; }
  }

  if (!ok) wifiValasztoMenu(prefs);
  inditAllomas(aktualis);
}

void loop() {
  // 1. Hálózati adatok töltése a 128 KB cache-be
  if (radioClient.connected() && cacheBuf != nullptr) {
    int elerheto = radioClient.available();
    if (elerheto > 0 && cacheSzabad() > 1024) {
      uint8_t temp[1024];
      int olv = radioClient.read(temp, min((size_t)elerheto, min((size_t)1024, cacheSzabad())));
      for (int i = 0; i < olv; i++) {
        cacheBuf[cHead] = temp[i];
        cHead = (cHead + 1) % CACHE_SIZE;
      }
    }
  }

  // Indításkor 32 KB összegyűjtése után kapcsolja csak vissza az erősítőt!
  if (!cacheKesz && cacheElerheto() >= 32768) {
    cacheKesz = true;
    frissitUI("ELO ADAS", 0x0482);
    if (!nemitva) digitalWrite(PA_CTRL, HIGH);
  }

  // 2. Dekódolás a helyi cache-ből
  if (cacheKesz && cacheElerheto() >= 512) {
    uint8_t decBuf[512];
    for (int i = 0; i < 512; i++) {
      decBuf[i] = cacheBuf[cTail];
      cTail = (cTail + 1) % CACHE_SIZE;
    }
    mp3.write(decBuf, 512);
  } else if (cacheKesz && cacheElerheto() == 0) {
    cacheKesz = false;
    digitalWrite(PA_CTRL, LOW);
    frissitUI("PUFFERELES...", 0xC300);
  }

  // 3. Winamp vizualizer + fényújság frissítése (40 ms-onként, amikor már van tartalék a cache-ben)
  static unsigned long utolsoViz = 0;
  if (millis() - utolsoViz > 40) {
    utolsoViz = millis();
    frissitWinampEsFenyujsag(adokNeve[aktualis], spektrumSavok, nemitva || !cacheKesz);
    for (int b = 0; b < 12; b++) {
      if (spektrumSavok[b] >= 12) spektrumSavok[b] -= 12;
      else spektrumSavok[b] = 0;
    }
  }

  // 4. Érintőképernyő
  static unsigned long utolsoErintes = 0;
  if (millis() - utolsoErintes > 70) {
    int tx, ty;
    if (olvasErintes(tx, ty)) {
      utolsoErintes = millis() + 200;
      if (ty < 32) {
        digitalWrite(PA_CTRL, LOW);
        varjUjjElengedesre();
        wifiValasztoMenu(prefs);
        inditAllomas(aktualis);
      } else if (ty >= 175) {
        if (tx < 80) { nemitva = false; hangero = max(5, hangero - 5); frissitHangero(); }
        else if (tx >= 80 && tx <= 160) { nemitva = !nemitva; frissitHangero(); }
        else { nemitva = false; hangero = min(100, hangero + 5); frissitHangero(); }
        varjUjjElengedesre();
      } else {
        aktualis = (aktualis + 1) % maxAllomas;
        inditAllomas(aktualis);
        varjUjjElengedesre();
      }
    } else {
      utolsoErintes = millis();
    }
  }

  static unsigned long utolsoGomb = 0;
  if (digitalRead(USER_BTN) == LOW && millis() - utolsoGomb > 500) {
    utolsoGomb = millis();
    aktualis = (aktualis + 1) % maxAllomas;
    inditAllomas(aktualis);
  }
}
