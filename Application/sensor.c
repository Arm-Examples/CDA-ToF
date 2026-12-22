#include "stm32_hal.h"
#include "mx_i2c1.h"
#include "cmsis_os2.h"
#include "vl53l7cx_api.h"

static VL53L7CX_Configuration sensor;
VL53L7CX_ResultsData sensor_results;
volatile uint32_t sensor_stage, sensor_error, sensor_frames;
extern void stream_submit(const VL53L7CX_ResultsData *r);

/* RTX owns SysTick. Its 1 kHz tick also supplies millisecond timeouts to HAL and the sensor driver. */
uint32_t HAL_GetTick(void) { return osKernelGetTickCount(); }
uint32_t uwTickPrio = 15U;
hal_status_t HAL_InitTick(hal_tick_freq_t freq, uint32_t priority) {
  (void)freq; uwTickPrio = priority; return HAL_OK;
}
static int32_t ticks(void) { return (int32_t)HAL_GetTick(); }
static int32_t read_sensor(uint16_t addr, uint16_t reg, uint8_t *data, uint16_t size) {
  return HAL_I2C_MASTER_MemRead(mx_i2c1_i2c_gethandle(), addr, reg,
      HAL_I2C_MEM_ADDR_16BIT, data, size, 1000) == HAL_OK ? 0 : -1;
}
static int32_t write_sensor(uint16_t addr, uint16_t reg, uint8_t *data, uint16_t size) {
  /* Split firmware uploads into consecutive register writes, advancing both addresses. */
  while (size) {
    uint16_t n = size > 256 ? 256 : size;
    if (HAL_I2C_MASTER_MemWrite(mx_i2c1_i2c_gethandle(), addr, reg,
        HAL_I2C_MEM_ADDR_16BIT, data, n, 1000) != HAL_OK) return -1;
    size -= n; reg += n; data += n;
  }
  return 0;
}
/* Replace the vendor busy-wait with an RTX5 delay. */
uint8_t VL53L7CX_WaitMs(VL53L7CX_Platform *p, uint32_t ms) {
  (void)p; osDelay(ms ? ms : 1); return 0;
}
int sensor_start(void) {
  sensor_stage = 1;
  HAL_RCC_GPIOB_EnableClock();
  hal_gpio_config_t gpio = {.mode=HAL_GPIO_MODE_OUTPUT,
    .output_type=HAL_GPIO_OUTPUT_PUSHPULL, .pull=HAL_GPIO_PULL_NO,
    .speed=HAL_GPIO_SPEED_FREQ_LOW};
  HAL_GPIO_Init(HAL_GPIOB, HAL_GPIO_PIN_0 | HAL_GPIO_PIN_3 | HAL_GPIO_PIN_4, &gpio);
  /* Hold I2C reset low (PB3) and raise power enable (PB0) and LPn (PB4). */
  HAL_GPIO_WritePin(HAL_GPIOB, HAL_GPIO_PIN_3, HAL_GPIO_PIN_RESET);
  HAL_GPIO_WritePin(HAL_GPIOB, HAL_GPIO_PIN_0 | HAL_GPIO_PIN_4, HAL_GPIO_PIN_SET);
  osDelay(20);
  if (!mx_i2c1_i2c_init()) return -1;
  sensor.platform.address = 0x52;  /* HAL expects the 7-bit address 0x29 shifted left by one. */
  sensor.platform.Read = read_sensor;
  sensor.platform.Write = write_sensor;
  sensor.platform.GetTick = ticks;
  sensor_stage = 2;
  uint8_t alive=0;
  sensor_error = vl53l7cx_is_alive(&sensor, &alive);
  if (sensor_error || !alive) return -2;
  sensor_stage = 3;
  sensor_error = vl53l7cx_init(&sensor);
  if (sensor_error) return -3;
  sensor_stage = 4;
  sensor_error = vl53l7cx_set_resolution(&sensor, VL53L7CX_RESOLUTION_8X8);
  sensor_error |= vl53l7cx_set_ranging_frequency_hz(&sensor, 10);
  /* Continuous ranging improves sensitivity to weak returns at the cost of power. */
  sensor_error |= vl53l7cx_set_ranging_mode(&sensor, VL53L7CX_RANGING_MODE_CONTINUOUS);
  if (sensor_error) return -4;
  sensor_error = vl53l7cx_start_ranging(&sensor);
  if (sensor_error) return -4;
  sensor_stage = 5;
  return 0;
}
int sensor_poll(void) {
  uint8_t ready=0;
  sensor_error=vl53l7cx_check_data_ready(&sensor, &ready);
  if (sensor_error || !ready) return 0;
  sensor_error=vl53l7cx_get_ranging_data(&sensor, &sensor_results);
  if (sensor_error) return 0;
  sensor_frames++;
  stream_submit(&sensor_results);
  return 1;
}
