#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"

// ===== Pines Waveshare Pico-OLED-1.3 (SH1107) =====
#define OLED_SPI   spi1
#define PIN_SCK    10
#define PIN_MOSI   11
#define PIN_CS     9
#define PIN_DC     8
#define PIN_RST    12

static inline void cs_select(void)   { gpio_put(PIN_CS, 0); }
static inline void cs_deselect(void) { gpio_put(PIN_CS, 1); }

static void oled_write_cmd(uint8_t cmd) {
    gpio_put(PIN_DC, 1); // command
    cs_select();
    spi_write_blocking(OLED_SPI, &cmd, 1);
    cs_deselect();
}

static void oled_write_data(const uint8_t *data, size_t len) {
    gpio_put(PIN_DC, 1); // data
    cs_select();
    spi_write_blocking(OLED_SPI, data, len);
    cs_deselect();
}

static void oled_reset(void) {
    gpio_put(PIN_RST, 0);
    sleep_ms(20);
    gpio_put(PIN_RST, 1);
    sleep_ms(50);
}

// SH1107 suele usar direccionamiento por páginas (8 páginas para 64px alto).
// Este init es una base razonable para 128x64 en modo SPI.
static void sh1107_init_128x64(void) {
    oled_reset();

    oled_write_cmd(0xAE); // Display OFF

    // Set Display Clock Divide Ratio/Oscillator Frequency
    oled_write_cmd(0xD5); oled_write_cmd(0x80);

    // Set Multiplex Ratio (128-1)
    oled_write_cmd(0xA8); oled_write_cmd(0x7F);

    // Set Display Offset
    oled_write_cmd(0xD3); oled_write_cmd(0x00);

    // Set Start Line
    oled_write_cmd(0x40);

    // Set Segment Re-map (A0/A1) - prueba A1 si sale espejado
    oled_write_cmd(0xA1);

    // Set COM Output Scan Direction (C0/C8) - prueba C8 si sale invertido vertical
    oled_write_cmd(0xC8);

    // Set COM Pins hardware configuration (varía por panel; 0x12 es común en 128x64)
    oled_write_cmd(0xDA); oled_write_cmd(0x12);

    // Set Contrast
    oled_write_cmd(0x81); oled_write_cmd(0x7F);

    // Set Pre-charge Period
    oled_write_cmd(0xD9); oled_write_cmd(0x22);

    // Set VCOMH Deselect Level
    oled_write_cmd(0xDB); oled_write_cmd(0x20);

    // Normal display (A6) / Inverse (A7)
    oled_write_cmd(0xA6);

    // Entire display ON follows RAM (A4)  / Entire display ON (A5)
    oled_write_cmd(0xA4);

    // Charge pump / regulator settings:
    // SH1107 suele manejar esto interno dependiendo del módulo; algunos usan 0x8D/0x14 (SSD1306)
    // Si tu display NO prende con este init, probamos habilitar/ajustar “power control” específico del SH1107.
    // (lo dejamos limpio por ahora).

    oled_write_cmd(0xAF); // Display ON
}

// Test “All Pixels On” (independiente de RAM)
static void oled_all_pixels_on(bool on) {
    oled_write_cmd(on ? 0xA5 : 0xA4);
}

int main() {
    stdio_init_all();
    sleep_ms(1200);
    printf("axfer-io: SH1107 SPI minimal test (Waveshare Pico-OLED-1.3)\n");

    // GPIO
    gpio_init(PIN_CS);  gpio_set_dir(PIN_CS, GPIO_OUT);  gpio_put(PIN_CS, 1);
    gpio_init(PIN_DC);  gpio_set_dir(PIN_DC, GPIO_OUT);  gpio_put(PIN_DC, 0);
    gpio_init(PIN_RST); gpio_set_dir(PIN_RST, GPIO_OUT); gpio_put(PIN_RST, 1);

    // SPI init (SPI1 con GP10/11)
    spi_init(OLED_SPI, 8 * 1000 * 1000); // 8 MHz (si falla, baja a 1 MHz)
    gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);

    // Modo SPI típico: MODE0 (CPOL=0, CPHA=0)
    spi_set_format(OLED_SPI, 8, SPI_CPOL_0, SPI_CPHA_0, SPI_MSB_FIRST);

    printf("Init...\n");
    sh1107_init_128x64();

    while (true) {
        printf("ALL PIXELS ON\n");
        oled_all_pixels_on(true);
        sleep_ms(800);

        printf("ALL PIXELS OFF (resume)\n");
        oled_all_pixels_on(false);
        sleep_ms(800);
    }
}
