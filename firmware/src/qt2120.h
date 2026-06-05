/*
 * QT2120 Captive Touch Sensor
 * WebFreak001 <github.com/WebFreak001>
 */

#ifndef MP121_H
#define MP121_H

#include "hardware/i2c.h"

/** Bit is set if any keys are in detect */
#define QT2120_STATUS_BIT_TDET 0x01
/** Bit is set if time to acquire all key signals exceeds 16ms */
#define QT2120_STATUS_BIT_OVERFLOW 0x40
/** Bit is set during a calibration sequence */
#define QT2120_STATUS_BIT_CALIBRATE 0x80

/**
 * Initializes the QT2120 touch reading i2c chip, returns true if it was able to
 * be found (checked through i2c register at address 0 being 0x3E)
 */
bool qt2120_init(int num);
/** Reads out the status of the QT2120 chip (see QT2120_STATUS_BIT_* defines) */
uint8_t qt2120_status();
/** Touch status of keys 0 to 7 */
uint8_t qt2120_touched();
/** Touch status of keys 8 to 11 */
uint8_t qt2120_touched_ex();
/** Reads out the raw touch samples for each of the `num` keys */
void qt2120_raw(uint16_t *raw, int num);
/**
 * Configures sensitivity for each of the `num` keys. Higher number means more
 * sensitive.
 *
 * The `sense` parameter is a global adjustment, which is summed together with
 * the per-key `sense_keys` parameter. The total sensitive can not be over 9,
 * otherwise it's clamped to that. The sensitivity may go negative to make keys
 * less sensitive.
 */
void qt2120_sense(int8_t sense, int8_t *sense_keys, int num);
/**
 * Initiates a calibration sequence of the QT2120 chip. This usually takes less
 * than 230ms.
 */
void qt2120_calibrate();

#endif
