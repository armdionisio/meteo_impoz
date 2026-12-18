#include "RF95.h"
#include <stdio.h>
#include <string.h>


static UART_HandleTypeDef *MyHuart;


static const ModemConfig MODEM_CONFIG_TABLE[] = {
    //  1d,     1e,      26
    { 0x72,   0x74,    0x00}, // Bw125Cr45Sf128 (the chip default)
    { 0x92,   0x74,    0x00}, // Bw500Cr45Sf128
    { 0x48,   0x94,    0x00}, // Bw31_25Cr48Sf512
    { 0x78,   0xc4,    0x00}, // Bw125Cr48Sf4096

};


volatile uint8_t    _bufLen;

    /// The receiver/transmitter buffer
uint8_t             _buf[RH_RF95_MAX_PAYLOAD_LEN];

    //void uartTx(uint8_t reg, uint8_t* src, uint8_t len)/ True when there is a valid message in the buffer
volatile bool       _rxBufValid;

volatile bool _mode;
enum {RHModeTx, RHModeRx, RHModeIdle, RHModeSleep};

volatile bool firstSending = true;
/*--------------------------- preamble LORA? -------------------------------------------------*/
   /// TO header to send in all messages
uint8_t _txHeaderTo = RH_BROADCAST_ADDRESS;

    /// FROM header to send in all messages
uint8_t _txHeaderFrom = RH_BROADCAST_ADDRESS;

    /// ID header to send in all messages
uint8_t _txHeaderId = 0;

    /// FLAGS header to send in all messages
uint8_t _txHeaderFlags = 0;


// Protoype functions
void uartTx(uint8_t reg, uint8_t* src, uint8_t len);
void uartRx(uint8_t reg, uint8_t* dest, uint8_t len);
void printRegisters(char * message);
bool Init_RF95(UART_HandleTypeDef *MyHuart, float centralFrequency) ;
void setModeIdle();
bool setModemConfig(ModemConfigChoice index);
bool setFrequency(float centre);
void setTxPower(int8_t power, bool useRFO);
void setModemRegisters(const ModemConfig* config);
void setPreambleLength(uint16_t bytes);
bool send_RF95(uint8_t* data, uint8_t len);
void setModeTx(void);
void waitPacketSent(void);
void uartTx1(uint8_t reg, uint8_t data);
bool available(void);
void clearRxBuf(void);

// uartTx1 is the same uartTx, but it transmits only one bytz
void uartTx1(uint8_t reg, uint8_t data) {
	  uartTx (reg, &data, 1);
}

//Transmitting
void uartTx(uint8_t reg, uint8_t* src, uint8_t len) {
    //_ss.write('W');
    //_ss.write(reg);
    //_ss.write(len);
		uint8_t preambule[] = {'W',0,0} ;
		preambule[1] = reg | RH_WRITE_MASK;  
		preambule[2] = len ;
		HAL_UART_Transmit(&huart1,(const uint8_t *)preambule,3,1000);
		HAL_UART_Transmit(&huart1,(const uint8_t *)src,len,1000);
}
//‘W’+ Register Address + Data field length + Array of bytes  to send
//Receiving


void uartRx(uint8_t reg, uint8_t* dest, uint8_t len) {
    //_ss.write('R');
    //_ss.write(reg);
    //_ss.write(len);
		uint8_t preambule[] = {'R',0,0} ;
		preambule[1] = reg & ~RH_WRITE_MASK;  
		preambule[2] = len ;
		HAL_UART_Transmit(&huart1,(const uint8_t *)preambule,3,1000);
		HAL_UART_Receive(&huart1, (uint8_t *)dest,len,1000);
}
//‘R’+ Register Address + Data field length to send
//Data to read and store them in an array 


// Read all the registers of the module RF95
void printRegisters(char * message){
	 	uint8_t registers[] = { 0x01, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x014, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x42};

    uint8_t i;
    for (i = 0; i < sizeof(registers); i++) {
				uint8_t temp;
				uartRx(registers[i],&temp,1);
        sprintf(message,"\n\r%x: %d ",registers[i],temp);
        HAL_UART_Transmit(&huart2,(const uint8_t *)message,strlen((const char*)message),1000);
    }
	 
 }


 //Initialisation

bool Init_RF95(UART_HandleTypeDef *_MyHuart, float centralFrequency) {

		uint8_t val;
		MyHuart = _MyHuart;
    // Set sleep mode, so we can also set LORA mode:
    //this->write(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_SLEEP | RH_RF95_LONG_RANGE_MODE);
    //delay(10); // Wait for sleep mode to take over from say, CAD
		uartTx1(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_SLEEP | RH_RF95_LONG_RANGE_MODE);
		HAL_Delay(100);

    // Check we are in sleep mode, with LORA set
    //if (this->read(RH_RF95_REG_01_OP_MODE) != (RH_RF95_MODE_SLEEP | RH_RF95_LONG_RANGE_MODE)) {
    //    Serial.println(this->read(RH_RF95_REG_01_OP_MODE), HEX);
    //    return false; // No device present?
    //}
	uartRx(RH_RF95_REG_01_OP_MODE, &val,1) ;
	
	if ( val!= (RH_RF95_MODE_SLEEP | RH_RF95_LONG_RANGE_MODE)) {
		char message[128] = "hello";
		sprintf (message, "init fail 01_OP_MODE : %x vs %x\n", val, RH_RF95_MODE_SLEEP | RH_RF95_LONG_RANGE_MODE);
		HAL_UART_Transmit(&huart2,(const uint8_t *)message,strlen((const char*)message),1000);
    //    Serial.println(this->read(RH_RF95_REG_01_OP_MODE), HEX);
        return false; // No device present?
	}



    // Set up FIFO
    // We configure so that we can use the entire 256 byte FIFO for either receive
    // or transmit, but not both at the same time
     val  = 0 ;

	uartTx1(RH_RF95_REG_0E_FIFO_TX_BASE_ADDR, 0);
	uartTx1(RH_RF95_REG_0F_FIFO_RX_BASE_ADDR, 0);

    // Packet format is preamble + explicit-header + payload + crc
    // Explicit Header Mode
    // payload is TO + FROM + ID + FLAGS + message data
    // RX mode is implmented with RXCONTINUOUS
    // max message data length is 255 - 4 = 251 octets

    setModeIdle();

    // Set up default configuration
    // No Sync Words in LORA mode.
    setModemConfig(Bw125Cr45Sf128); // Radio default, done
    //setModemConfig(Bw125Cr48Sf4096); // slow and reliable?
    setPreambleLength(8); // Default is 8, done
    // An innocuous ISM frequency, same as RF22's
    setFrequency(centralFrequency);
    //setFrequency(868.0);
    // Lowish power
    setTxPower(13,false);
		// RFM95/96/97/98 does not have RFO pins connected to anything. Only PA_BOOST
    // pin is connected, so must use PA_BOOST

    return true;
}


// Set Modem Config
bool setModemConfig(ModemConfigChoice index) {
    if (index > (signed int)(sizeof(MODEM_CONFIG_TABLE) / sizeof(ModemConfig))) {
        return false;
    }

    ModemConfig cfg;

	memcpy(&cfg, &MODEM_CONFIG_TABLE[index], sizeof(ModemConfig));
    setModemRegisters(&cfg);

    return true;
}

// Preamble Length
void setPreambleLength(uint16_t bytes) {
   
		uartTx1(RH_RF95_REG_20_PREAMBLE_MSB, bytes >> 8);   
		uartTx1(RH_RF95_REG_21_PREAMBLE_LSB, bytes & 0xFF);   
}

// Set Frequency
bool setFrequency(float centre) {
    // Frf = FRF / FSTEP
    uint32_t frf = (centre * 1000000.0) / RH_RF95_FSTEP;
			
	uartTx1(RH_RF95_REG_06_FRF_MSB, (frf >> 16) & 0xff);   
	uartTx1(RH_RF95_REG_07_FRF_MID, (frf >> 8) & 0xff);   
	uartTx1(RH_RF95_REG_08_FRF_LSB, frf & 0xff);
    return true;
}

// Set Power
void setTxPower(int8_t power, bool useRFO) {
    // Sigh, different behaviours depending on whther the module use PA_BOOST or the RFO pin
    // for the transmitter output
		uint8_t val;
    if (useRFO) {
        if (power > 14) {
            power = 14;
        }
        if (power < -1) {
            power = -1;
        }
       // this->write(RH_RF95_REG_09_PA_CONFIG, RH_RF95_MAX_POWER | (power + 1));
			uartTx1(RH_RF95_REG_09_PA_CONFIG, RH_RF95_MAX_POWER | (power + 1));   
	

    } else {
        if (power > 23) {
            power = 23;
        }
        if (power < 5) {
            power = 5;
        }

        // For RH_RF95_PA_DAC_ENABLE, manual says '+20dBm on PA_BOOST when OutputPower=0xf'
        // RH_RF95_PA_DAC_ENABLE actually adds about 3dBm to all power levels. We will us it
        // for 21 and 23dBm
        if (power > 20) {
            //this->write(RH_RF95_REG_4D_PA_DAC, RH_RF95_PA_DAC_ENABLE);
					uartTx1(RH_RF95_REG_4D_PA_DAC, RH_RF95_PA_DAC_ENABLE);
	
            power -= 3;
        } else {
            //this->write(RH_RF95_REG_4D_PA_DAC, RH_RF95_PA_DAC_DISABLE);
						uartTx1(RH_RF95_REG_4D_PA_DAC, RH_RF95_PA_DAC_DISABLE);
        }
        // RFM95/96/97/98 does not have RFO pins connected to anything. Only PA_BOOST
        // pin is connected, so must use PA_BOOST
        // Pout = 2 + OutputPower.
        // The documentation is pretty confusing on this topic: PaSelect says the max power is 20dBm,
        // but OutputPower claims it would be 17dBm.
        // My measurements show 20dBm is correct
  
		uartTx1(RH_RF95_REG_09_PA_CONFIG, RH_RF95_PA_SELECT | (power - 5)) ;   

    }
}

void setModemRegisters(const ModemConfig* config) {

   uartTx1(RH_RF95_REG_1D_MODEM_CONFIG1, config->reg_1d) ;   
   uartTx1(RH_RF95_REG_1E_MODEM_CONFIG2, config->reg_1e) ;   
   uartTx1(RH_RF95_REG_26_MODEM_CONFIG3, config->reg_26) ;   
}

 
bool send_RF95(uint8_t* data, uint8_t len) {
    if (len > RH_RF95_MAX_MESSAGE_LEN) {
        return false;
    }
		if (firstSending == false){
			waitPacketSent(); // Make sure we dont interrupt an outgoing message
			
		}else firstSending = false;
		setModeIdle();

    // Position at the beginning of the FIFO
    //this->write(RH_RF95_REG_0D_FIFO_ADDR_PTR, 0);
		uartTx1(RH_RF95_REG_0D_FIFO_ADDR_PTR, 0);   


    // The headers
		uartTx1(RH_RF95_REG_00_FIFO, _txHeaderTo);   
		uartTx1(RH_RF95_REG_00_FIFO, _txHeaderFrom);   
		uartTx1(RH_RF95_REG_00_FIFO, _txHeaderId);
		uartTx1(RH_RF95_REG_00_FIFO, _txHeaderFlags);   



    // The message data
   uartTx(RH_RF95_REG_00_FIFO, data, len) ;   
   uartTx1(RH_RF95_REG_22_PAYLOAD_LENGTH, len + RH_RF95_HEADER_LEN);   


    setModeTx(); // Start the transmitter

		// Clear all IRQ flags
	uartTx1(RH_RF95_REG_12_IRQ_FLAGS, 0xff);
    return true;
}

// Mode Idle

void setModeIdle() {
    if (_mode != RHModeIdle) { 

			uartTx1(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_STDBY);
        _mode = RHModeIdle;
    }
}    




void setModeTx(void) {
    if (_mode != RHModeTx) {
	
        	uint8_t   val;
					uartTx1(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_TX) ;   
					uartTx1(RH_RF95_REG_40_DIO_MAPPING1, 0x40);   
					uartRx(RH_RF95_REG_11_IRQ_FLAGS_MASK, &val,1);
			// WTF is that
					uartTx1(RH_RF95_REG_11_IRQ_FLAGS_MASK, val | RH_RF95_TX_DONE_MASK) ;
					_mode = RHModeTx;
    }
}

void setModeRx(void) {
    if (_mode != RHModeRx) {
					uartTx1(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_RXCONTINUOUS);   
					uartTx1(RH_RF95_REG_40_DIO_MAPPING1, 0x00);
			    _mode = RHModeRx;
    }
}


/*
void waitPacketSent(void){
	uint8_t val, temp;
	char message [40];
	sprintf(message,"\n\rwaiting\n\r");
	HAL_UART_Transmit(&huart2,(const uint8_t *)message,strlen((const char*)message),1000);		
	do{
			uartRx(RH_RF95_REG_12_IRQ_FLAGS, &val,1) ;
			HAL_UART_Transmit(&huart2,(const uint8_t *)message,strlen((const char*)message),1000);		
			sprintf(message,"\n\rflag = %d\n\r",val);		
  }while((val & RH_RF95_TX_DONE) == 0);
	// clear the flags in writing in this register
	uartTx(RH_RF95_REG_12_IRQ_FLAGS, &val, 1) ;   
	sprintf(message,"\n\rdone\n\r");
	HAL_UART_Transmit(&huart2,(const uint8_t *)message,strlen((const char*)message),1000);		
}
*/
void waitPacketSent(void){
	HAL_Delay(100);
}

void setSleepMode(void){
	uint8_t val = 0;
    if (_mode != RHModeSleep) { 
		while(val != RH_RF95_MODE_SLEEP){
			uartTx1(RH_RF95_REG_01_OP_MODE, RH_RF95_MODE_SLEEP);
			uartRx(RH_RF95_REG_01_OP_MODE, &val,1) ;
		}
        _mode = RHModeSleep;
	}
}
// retrieve the data if received, not effective, to be completed
bool recv_RF95(uint8_t* buf, uint8_t* len) {
    if (!available()) {
        return false;
    }
    if (buf && len) {
        // Skip the 4 headers that are at the beginning of the rxBuf
        if (*len > _bufLen - RH_RF95_HEADER_LEN) {
            *len = _bufLen - RH_RF95_HEADER_LEN;
        }
        memcpy(buf, _buf + RH_RF95_HEADER_LEN, *len);
    }
    clearRxBuf(); // This message accepted and cleared
    return true;
}
// test if data have been received, not effective, to be completed
bool available() {
    if (_mode != RHModeTx) {
		uint8_t received;
		HAL_UART_Receive(&huart1, (uint8_t*)&received,1,1000);
        if (received == 'I') {
            //retrieve the data recieved;
        }
    }

    if (_mode == RHModeTx) {
        return false;
    }
    setModeRx();

    return _rxBufValid; // Will be set by the interrupt handler when a good message is received
}


void clearRxBuf(void){
	
}