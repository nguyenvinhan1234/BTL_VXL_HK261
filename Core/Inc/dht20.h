/*
 * dht20.h
 *
 * DHT20 temperature / humidity sensor on I2C1 (address 0x38).
 * Measurement is split into two scheduler tasks so nothing blocks:
 *   dht20_trigger_task (periodic)  -> sends the measure command
 *   dht20_read_task    (one-shot, added by the trigger task) -> reads and converts
 */

#ifndef INC_DHT20_H_
#define INC_DHT20_H_

#include <stdint.h>

#define DHT20_PERIOD_MS        2000    /* one measurement every 2 s */
#define DHT20_MEASURE_TIME_MS  100     /* datasheet: result ready after >= 80 ms */

/* Call once after power-up (sensor needs 100 ms after VDD) */
void dht20_init(void);

/* Scheduler task, period DHT20_PERIOD_MS */
void dht20_trigger_task(void);

/* One-shot scheduler task, DHT20_MEASURE_TIME_MS after the trigger */
void dht20_read_task(void);

/* 1 once a valid measurement has been read */
uint8_t dht20_is_valid(void);

/* Temperature in 0.1 °C, humidity in 0.1 %RH */
int16_t dht20_get_temp_x10(void);
uint16_t dht20_get_humi_x10(void);

#endif /* INC_DHT20_H_ */
