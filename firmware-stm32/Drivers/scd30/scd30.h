#include <stdbool.h>
/* Includes ------------------------------------------------------------------*/
#include "i2c.h"
#include "stm32f0xx_hal.h"


//The default I2C address for the SCD30 is 0x61.
//static const uint8_t SCD30_ADDRESS = 0x61<<1;
#define SCD30_ADDRESS (0x61<<1)
//Available commands

#define COMMAND_CONTINUOUS_MEASUREMENT 0x0010
#define COMMAND_SET_MEASUREMENT_INTERVAL 0x4600
#define COMMAND_GET_DATA_READY 0x0202
#define COMMAND_READ_MEASUREMENT 0x0300
#define COMMAND_AUTOMATIC_SELF_CALIBRATION 0x5306
#define COMMAND_SET_FORCED_RECALIBRATION_FACTOR 0x5204
#define COMMAND_SET_TEMPERATURE_OFFSET 0x5403
#define COMMAND_SET_ALTITUDE_COMPENSATION 0x5102

 void SCD_30_Init(I2C_HandleTypeDef *myHi2c);
 uint32_t SCD30_computeCRC8(uint8_t data[], uint8_t len);
 float SCD30_Get_Humidity(void);
 float SCD30_Get_Temperature(void);
 float SCD30_Get_Co2(void);
 uint16_t SCD30_Trigger_Continuous_Measurement (void);
 bool SCD30_Set_MeasurementInterval (uint16_t interval);
 uint16_t SCD30_Get_Data_Ready_Status (void);
 uint16_t SCD30_De_Activate_Automatic_Self_Calibration (bool Activate);
 uint16_t SCD30_Set_Forced_Recalibration_Value (uint16_t CO2_Concentration_PPM);
 uint16_t SCD30_Set_Temperature_Offset (uint16_t Temp_Offset);
 uint16_t SCD30_Altitude_Compensation (uint16_t Alt_Above_See_Level_In_Meters);
 uint16_t SCD30_Read_Firmware_Version (void);
 uint16_t SCD30_Soft_Reset (void);
 uint16_t SCD30_Convert_To_Physical_Value (uint16_t Array[]);
 bool SCD30_sendCommand(uint16_t command, uint16_t arguments);
 bool SCD30_sendCommands (uint16_t command);
 uint16_t SCD30_readRegister(uint16_t registerAddress);
 float SCD30_Get_TemperatureOffset(void);
 bool SCD30_readMeasurement(void);
 bool SCD30_dataAvailable(void);






  
