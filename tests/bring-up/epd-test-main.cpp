#include <Arduino.h>
#include <SPI.h>
#include <GxEPD2_3C.h>
#include <Fonts/FreeSansBold18pt7b.h>
#include <Fonts/FreeSans9pt7b.h>
#include <esp_mac.h>

// v0.1 pin map: CS=8, DC=9, RST=10, BUSY=13, SCK=12, MOSI=11
static const int8_t EPD_CS = 8;
static const int8_t EPD_DC = 9;
static const int8_t EPD_RST = 10;
static const int8_t EPD_BUSY = 13;

// GDEY042Z98: 4.2 inch, 400x300, black/white/red, SSD1683
GxEPD2_3C<GxEPD2_420c_GDEY042Z98, GxEPD2_420c_GDEY042Z98::HEIGHT> display(
    GxEPD2_420c_GDEY042Z98(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

static void printBoardInfo() {
  uint8_t mac[6] = {0};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);

  Serial.println();
  Serial.println("=== Gift Token Terminal e-paper bring-up ===");
  Serial.printf("chip  : %s rev %d, %d core(s)\n",
                ESP.getChipModel(), (int)ESP.getChipRevision(), (int)ESP.getChipCores());
  Serial.printf("flash : %u MB, psram : %u MB\n",
                (unsigned)(ESP.getFlashChipSize() / (1024 * 1024)),
                (unsigned)(ESP.getPsramSize() / (1024 * 1024)));
  Serial.printf("mac   : %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}

static void fullScreenFill(uint16_t color, const char *name) {
  Serial.printf("full refresh -> %s\n", name);
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(color);
  } while (display.nextPage());
  Serial.printf("done %s\n", name);
}

static void drawPattern() {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.drawRect(4, 4, display.width() - 8, display.height() - 8, GxEPD_BLACK);

    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(20, 45);
    display.print("E-PAPER OK");

    display.setFont(&FreeSans9pt7b);
    display.setCursor(20, 72);
    display.print("GDEY042Z98 / SSD1683 / 400x300");

    display.fillRect(20, 95, 170, 90, GxEPD_RED);
    display.fillRect(210, 95, 170, 90, GxEPD_BLACK);

    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(GxEPD_WHITE);
    display.setCursor(65, 152);
    display.print("RED");
    display.setCursor(225, 152);
    display.print("BLACK");

    for (int row = 0; row < 3; row++) {
      for (int col = 0; col < 10; col++) {
        if ((row + col) % 2 == 0) {
          display.fillRect(20 + col * 36, 205 + row * 26, 36, 26, GxEPD_BLACK);
        }
      }
    }

    display.setTextColor(GxEPD_BLACK);
    display.setFont(&FreeSans9pt7b);
    display.setCursor(20, 290);
    display.print("full refresh ~5s");
  } while (display.nextPage());
}

static void partialLabel(int n) {
  uint32_t start = millis();
  display.setPartialWindow(0, 230, display.width(), 70);
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setFont(&FreeSansBold18pt7b);
    display.setTextColor(GxEPD_BLACK);
    display.setCursor(20, 280);
    display.print("PARTIAL ");
    display.print(n);
  } while (display.nextPageBW());
  Serial.printf("partial BW %d: %lu ms\n", n, (unsigned long)(millis() - start));
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  printBoardInfo();

  Serial.printf("panel : %d x %d, 3-color\n", display.width(), display.height());
  Serial.println("display.init()");
  display.init(115200, true, 2, false);
  display.setRotation(0);
  Serial.println("display.init() done");

  fullScreenFill(GxEPD_WHITE, "WHITE");
  delay(1000);
  fullScreenFill(GxEPD_BLACK, "BLACK");
  delay(1000);
  fullScreenFill(GxEPD_RED, "RED");
  delay(1000);

  Serial.println("drawing pattern");
  drawPattern();
  Serial.println("pattern done");

  partialLabel(1);
  delay(2000);
  partialLabel(2);

  display.hibernate();
  Serial.println("hibernate, test complete");
}

void loop() {
  delay(1000);
}
