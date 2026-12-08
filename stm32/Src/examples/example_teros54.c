/**
 * @example example_teros54.c
 *
 * Prints teros54 measurements over serial.
 *
 * Connect a Teros54 with SDI-12 address '0' to the SDI-12 port. The output
 * shows the volumetric water content and temperature at each depth, for
 * example:
 *
 * @code
 * Status code: 0
 * 15 cm: vwc 0.312, temp 22.400
 * 30 cm: vwc 0.298, temp 21.900
 * 45 cm: vwc 0.251, temp 19.800
 * 60 cm: vwc 0.244, temp 18.700
 * @endcode
 *
 * @date 2026-12-09
 */

// stdlib includes
#include <stdio.h>
#include <stdlib.h>

// system includes
#include "adc.h"
#include "app_lorawan.h"
#include "board.h"
#include "dma.h"
#include "gpio.h"
#include "i2c.h"
#include "sys_app.h"
#include "usart.h"

// user includes
#include "sdi12.h"
#include "teros54.h"

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {
  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART2_UART_Init();
  MX_LPUART1_UART_Init();
  MX_I2C1_Init();

  SystemApp_Init();
  /* USER CODE BEGIN 2 */

  // Print the compilation time at startup
  APP_LOG(TS_OFF, VLEVEL_M, "Example teros54, compiled on %s %s\r\n", __DATE__,
          __TIME__);

  // depth of each measurement in centimeters
  const int depths[TEROS54_NUM_DEPTHS] = {15, 30, 45, 60};

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1) {
    Teros54Data data = {};
    SDI12Status status = SDI12_OK;
    status = Teros54GetMeasurement('0', &data);

    APP_PRINTF("Status code: %d\r\n", status);

    if (status == SDI12_OK) {
      for (int i = 0; i < TEROS54_NUM_DEPTHS; i++) {
        char print_buffer[256];
        snprintf(print_buffer, sizeof(print_buffer),
                 "%d cm: vwc %.3f, temp %.3f\r\n", depths[i], data.vwc[i],
                 data.temp[i]);
        APP_PRINTF("%s", print_buffer);
      }
    }

    // Sleep
    for (int i = 0; i <= 4000000; i++) {
      asm("nop");
    }
  }
}
