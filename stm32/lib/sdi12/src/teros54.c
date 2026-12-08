#include "teros54.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#include "sensor.h"
#include "sensors.h"
#include "userConfig.h"

// Time to wait for the service request, in milliseconds. The measurement of
// four depths takes 500 ms minimum and 800 ms maximum according to the
// integrator guide.
static const uint16_t kMeasureTimeoutMillis = 2000;

// Time to wait for a data response, in milliseconds
static const uint16_t kDataTimeoutMillis = 1000;

SDI12Status Teros54ParseMeasurement(const char *buffer, uint8_t first_depth,
                                    uint8_t count, Teros54Data *data) {
  if (first_depth + count > TEROS54_NUM_DEPTHS || buffer[0] == '\0') {
    return SDI12_PARSING_ERROR;
  }

  // parse into a local copy so a bad response leaves the output unchanged
  double vwc[TEROS54_NUM_DEPTHS] = {};
  double temp[TEROS54_NUM_DEPTHS] = {};

  // the first character is the address, followed by the value pairs. Every
  // value starts with a sign in the SDI-12 response.
  const char *pos = buffer + 1;
  for (uint8_t i = 0; i < count; i++) {
    char *end = NULL;

    if (*pos != '+' && *pos != '-') {
      return SDI12_PARSING_ERROR;
    }
    vwc[i] = strtod(pos, &end);
    if (end == pos || !isfinite(vwc[i])) {
      return SDI12_PARSING_ERROR;
    }
    pos = end;

    if (*pos != '+' && *pos != '-') {
      return SDI12_PARSING_ERROR;
    }
    temp[i] = strtod(pos, &end);
    if (end == pos || !isfinite(temp[i])) {
      return SDI12_PARSING_ERROR;
    }
    pos = end;
  }

  // assign data to struct
  data->addr = buffer[0];
  for (uint8_t i = 0; i < count; i++) {
    data->vwc[first_depth + i] = vwc[i];
    data->temp[first_depth + i] = temp[i];
  }

  return SDI12_OK;
}

SDI12Status Teros54GetMeasurement(char addr, Teros54Data *data) {
  // buffer to store a data response
  char buffer[TEROS54_RESPONSE_SIZE];

  // status messages
  SDI12Status status = SDI12_OK;

  // start the measurement and wait for the service request
  SDI12_Measure_TypeDef measurement_info;
  status = SDI12StartMeasurement((uint8_t)addr, &measurement_info,
                                 kMeasureTimeoutMillis);
  if (status != SDI12_OK) {
    return status;
  }

  // The two depths per response do not fit all four depths in one response,
  // read aD0! for depths 1 and 2, and aD1! for depths 3 and 4.
  for (uint8_t i = 0; i < TEROS54_NUM_RESPONSES; i++) {
    status = SDI12GetData((uint8_t)addr, i, buffer, sizeof(buffer),
                          kDataTimeoutMillis);
    if (status != SDI12_OK) {
      return status;
    }

    status = Teros54ParseMeasurement(buffer, i * TEROS54_DEPTHS_PER_RESPONSE,
                                     TEROS54_DEPTHS_PER_RESPONSE, data);
    if (status != SDI12_OK) {
      return status;
    }
  }

  return status;
}

size_t Teros54Measure(uint8_t *data, SysTime_t ts, uint32_t idx,
                      EnabledSensorMultiple *sensor) {
  Teros54Data sens_data = {};
  SDI12Status status = SDI12_OK;

  const UserConfiguration *cfg = UserConfigGet();

  // SDI-12 spec 1.4: 0-9 (48-57), A-Z (65-90), a-z (97-122)
  char sdi12_address = '0';

  switch (sensor->index) {
    case 0 ... 9:  // default address is '0'. Also fix common user error of not
                   // putting the ascii decimal for '0'-'9'.
      sdi12_address = sensor->index + '0';
      break;
    case '0' ... '9':
    case 'A' ... 'Z':
    case 'a' ... 'z':
      sdi12_address = sensor->index;
      break;
    default:
      APP_LOG(TS_ON, VLEVEL_H,
              "Invalid SDI-12 address provided in the userconfig index field: "
              "0x%X ('%c')\r\n",
              sensor->index, sensor->index);
      return -1;
      break;
  }
  status = Teros54GetMeasurement(sdi12_address, &sens_data);
  if (status != SDI12_OK) {
    APP_LOG(TS_ON, VLEVEL_H, "\tTeros54GetMeasurement() return %d\r\n", status);
    return -1;
  }

  // metadata
  Metadata meta = Metadata_init_zero;
  meta.ts = ts.Seconds;
  meta.logger_id = cfg->logger_id;
  meta.cell_id = sensor->cell_id;

  // measurement types in the order of the depths, vwc followed by temperature
  static const SensorType kVwcTypes[TEROS54_NUM_DEPTHS] = {
      SensorType_TEROS54_VWC_D1, SensorType_TEROS54_VWC_D2,
      SensorType_TEROS54_VWC_D3, SensorType_TEROS54_VWC_D4};
  static const SensorType kTempTypes[TEROS54_NUM_DEPTHS] = {
      SensorType_TEROS54_TEMP_D1, SensorType_TEROS54_TEMP_D2,
      SensorType_TEROS54_TEMP_D3, SensorType_TEROS54_TEMP_D4};

  // The last measurement is returned to the caller, which adds it to the
  // upload queue. All others are added here.
  size_t data_len = 0;
  bool pending = false;
  SensorStatus sen_status = SENSOR_OK;

  for (uint8_t depth = 0; depth < TEROS54_NUM_DEPTHS; depth++) {
    const double values[2] = {sens_data.vwc[depth], sens_data.temp[depth]};
    const SensorType types[2] = {kVwcTypes[depth], kTempTypes[depth]};

    for (uint8_t j = 0; j < 2; j++) {
      // the sensor reports the error code instead of a reading
      if (values[j] == TEROS54_ERROR_VALUE) {
        APP_LOG(TS_ON, VLEVEL_H, "\tTeros54 error code at depth %d\r\n",
                depth + 1);
        continue;
      }

      if (pending) {
        SensorsAddMeasurement(data, data_len);
      }

      sen_status =
          EncodeDoubleMeasurement(meta, values[j], types[j], data, &data_len);
      if (sen_status != SENSOR_OK) {
        return -1;
      }
      pending = true;
    }
  }

  // no valid measurements
  if (!pending) {
    return -1;
  }

  return data_len;
}
