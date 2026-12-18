#pragma once

#define I2C_DRIVER I2CD1
#define I2C1_SDA_PIN GP2   // SDA del display
#define I2C1_SCL_PIN GP3   // SCL del display

#define OLED_DISPLAY_128X64

// Display 1,3" con chip SH1106 (il piu' comune nei moduli da 1,3").
// Se usate un display 0,96" con chip SSD1306 cancellate queste due righe.
#define OLED_IC OLED_IC_SH1106
#define OLED_COLUMN_OFFSET 2   // l'SH1106 ha 132 colonne: centra i 128 pixel visibili

// Il display viene ridisegnato al massimo ogni 50 ms
#define OLED_UPDATE_INTERVAL 50

#define NUM_ENCODERS 1
#define ENCODER_RESOLUTION 4

// Per evitare errori in compilazione, meglio #undef-inire e ridefinire i pin

#ifdef ENCODER_A_PINS
#  undef ENCODER_A_PINS
#endif
#ifdef ENCODER_B_PINS
#  undef ENCODER_B_PINS
#endif


#define ENCODER_A_PINS { GP6 }  // Invertire 5 con 6 in caso di rotazione invertita (dipende dall'encoder usato)
#define ENCODER_B_PINS { GP5 }
