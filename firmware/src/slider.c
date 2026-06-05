/*
 * Chu Pico Silder Keys
 * WHowe <github.com/whowechina>
 * 
 * MPR121 CapSense based Keys
 */

#include "slider.h"

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "board_defs.h"

#include "config.h"

#define USE_MPR121 0

#if USE_MPR121
#include "mpr121.h"
#define MPR121_ADDR 0x5A
#else
#include "qt2120.h"
#include "i2c_hub.h"
#endif

static uint16_t readout[32];
static uint16_t touch[4];
static unsigned touch_count[32];
static bool present[4];

void slider_sensor_init()
{
#if USE_MPR121
    for (int m = 0; m < 4; m++) {
        present[m] = mpr121_init(MPR121_ADDR + m);
    }
#else
    i2c_hub_init();
    sleep_ms(15); // datasheet: wait 15ms after power-up

    for (int m = 0; m < 4; m++) {
        i2c_select(I2C_PORT, 1 << m);
        present[m] = qt2120_init(8);
    }
#endif
    slider_update_config();
}

void slider_init()
{
    i2c_init(I2C_PORT, I2C_FREQ);
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);

    slider_sensor_init();
}

const char *slider_sensor_status()
{
    static char strbuf[72];
#if USE_MPR121
    snprintf(strbuf, sizeof(strbuf), "Sensors: %02X:%s %02X:%s %02X:%s %02X:%s",
             MPR121_ADDR, present[0] ? "OK" : "ERR",
             MPR121_ADDR + 1, present[1] ? "OK" : "ERR",
             MPR121_ADDR + 2, present[2] ? "OK" : "ERR",
             MPR121_ADDR + 3, present[3] ? "OK" : "ERR");
#else
    uint8_t ptr = 0;
    ptr += snprintf(strbuf + ptr, sizeof(strbuf) - ptr, "Sensors:");
    for (int m = 0; m < 4; m++) {
        strbuf[ptr++] = '\n';
        strbuf[ptr++] = '\t';
        strbuf[ptr++] = '0' + m;
        strbuf[ptr++] = ':';
        if (present[m]) {
            i2c_select(I2C_PORT, 1 << m);
            uint8_t status = qt2120_status();
            if (status & QT2120_STATUS_BIT_CALIBRATE)
                ptr += snprintf(strbuf + ptr, sizeof(strbuf) - ptr, "CALIBR");
            else
                ptr += snprintf(strbuf + ptr, sizeof(strbuf) - ptr, "OK");

            if (status & (QT2120_STATUS_BIT_TDET | QT2120_STATUS_BIT_OVERFLOW)) {
                strbuf[ptr++] = '[';
                if (status & QT2120_STATUS_BIT_TDET)
                    strbuf[ptr++] = 'P';
                if (status & QT2120_STATUS_BIT_OVERFLOW)
                    strbuf[ptr++] = 'O';
                strbuf[ptr++] = ']';
            }
            strbuf[ptr++] = ' ';
        } else {
            ptr += snprintf(strbuf + ptr, sizeof(strbuf) - ptr, "ERR");
        }
    }
    strbuf[ptr++] = '\0';
#endif
    return strbuf;
}

void slider_update()
{
    static uint16_t last_touched[4];

#if USE_MPR121
    touch[0] = mpr121_touched(MPR121_ADDR);
    touch[1] = mpr121_touched(MPR121_ADDR + 1);
    touch[2] = mpr121_touched(MPR121_ADDR + 2);
    touch[3] = mpr121_touched(MPR121_ADDR + 3);
#else
    for (int m = 0; m < 4; m++) {
        i2c_select(I2C_PORT, 1 << m);
        touch[m] = (uint16_t) qt2120_touched();
    }
#endif

    for (int m = 0; m < 4; m++) {
        uint16_t just_touched = touch[m] & ~last_touched[m];
        last_touched[m] = touch[m];
        for (int i = 0; i < 8; i++) {
            if (just_touched & (1 << i)) {
                touch_count[m * 8 + i]++;
            }
        }
    }
}

const uint16_t *slider_raw()
{
#if USE_MPR121
    mpr121_raw(MPR121_ADDR, readout, 8);
    mpr121_raw(MPR121_ADDR + 1, readout + 8, 8);
    mpr121_raw(MPR121_ADDR + 2, readout + 16, 8);
    mpr121_raw(MPR121_ADDR + 3, readout + 24, 8);
#else
    i2c_select(I2C_PORT, 1 << 0);
    qt2120_raw(readout, 8);
    i2c_select(I2C_PORT, 1 << 1);
    qt2120_raw(readout + 8, 8);
    i2c_select(I2C_PORT, 1 << 2);
    qt2120_raw(readout + 16, 8);
    i2c_select(I2C_PORT, 1 << 3);
    qt2120_raw(readout + 24, 8);
#endif
    return readout;
}

bool slider_touched(unsigned key)
{
    if (key >= 32) {
        return 0;
    }
    return touch[key / 8] & (1 << (key % 8));
}

unsigned slider_count(unsigned key)
{
    if (key >= 32) {
        return 0;
    }
    return touch_count[key];
}

void slider_reset_stat()
{
    memset(touch_count, 0, sizeof(touch_count));
}

void slider_update_config()
{
    for (int m = 0; m < 4; m++) {
#if USE_MPR121
        mpr121_debounce(MPR121_ADDR + m, chu_cfg->sense.debounce_touch,
                                         chu_cfg->sense.debounce_release);
        mpr121_sense(MPR121_ADDR + m, chu_cfg->sense.global,
                                      chu_cfg->sense.keys + m * 8);
        mpr121_filter(MPR121_ADDR + m, chu_cfg->sense.filter >> 6,
                                       (chu_cfg->sense.filter >> 4) & 0x03,
                                       chu_cfg->sense.filter & 0x07);
#else
        i2c_select(I2C_PORT, 1 << m);
        qt2120_sense(chu_cfg->sense.global,
                     chu_cfg->sense.keys + m * 8,
                    8);
        qt2120_calibrate();
#endif
    }
}
