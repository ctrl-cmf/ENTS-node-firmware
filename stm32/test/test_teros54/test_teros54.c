/**
 * @file test_teros54.c
 * @brief Tests parsing of Teros54 SDI-12 data responses
 *
 * The responses are taken from the format in Table 2 of the integrator guide
 * https://publications.metergroup.com/Integrator%20Guide/18512%20TEROS%2054%20Integrator%20Guide.pdf
 * No sensor is required.
 */

#include <stdio.h>
#include <unity.h>

#include "board.h"
#include "gpio.h"
#include "main.h"
#include "teros54.h"
#include "usart.h"

/**
 * @brief Setup code that runs at the start of every test
 */
void setUp(void) {}

/**
 * @brief Tear down code that runs at the end of every test
 */
void tearDown(void) {}

void test_Teros54Parse_d0(void) {
  Teros54Data data = {};

  SDI12Status status = Teros54ParseMeasurement(
      "0+0.312+22.4+0.298+21.9", 0, TEROS54_DEPTHS_PER_RESPONSE, &data);

  TEST_ASSERT_EQUAL(SDI12_OK, status);
  TEST_ASSERT_EQUAL_CHAR('0', data.addr);
  TEST_ASSERT_EQUAL_DOUBLE(0.312, data.vwc[0]);
  TEST_ASSERT_EQUAL_DOUBLE(22.4, data.temp[0]);
  TEST_ASSERT_EQUAL_DOUBLE(0.298, data.vwc[1]);
  TEST_ASSERT_EQUAL_DOUBLE(21.9, data.temp[1]);
  // depths 3 and 4 are not touched
  TEST_ASSERT_EQUAL_DOUBLE(0.0, data.vwc[2]);
  TEST_ASSERT_EQUAL_DOUBLE(0.0, data.temp[3]);
}

void test_Teros54Parse_d1(void) {
  Teros54Data data = {};

  SDI12Status status = Teros54ParseMeasurement(
      "3+0.251+19.8+0.244+18.7", 2, TEROS54_DEPTHS_PER_RESPONSE, &data);

  TEST_ASSERT_EQUAL(SDI12_OK, status);
  TEST_ASSERT_EQUAL_CHAR('3', data.addr);
  TEST_ASSERT_EQUAL_DOUBLE(0.251, data.vwc[2]);
  TEST_ASSERT_EQUAL_DOUBLE(19.8, data.temp[2]);
  TEST_ASSERT_EQUAL_DOUBLE(0.244, data.vwc[3]);
  TEST_ASSERT_EQUAL_DOUBLE(18.7, data.temp[3]);
  // depths 1 and 2 are not touched
  TEST_ASSERT_EQUAL_DOUBLE(0.0, data.vwc[0]);
  TEST_ASSERT_EQUAL_DOUBLE(0.0, data.temp[1]);
}

void test_Teros54Parse_negative_temperature(void) {
  Teros54Data data = {};

  SDI12Status status = Teros54ParseMeasurement(
      "0+0.050-3.2+0.060-12.75", 0, TEROS54_DEPTHS_PER_RESPONSE, &data);

  TEST_ASSERT_EQUAL(SDI12_OK, status);
  TEST_ASSERT_EQUAL_DOUBLE(-3.2, data.temp[0]);
  TEST_ASSERT_EQUAL_DOUBLE(-12.75, data.temp[1]);
}

void test_Teros54Parse_error_code(void) {
  Teros54Data data = {};

  // the sensor outputs -9999 in place of a compromised reading
  SDI12Status status = Teros54ParseMeasurement(
      "0-9999-9999+0.298+21.9", 0, TEROS54_DEPTHS_PER_RESPONSE, &data);

  TEST_ASSERT_EQUAL(SDI12_OK, status);
  TEST_ASSERT_EQUAL_DOUBLE(TEROS54_ERROR_VALUE, data.vwc[0]);
  TEST_ASSERT_EQUAL_DOUBLE(TEROS54_ERROR_VALUE, data.temp[0]);
  TEST_ASSERT_EQUAL_DOUBLE(0.298, data.vwc[1]);
}

void test_Teros54Parse_all_depths(void) {
  Teros54Data data = {};

  // aC! and aR0! return all depths in a single response
  SDI12Status status =
      Teros54ParseMeasurement("0+0.312+22.4+0.298+21.9+0.251+19.8+0.244+18.7",
                              0, TEROS54_NUM_DEPTHS, &data);

  TEST_ASSERT_EQUAL(SDI12_OK, status);
  TEST_ASSERT_EQUAL_DOUBLE(0.312, data.vwc[0]);
  TEST_ASSERT_EQUAL_DOUBLE(0.244, data.vwc[3]);
  TEST_ASSERT_EQUAL_DOUBLE(18.7, data.temp[3]);
}

void test_Teros54Parse_truncated(void) {
  Teros54Data data = {};
  data.vwc[0] = 1.0;

  // last pair is missing
  SDI12Status status = Teros54ParseMeasurement(
      "0+0.312+22.4+0.298", 0, TEROS54_DEPTHS_PER_RESPONSE, &data);

  TEST_ASSERT_EQUAL(SDI12_PARSING_ERROR, status);
  // output is not modified by a failed parse
  TEST_ASSERT_EQUAL_DOUBLE(1.0, data.vwc[0]);
}

void test_Teros54Parse_malformed(void) {
  Teros54Data data = {};

  // empty response
  TEST_ASSERT_EQUAL(SDI12_PARSING_ERROR,
                    Teros54ParseMeasurement("", 0, 2, &data));
  // address only
  TEST_ASSERT_EQUAL(SDI12_PARSING_ERROR,
                    Teros54ParseMeasurement("0", 0, 2, &data));
  // missing sign
  TEST_ASSERT_EQUAL(
      SDI12_PARSING_ERROR,
      Teros54ParseMeasurement("00.312+22.4+0.298+21.9", 0, 2, &data));
  // garbage
  TEST_ASSERT_EQUAL(SDI12_PARSING_ERROR,
                    Teros54ParseMeasurement("0+abc+def+ghi+jkl", 0, 2, &data));
}

void test_Teros54Parse_depth_out_of_range(void) {
  Teros54Data data = {};

  TEST_ASSERT_EQUAL(
      SDI12_PARSING_ERROR,
      Teros54ParseMeasurement("0+0.312+22.4+0.298+21.9", 3, 2, &data));
}

/**
 * @brief Entry point for the Teros54 test
 * @retval int
 */
int main(void) {
  /* Reset of all peripherals, Initializes the Flash interface and the Systick.
   */
  HAL_Init();

  /* Configure the system clock */
  SystemClock_Config();

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();

  // wait for UART
  WaitForSerial();

  // Unit testing
  UNITY_BEGIN();

  RUN_TEST(test_Teros54Parse_d0);
  RUN_TEST(test_Teros54Parse_d1);
  RUN_TEST(test_Teros54Parse_negative_temperature);
  RUN_TEST(test_Teros54Parse_error_code);
  RUN_TEST(test_Teros54Parse_all_depths);
  RUN_TEST(test_Teros54Parse_truncated);
  RUN_TEST(test_Teros54Parse_malformed);
  RUN_TEST(test_Teros54Parse_depth_out_of_range);

  UNITY_END();
}
