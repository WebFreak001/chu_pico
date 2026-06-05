/*
 * QT2120 Captive Touch Sensor
 * WebFreak001 <github.com/WebFreak001>
 */

#include "hardware/gpio.h"
#include "hardware/i2c.h"

#include "board_defs.h"
#include "qt2120.h"

#define DEBUG(...)               \
    {                            \
        if (0)                   \
            printf(__VA_ARGS__); \
    }

#define TOUCH_THRESHOLD_BASE 22

#define IO_TIMEOUT_US 1000
#define QT2120_ADDR 0x1C

#define QT2120_REG_CHIP_ID 0x00
#define QT2120_REG_FW_VERSION 0x01
#define QT2120_REG_DET_STATUS 0x02
#define QT2120_REG_KEY_STATUS_0 0x03
#define QT2120_REG_CALIBRATE 0x06
#define QT2120_REG_RESET 0x07
#define QT2120_REG_LP_MODE 0x08
#define QT2120_REG_TTD 0x09
#define QT2120_REG_ATD 0x0A
#define QT2120_REG_DI 0x0B
#define QT2120_REG_TRD 0x0C
#define QT2120_REG_DHT 0x0D
#define QT2120_REG_SLIDER_OPTIONS 0x0E
#define QT2120_REG_CHARGE_TIME 0x0F
#define QT2120_REG_THRESHOLDS_0 0x10
#define QT2120_REG_KEY_CTRL_0 0x1C
#define QT2120_REG_KEY_PULSE_SCALE_0 0x28
#define QT2120_REG_KEY_SIGNAL_0 0x34

void qt2120_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    i2c_write_blocking_until(I2C_PORT, QT2120_ADDR, &buf[0], 2, false,
                             time_us_64() + IO_TIMEOUT_US);
}

uint8_t qt2120_read_reg(uint8_t reg)
{
    i2c_write_blocking_until(I2C_PORT, QT2120_ADDR, &reg, 1, true,
                             time_us_64() + IO_TIMEOUT_US);
    uint8_t val;
    i2c_read_blocking(I2C_PORT, QT2120_ADDR, &val, 1, false);
    return val;
}

bool qt2120_init(int num)
{
    uint8_t id = qt2120_read_reg(QT2120_REG_CHIP_ID);
    if (id != 0x3E)
        return false;

    // Setting configuration, see datasheet section 5.9 (Address 8) and following:
    qt2120_write_reg(QT2120_REG_LP_MODE, 1); // low power mode: 16 ms is fastest we can do
    qt2120_write_reg(QT2120_REG_TTD, 20); //20);    // Drift toward touch = ~3.2s
    qt2120_write_reg(QT2120_REG_ATD, 5); //5);     // Drift away from touch = ~0.8s
    qt2120_write_reg(QT2120_REG_DI, 2);      // * 16ms => basically response time
    qt2120_write_reg(QT2120_REG_TRD, 20);   // * 16ms => touch recalibration delay
    qt2120_write_reg(QT2120_REG_DHT, 10);     // Drift hold time disabled
    // no slider/wheel support (QT2120_REG_SLIDER_OPTIONS)
    qt2120_write_reg(QT2120_REG_CHARGE_TIME, 3); // * 1us => extra charge time

    // bit0 = EN (0 = enabled as touch), bit3 = GPO, bit4 = Guard, bits1–2 = AKS group
    for (uint8_t i = 0; i < num; i++)
    {
        qt2120_write_reg(QT2120_REG_KEY_CTRL_0 + i, 0x00);
    }

    for (uint8_t i = 0; i < num; i++)
    {
        qt2120_write_reg(QT2120_REG_KEY_PULSE_SCALE_0 + i, 0x41); //0x21);
    }

    return true;
}

uint8_t qt2120_status()
{
    return qt2120_read_reg(QT2120_REG_DET_STATUS);
}

uint8_t qt2120_touched()
{
    return qt2120_read_reg(QT2120_REG_KEY_STATUS_0);
}

uint8_t qt2120_touched_ex()
{
    return qt2120_read_reg(QT2120_REG_KEY_STATUS_0 + 1);
}

void qt2120_raw(uint16_t *raw, int num)
{
    for (uint8_t i = 0; i < num; i++)
    {
        uint8_t msb = qt2120_read_reg(QT2120_REG_KEY_SIGNAL_0 + i * 2);
        uint8_t lsb = qt2120_read_reg(QT2120_REG_KEY_SIGNAL_0 + i * 2 + 1);
        raw[i] = (msb << 8 | lsb);
    }
}

void qt2120_sense(int8_t sense, int8_t *sense_keys, int num)
{
    for (uint8_t i = 0; i < num; i++)
    {
        int16_t samples = TOUCH_THRESHOLD_BASE - sense - sense_keys[i];
        if (samples < 1)
            samples = 1;
        else if (samples > 255)
            samples = 255;

        qt2120_write_reg(QT2120_REG_THRESHOLDS_0 + i, (uint8_t)samples);
    }
}

void qt2120_calibrate()
{
    qt2120_write_reg(QT2120_REG_CALIBRATE, 0x01);
}
