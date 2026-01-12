#include <Arduino.h>
#include <SPI.h>
#include "spi_dev.h"
#include "GIR_IDLE.h"
#include "GIR_MOUTH.h"
#include "wifi_mgr.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include "driver/gpio.h"

/*
  GIR AI Voice Assistant — STABLE BASELINE
  - SPI LCD using spi_dev.h 
  - GPIO2 button (ACTIVE LOW)
  - I2S mic + DAC
  - AI endpoint + user name
  - WiFi + Web config via Irken OS (wifi_mgr.cpp)
*/

/* ================= LCD CONFIG ================= */

#define LCD_WIDTH   240
#define LCD_HEIGHT  320

#define SET_X_CMD   0x2A
#define SET_Y_CMD   0x2B
#define WR_RAM_CMD  0x2C
#define MADCTL_CMD  0x36

/* ================= BUTTON ================= */

#define GIR_BTN GPIO_NUM_2   // CONFIRMED WORKING

/* ================= SPI ================= */

bool lock_flag = true;
SPIClass spi = SPIClass(SPI_PORT);

/* ================= SPI HELPERS ================= */

void SPI_Start_Write() {
  if (lock_flag) {
    lock_flag = false;
    spi.beginTransaction(SPISettings(SPI_FREQUENCY, MSBFIRST, SPI_MODE));
    LCD_CS_LOW;
    SET_SPI_WRITE_MODE;
  }
}

void SPI_End_Write() {
  if (!lock_flag) {
    lock_flag = true;
    LCD_CS_HIGH;
    SET_SPI_READ_MODE;
    spi.endTransaction();
  }
}

/* ================= LCD LOW LEVEL ================= */

void LCD_Write_Reg(uint8_t val) {
  SPI_Start_Write();
  LCD_DC_LOW;
  spi_write_8bit(val);
  SPI_End_Write();
}

void LCD_Write_Data(uint16_t val) {
  SPI_Start_Write();
  LCD_DC_HIGH;
  spi_write_16bit(val);
  SPI_End_Write();
}

void LCD_Write_Data_8(uint8_t val) {
  SPI_Start_Write();
  LCD_DC_HIGH;
  spi_write_8bit(val);
  SPI_End_Write();
}

/* ================= LCD CORE ================= */

void LCD_Set_Window(uint16_t xs, uint16_t ys, uint16_t xe, uint16_t ye) {
  LCD_Write_Reg(SET_X_CMD);
  LCD_Write_Data(xs);
  LCD_Write_Data(xe);
  LCD_Write_Reg(SET_Y_CMD);
  LCD_Write_Data(ys);
  LCD_Write_Data(ye);
  LCD_Write_Reg(WR_RAM_CMD);
}

/* ================= LCD INIT ================= */

void LCD_Init() {
  LCD_Write_Reg(0x11);
  delay(120);

  LCD_Write_Reg(MADCTL_CMD);
  LCD_Write_Data_8(0x40);   // correct color order

  LCD_Write_Reg(0x3A);
  LCD_Write_Data_8(0x55);   // RGB565

  LCD_Write_Reg(0x29);      // display on
}

/* ================= IMAGE DRAW ================= */

void LCD_Draw_Image(const uint16_t *img) {
  LCD_Set_Window(0, 0, LCD_WIDTH - 1, LCD_HEIGHT - 1);
  LCD_DC_HIGH;
  SPI_Start_Write();

  uint32_t total = LCD_WIDTH * LCD_HEIGHT;
  for (uint32_t i = 0; i < total; i++) {
    spi_write_16bit(pgm_read_word(&img[i]));
  }

  SPI_End_Write();
}

/* ================= AUDIO (STUB FOR NOW) ================= */

#define AUDIO_BUFFER_SIZE 16000
int16_t audioBuffer[AUDIO_BUFFER_SIZE];
uint32_t audioIndex = 0;
bool recording = false;

void start_audio() {
  audioIndex = 0;
  recording = true;
  Serial.println("🎤 RECORD START");
}

void stop_audio() {
  recording = false;
  Serial.print("🛑 RECORD STOP samples=");
  Serial.println(audioIndex);
}

void record_audio_sample() {
  if (recording && audioIndex < AUDIO_BUFFER_SIZE) {
    audioBuffer[audioIndex++] = random(-20000, 20000);
  }
}

/* ================= AI / TTS (STUB) ================= */

String upload_audio_and_get_response() {
  String name = wifi_get_username();
  if (name.length() == 0) name = "human";
  return "HELLO " + name + "! I AM GIR!";
}

void play_tts(const String& text) {
  Serial.print("🔊 GIR: ");
  Serial.println(text);
}

/* ================= SETUP ================= */

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println("\nGIR BOOTING...");

  pinMode(LCD_CS, OUTPUT);  LCD_CS_HIGH;
  pinMode(LCD_DC, OUTPUT);  LCD_DC_HIGH;
  pinMode(LCD_BL, OUTPUT);  LCD_BL_HIGH;

  gpio_set_direction(GIR_BTN, GPIO_MODE_INPUT);
  gpio_pullup_en(GIR_BTN);

  spi.begin(SPI_SCLK, SPI_MISO, SPI_MOSI, -1);

  LCD_Init();
  LCD_Draw_Image(GIR_IDLE);

  Serial.println("GPIO2 READY");

  wifi_begin();   // handled entirely by wifi_mgr.cpp
}

/* ================= LOOP ================= */

void loop() {
  wifi_loop();

  static bool mouth = false;
  bool pressed = (gpio_get_level(GIR_BTN) == 0);

  static uint32_t t = 0;
  if (millis() - t > 400) {
    Serial.print("GPIO2=");
    Serial.println(pressed ? "PRESSED" : "RELEASED");
    t = millis();
  }

  if (pressed) {
    if (!mouth) {
      LCD_Draw_Image(GIR_MOUTH);
      mouth = true;
      start_audio();
    }
    record_audio_sample();
  } else {
    if (mouth) {
      stop_audio();
      LCD_Draw_Image(GIR_IDLE);
      mouth = false;
      play_tts(upload_audio_and_get_response());
    }
  }

  delay(10);
}
