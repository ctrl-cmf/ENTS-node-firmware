/**
 * @file teros54.h
 * @brief Drivers for reading measurements from Teros54 sensor
 * @date 2026-12-09
 */

#ifndef LIB_SDI12_INCLUDE_TEROS54_H_
#define LIB_SDI12_INCLUDE_TEROS54_H_

#include "sdi12.h"
#include "sensors.h"
#include "stm32_systime.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @ingroup sdi12
 * @defgroup teros54 Teros54
 * @brief Library for interfacing with Teros54 sensors
 *
 * This library is designed to read measurements from Teros54 soil moisture
 * profile probes. The probe measures volumetric water content and temperature
 * at four depths (15, 30, 45 and 60 cm).
 *
 * The aM! command returns eight values, which do not fit in a single SDI-12
 * data response. The first two depths are read with aD0! and the last two
 * depths with aD1!.
 *
 * Datasheet: https://metergroup.com/products/teros-54/
 *
 * Integrator guide (SDI-12 commands and responses, Table 2 and Table 10):
 * https://publications.metergroup.com/Integrator%20Guide/18512%20TEROS%2054%20Integrator%20Guide.pdf
 *
 * Examples:
 * - @ref example_teros54.c
 *
 * @{
 */

/** Number of measurement depths of the probe (15, 30, 45 and 60 cm) */
#define TEROS54_NUM_DEPTHS 4

/** Number of depths returned by each data command (aD0!, aD1!) */
#define TEROS54_DEPTHS_PER_RESPONSE 2

/** Number of data commands required to read all depths */
#define TEROS54_NUM_RESPONSES (TEROS54_NUM_DEPTHS / TEROS54_DEPTHS_PER_RESPONSE)

/**
 * Value the sensor outputs in place of a reading when it detects that the
 * measurement is compromised. The integrator guide calls it the sensor error
 * code.
 */
#define TEROS54_ERROR_VALUE (-9999.0)

/**
 * Size of the buffer for a data response. The SDI-12 specification limits the
 * data of a response to 35 characters, plus the address, <CR><LF> and a null
 * terminator.
 */
#define TEROS54_RESPONSE_SIZE 40

/**
 * Index 0 to 3 corresponds to the depths 15, 30, 45 and 60 cm.
 */
typedef struct {
  char addr;
  /** Calibrated volumetric water content, as reported by the sensor */
  double vwc[TEROS54_NUM_DEPTHS];
  /** Temperature in degrees Celsius */
  double temp[TEROS54_NUM_DEPTHS];
} Teros54Data;

/**
 * @brief Parse a data response from a Teros54 sensor
 *
 * The response is the output of one data command, with the format:
 * a+<VWC_Dx>[+-]<temp_Dx>+<VWC_Dy>[+-]<temp_Dy>
 *
 * The values of a response are stored starting at depth index @p first_depth.
 * The aD0! response holds the first two depths (@p first_depth = 0) and the
 * aD1! response holds the last two depths (@p first_depth = 2).
 *
 * Example values:
 * 0+0.312+22.4+0.298+21.9
 *
 * @param buffer Raw response string, without the trailing <CR><LF>
 * @param first_depth Index of the depth of the first value pair (0 to 3)
 * @param count Number of value pairs to parse
 * @param data Pointer to the data structure to store the measurement
 * @return SDI12Status
 */
SDI12Status Teros54ParseMeasurement(const char *buffer, uint8_t first_depth,
                                    uint8_t count, Teros54Data *data);

/**
 * @brief Read and parse a Teros54 measurement
 *
 * Sends aM!, waits for the service request and reads the aD0! and aD1!
 * responses.
 *
 * @param addr Address of the sensor
 * @param data Pointer to the data structure to store the measurement
 * @return SDI12Status
 */
SDI12Status Teros54GetMeasurement(char addr, Teros54Data *data);

/**
 * @brief Get measurement from Teros54 sensor
 *
 * Measures a Teros54 at the address given in the index of the sensor and
 * encodes it into serialized measurements. A value that the sensor reports as
 * the error code is not encoded.
 *
 * @param data Buffer to store measurement
 * @param ts Timestamp of measurement
 * @param idx Index of measurement
 * @param sensor Sensor configuration, index is the SDI-12 address
 * @return Length of measurement
 *
 * @see SensorsPrototypeMeasure
 *
 */
size_t Teros54Measure(uint8_t *data, SysTime_t ts, uint32_t idx,
                      EnabledSensorMultiple *sensor);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

#endif  // LIB_SDI12_INCLUDE_TEROS54_H_
