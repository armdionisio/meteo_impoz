#include "scd30.h"
#include <string.h>


I2C_HandleTypeDef *myHi2c;

static float humidity, temperature, co2;
static uint16_t PressureOffset_;
static HAL_StatusTypeDef ret;
static bool co2HasBeenReported = true;
static bool humidityHasBeenReported = true;
static bool temperatureHasBeenReported = true;


uint32_t computeCRC8(uint8_t data[], uint8_t len)
{
  uint8_t crc = 0xFF; //Init with 0xFF

  for (uint8_t x = 0; x < len; x++)
  {
    crc ^= data[x]; // XOR-in the next input byte

    for (uint8_t i = 0; i < 8; i++)
    {
      if ((crc & 0x80) != 0)
        crc = (uint8_t)((crc << 1) ^ 0x31);
      else
        crc <<= 1;
    }
  }

  return crc; //No output reflection
}

void SCD_30_Init(I2C_HandleTypeDef *_myHi2c){
		myHi2c = _myHi2c;
}

float SCD30_Get_Humidity(void)
  {
	if (humidityHasBeenReported == true) //Trigger a new read
	    SCD30_readMeasurement();                 //Pull in new co2, humidity, and temp into global vars

	  humidityHasBeenReported = true;

	  return humidity;
  }

float SCD30_Get_Temperature(void)
{
	if (temperatureHasBeenReported == true) //Trigger a new read
	    SCD30_readMeasurement();                    //Pull in new co2, humidity, and temp into global vars

	  temperatureHasBeenReported = true;

	  return temperature;
}

float SCD30_Get_Co2(void)
{
	if (co2HasBeenReported == true) //Trigger a new read
	    SCD30_readMeasurement();                    //Pull in new co2, humidity, and temp into global vars

	  co2HasBeenReported = true;

	  return co2;
}



  uint16_t SCD30_Trigger_Continuous_Measurement (void)
  {

  	 return (SCD30_sendCommand(COMMAND_CONTINUOUS_MEASUREMENT, PressureOffset_)) ;
    }

  bool SCD30_Set_MeasurementInterval (uint16_t interval)
  {

  	  return SCD30_sendCommand(COMMAND_SET_MEASUREMENT_INTERVAL, interval); ;
    }
  uint16_t SCD30_Get_Data_Ready_Status (void)
  {

  	 return 0 ;
    }

  uint16_t SCD30_De_Activate_Automatic_Self_Calibration (bool Activate)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Set_Forced_Recalibration_Value (uint16_t CO2_Concentration_PPM)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Set_Temperature_Offset (uint16_t Temp_Offset)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Altitude_Compensation (uint16_t Alt_Above_See_Level_In_Meters)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Read_Firmware_Version (void)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Soft_Reset (void)
  {

  	 return 0 ;
    }
  uint16_t SCD30_Convert_To_Physical_Value (uint16_t Array[])
  {

  	 return 0 ;
    }

 bool SCD30_sendCommand(uint16_t command, uint16_t arguments)
  {
    uint8_t data_arg[2];
    uint8_t tmp_buff_arg[5];
    data_arg[0] = arguments >> 8;
    data_arg[1] = arguments & 0xFF;
    uint8_t crc = computeCRC8(data_arg, 2); //Calc CRC on the arguments only, not the command

    tmp_buff_arg[0]=(command >> 8);     //MSB;
   	tmp_buff_arg[1]=(command & 0xFF);   //LSB;
    tmp_buff_arg[2]=data_arg[0];
	tmp_buff_arg[3]=data_arg[1];
	tmp_buff_arg[4]=crc;

	ret = HAL_I2C_Master_Transmit(myHi2c, SCD30_ADDRESS, tmp_buff_arg, 5, HAL_MAX_DELAY);
        if ( ret != HAL_OK )
        {
           	return 1;
        }
        else
        {
        	return 0;
        }

  }

 //Sends just a command, no arguments, no CRC
 bool SCD30_sendCommands (uint16_t command)
 {


    uint8_t tmp_buff_cmd[2];
    tmp_buff_cmd[0]=(command >> 8);   //MSB
		tmp_buff_cmd[1]=(command & 0xFF); //LSB


		ret = HAL_I2C_Master_Transmit(myHi2c, SCD30_ADDRESS, tmp_buff_cmd, 2, HAL_MAX_DELAY);
	        if ( ret != HAL_OK )
	        {
	           	return 1;
	        }
	        else
	        {
	        	return 0;
	        }
 }

 uint16_t SCD30_readRegister(uint16_t registerAddress)
 {

   uint8_t Reg_Address[2];
   uint8_t Received_Data[2];

   Reg_Address[0]=(registerAddress>>8);   //MSB
   Reg_Address[1]=(registerAddress&0xFF); //LSB

   // Tell TMP102 that we want to read from the temperature register

      ret = HAL_I2C_Master_Transmit(myHi2c, SCD30_ADDRESS, Reg_Address, 2, HAL_MAX_DELAY);
      if ( ret != HAL_OK )
      {
        return 1;
      } else {
        // Read 2 bytes from the temperature register
        ret = HAL_I2C_Master_Receive(myHi2c, SCD30_ADDRESS, Received_Data, 2, HAL_MAX_DELAY);
        if ( ret != HAL_OK )
        {
          return 1;
        }
        else
   

        	     return ((uint16_t)Received_Data[0] << 8 | Received_Data[1]);

        }
      }

 

 float SCD30_Get_TemperatureOffset(void)
  {
	  uint16_t response = SCD30_readRegister(COMMAND_SET_TEMPERATURE_OFFSET);
	    return (float)response / 100;

  }




 //Get 18 bytes from SCD30
 //Updates global variables with floats
 //Returns true if succeSCD30_ss
 bool SCD30_readMeasurement()
 {
   //Verify we have data from the sensor  
	
   if (SCD30_dataAvailable() == false)
     return (false);
   uint32_t tempCO2 = 0;
   uint32_t tempHumidity = 0;
   uint32_t tempTemperature = 0;
   uint8_t foundCrc;


   uint8_t Received_Data[18];
   uint8_t tmp_buff_cmd[2];
   tmp_buff_cmd[0]=(COMMAND_READ_MEASUREMENT >> 8);  //MSB
   tmp_buff_cmd[1]=(COMMAND_READ_MEASUREMENT & 0xFF); //LSB


	ret = HAL_I2C_Master_Transmit(myHi2c, SCD30_ADDRESS, tmp_buff_cmd, 2, HAL_MAX_DELAY);

    	   if ( ret != HAL_OK )
    	   {
    	           return 1;
    	   }
    	   else
    	   {
    	           // Read 2 bytes from the temperature register
    	           ret = HAL_I2C_Master_Receive(myHi2c, SCD30_ADDRESS, Received_Data, 18, HAL_MAX_DELAY);
    	           if ( ret != HAL_OK )
    	           {
    	             return 1;
    	           }
    	           else
    	           {
    	        	   bool error = false;

    	        	     {
    	        	       uint8_t bytesToCrc[2];
    	        	       for (char x = 0; x < 18; x++)
    	        	       {
    	        	         char incoming = Received_Data[x];

    	        	         switch (x)
    	        	         {
    	        	         case 0:
    	        	         case 1:
    	        	         case 3:
    	        	         case 4:
    	        	           tempCO2 <<= 8;
    	        	           tempCO2 |= incoming;
    	        	           bytesToCrc[x % 3] = incoming;
    	        	           break;
    	        	         case 6:
    	        	         case 7:
    	        	         case 9:
    	        	         case 10:
    	        	           tempTemperature <<= 8;
    	        	           tempTemperature |= incoming;
    	        	           bytesToCrc[x % 3] = incoming;
    	        	           break;
    	        	         case 12:
    	        	         case 13:
    	        	         case 15:
    	        	         case 16:
    	        	           tempHumidity <<= 8;
    	        	           tempHumidity |= incoming;
    	        	           bytesToCrc[x % 3] = incoming;
    	        	           break;
    	        	         default:
    	        	           //Validate CRC
    	        	           foundCrc = computeCRC8(bytesToCrc, 2);
    	        	           if (foundCrc != incoming)
    	        	           {
    	        	             //Serial.printf("Found CRC in byte %u, expected %u, got %u\n", x, incoming, foundCrc);
    	        	             error = true;
    	        	           }
    	        	           break;
    	        	         }
    	        	       }
    	        	     }


    	        	     if (error)
    	        	     {
    	        	       //Serial.println("Encountered error reading SCD30 data.");
    	        	       return 1;
    	        	     }
    	        	     //Now copy the uint32s into their associated floats
    	        	     memcpy(&co2, &tempCO2, sizeof(co2));
    	        	     memcpy(&temperature, &tempTemperature, sizeof(temperature));
    	        	     memcpy(&humidity, &tempHumidity, sizeof(humidity));

    	        	     //Mark our global variables as fresh
    	        	     co2HasBeenReported = false;
    	        	     humidityHasBeenReported = false;
    	        	     temperatureHasBeenReported = false;

    	        	     return 0; //Success! New data available in globals.
    	           }
    	     }
				 
 }

 bool SCD30_dataAvailable(void)
 {
   uint16_t response = SCD30_readRegister(COMMAND_GET_DATA_READY);

   if (response == 1)     return (true);
   return (false);
 }