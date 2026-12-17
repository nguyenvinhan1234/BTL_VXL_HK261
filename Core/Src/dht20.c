/*
 * dht20.c
 *
 * DHT20 (Aosong, AHT20 core) over I2C1. Datasheet sequence:
 *   1. >= 100 ms after power-up, read status (0x71); if (status & 0x18) != 0x18,
 *      initialise registers 0x1B, 0x1C, 0x1E.
 *   2. Send 0xAC 0x33 0x00 to start a measurement.
 *   3. Wait >= 80 ms, read 7 bytes: status, 5 data bytes, CRC-8.
 *   4. RH[%] = S_RH / 2^20 * 100,  T[°C] = S_T / 2^20 * 200 - 50.
 */

#include "dht20.h"
#include "scheduler.h"
#include "main.h"

extern I2C_HandleTypeDef hi2c1;

#define DHT20_ADDR              (0x38 << 1)
#define DHT20_I2C_TIMEOUT_MS    10
#define DHT20_CMD_STATUS        0x71
#define DHT20_STATUS_BUSY       0x80
#define DHT20_STATUS_INIT_MASK  0x18
#define DHT20_POWERUP_MS        100

static int16_t  dht20_temp_x10 = 0;
static uint16_t dht20_humi_x10 = 0;
static uint8_t  dht20_valid = 0;

static uint8_t dht20_read_status(uint8_t *status) {
	uint8_t cmd = DHT20_CMD_STATUS;

	if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, &cmd, 1, DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
		return 0;
	}
	return HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, status, 1, DHT20_I2C_TIMEOUT_MS) == HAL_OK;
}

/* Register reset routine from the datasheet (only needed if the status bits are not set) */
static void dht20_reset_register(uint8_t reg) {
	uint8_t buf[3] = { reg, 0x00, 0x00 };

	HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, buf, 3, DHT20_I2C_TIMEOUT_MS);
	HAL_Delay(5);
	HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, buf, 3, DHT20_I2C_TIMEOUT_MS);
	HAL_Delay(10);
	buf[0] = 0xB0 | reg;
	HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, buf, 3, DHT20_I2C_TIMEOUT_MS);
}

/* CRC-8, polynomial 0x31, initial value 0xFF (datasheet) */
static uint8_t dht20_crc8(const uint8_t *data, uint8_t len) {
	uint8_t crc = 0xFF;

	for (uint8_t i = 0; i < len; i++) {
		crc ^= data[i];
		for (uint8_t b = 0; b < 8; b++) {
			crc = (crc & 0x80) ? (uint8_t) ((crc << 1) ^ 0x31) : (uint8_t) (crc << 1);
		}
	}
	return crc;
}

void dht20_init(void) {
	uint8_t status = 0;

	/* Runs once at start-up, before the scheduler starts: a short blocking wait is acceptable */
	HAL_Delay(DHT20_POWERUP_MS);
	if (dht20_read_status(&status) && (status & DHT20_STATUS_INIT_MASK) != DHT20_STATUS_INIT_MASK) {
		dht20_reset_register(0x1B);
		dht20_reset_register(0x1C);
		dht20_reset_register(0x1E);
	}
}

void dht20_trigger_task(void) {
	uint8_t cmd[3] = { 0xAC, 0x33, 0x00 };

	if (HAL_I2C_Master_Transmit(&hi2c1, DHT20_ADDR, cmd, 3, DHT20_I2C_TIMEOUT_MS) == HAL_OK) {
		/* read the result once, later: one-shot task (Period = 0) */
		SCH_Add_Task(dht20_read_task, DHT20_MEASURE_TIME_MS / SCH_TICK_MS, 0);
	}
}

void dht20_read_task(void) {
	uint8_t d[7];

	if (HAL_I2C_Master_Receive(&hi2c1, DHT20_ADDR, d, sizeof(d), DHT20_I2C_TIMEOUT_MS) != HAL_OK) {
		return;
	}
	if ((d[0] & DHT20_STATUS_BUSY) != 0 || dht20_crc8(d, 6) != d[6]) {
		return;     /* keep the previous value */
	}

	uint32_t raw_h = ((uint32_t) d[1] << 12) | ((uint32_t) d[2] << 4) | (d[3] >> 4);
	uint32_t raw_t = (((uint32_t) d[3] & 0x0F) << 16) | ((uint32_t) d[4] << 8) | d[5];

	dht20_humi_x10 = (uint16_t) ((raw_h * 1000UL) >> 20);
	dht20_temp_x10 = (int16_t) ((int32_t) ((raw_t * 2000UL) >> 20) - 500);
	dht20_valid = 1;
}

uint8_t dht20_is_valid(void) {
	return dht20_valid;
}

int16_t dht20_get_temp_x10(void) {
	return dht20_temp_x10;
}

uint16_t dht20_get_humi_x10(void) {
	return dht20_humi_x10;
}
