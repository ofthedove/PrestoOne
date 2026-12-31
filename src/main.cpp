#include "libraries/pico_graphics/pico_graphics.hpp"
#include "libraries/pico_vector/pico_vector.hpp"
#include "drivers/st7701/st7701.hpp"

#include "ff.h"

#include "pico/multicore.h"
#include "pico/sync.h"

#include "hardware/dma.h"

using namespace pimoroni;

FATFS fs;
FIL fil;
FIL audio_file;
FRESULT fr;

#define FRAME_WIDTH 240
#define FRAME_HEIGHT 240
static const uint BACKLIGHT = 45;
static const uint LCD_CLK = 26;
static const uint LCD_CS = 28;
static const uint LCD_DAT = 27;
static const uint LCD_DC = -1;
static const uint LCD_D0 = 1;

uint16_t back_buffer[FRAME_WIDTH * FRAME_HEIGHT];
// uint16_t front_buffer[FRAME_WIDTH * FRAME_HEIGHT];

ST7701* presto;
PicoGraphics_PenRGB565* display;
PicoVector *vector;

void draw_gradient(PicoGraphics *display, uint16_t offset) {
    for (int i = 0; i < 240; i++) {
        uint16_t hue = (i + offset) % 240;
        display->set_pen(display->create_pen_hsv((float)hue / 240.0f, 1.0f, 1.0f));
        display->rectangle({0, i, 240, 1});
    }
}

int main() {
    set_sys_clock_khz(240000, true);
    stdio_init_all();

    gpio_init(LCD_CS);
    gpio_put(LCD_CS, 1);
    gpio_set_dir(LCD_CS, 1);

    int16_t timeoutMs = 10000;
    while (!stdio_usb_connected()) {
        sleep_ms(100);
        timeoutMs -= 100;
        if (timeoutMs <= 0) {
            break;
        }
    }

    printf("Hello\n");

    // fr = f_mount(&fs, "", 1);
    // if (fr != FR_OK) {
    //   printf("Failed to mount SD card, error: %d\n", fr);
    //   return 0;
    // }

    printf("SD card mounted!");

    presto = new ST7701(FRAME_WIDTH, FRAME_HEIGHT, ROTATE_0, SPIPins{spi1, LCD_CS, LCD_CLK, LCD_DAT, PIN_UNUSED, LCD_DC, BACKLIGHT}, back_buffer);
    display = new PicoGraphics_PenRGB565(FRAME_WIDTH, FRAME_HEIGHT, back_buffer, 1);
    vector = new PicoVector(display);

    printf("Init: ...");
    presto->init();
    printf("Init: OK\n");

    printf("Font: ...");
    // if(vector->set_font("/marker-high.af", 30)) {
    //   printf("Font: OK\n");
    // } else {
    //   printf("Font: Fail!\n");
    // }

    sleep_ms(1000);

    pp_mat3_t t = pp_mat3_identity();
    pp_mat3_translate(&t, 50, 50);

    uint32_t lastGradientTime = millis();
    uint16_t gradientOffset = 0;
    while (true) {

        if (millis() - lastGradientTime >= 33) {
            presto->wait_for_vsync();
            // display->set_pen(0);
            // display->clear();

            draw_gradient(display, gradientOffset);
            gradientOffset += 1;
            lastGradientTime = millis();

            display->set_pen(0);
        }

        // vector->text("Hello World, how are you today?", 240, 240, &t);
        // display->text("Hello", {30, 30}, 240);
        // presto->update(display);
    }
}