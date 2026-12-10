#include <RadioLib.h>
#include <SPI.h>
#include "water.h"

#define LORA_PK_LEN 18

#define TIMESTAMP_T 0
#define WATERLEVEL_T 1

#define HW_SERIAL = Serial1

#define lora_send_msg   (const uint8_t) 0x46

struct LoRa_PK_t;
struct nRF24_PK_t;

/******************************************************************************
 * nRF24 payload structure
 */
struct nRF24_PK_t{
  uint8_t sens_id;
  uint8_t type;
  double payload;
  uint16_t sequence;
};

nRF24_PK_t nRF24_PK;

nRF24 rf24_rad = new Module(9, 8, 7);
// flag to indicate that a packet was received
volatile bool nRF24_rx_flg = false;
void setFlag_nrfRX(void) { nRF24_rx_flg = true; }

int nRF24_rx_ret; int nRF24_sz;

uint8_t nRF24_read_buf[12] = {};
uint8_t * nRF24_read_buf_ptr = nRF24_read_buf;

void deserializePacket(nRF24_PK_t &packet, const uint8_t *buffer) {
  packet.sens_id = buffer[0];
  packet.type = buffer[1];
  packet.payload =  (double)((uint64_t)( (buffer[10] << 56) || \
                      (buffer[9]  << 48) || \
                      (buffer[8]  << 40) || \
                      (buffer[7]  << 32) || \
                      (buffer[6]  << 24) || \
                      (buffer[5]  << 16) || \
                      (buffer[4]  << 8 ) || \ 
                      buffer[3] ));
  packet.sequence = (uint16_t) ( (buffer[11] << 8) || (buffer[12]) );
}


/******************************************************************************
 * LoRa payload structure
 */
struct LoRa_PK_t{
  uint8_t fstn_id;    // supports unique base station ids
  uint8_t type;       // supports generic type, such as mean water level
  double timestamp;    // 8 bytes
  double payload;      // 8 bytes
};

LoRa_PK_t LoRa_PK;

RFM95 lr_radio = new Module(10, 22, 23, 21);

//float channels[] = { 914.0, 914.5, 913.5};

float channels[] = { 914.0, 903.5, 922.0, 908.0, 926.0,
  911.5, 918.5, 905.0, 924.0, 916.0,
  902.5, 920.5, 909.5, 925.0, 913.0,
  906.5, 917.5, 923.0, 904.0, 919.5,
  910.5, 927.0, 915.0, 907.0, 921.0,
  904.5, 918.0, 912.0, 925.5, 908.5,
  923.5, 915.5, 903.0, 920.0, 906.0,
  924.5, 913.5, 909.0, 926.5, 917.0,
  905.5, 921.5, 911.0, 919.0, 907.5,
  916.5, 922.5, 910.0, 914.5, 912.5 };

int num_channels = sizeof(channels) / sizeof(float);

volatile bool lora_tx_start_flg = false;

volatile bool LoRa_tx_flg = false;
void setFlag_loraTX(void) { LoRa_tx_flg = true; }

volatile bool lora_FHSS_flg = false;
void setFlag_FHSS(void) { lora_FHSS_flg = true; }

int LoRa_tx_ret;

uint8_t LoRa_write_buf[LORA_PK_LEN] = {};
uint8_t * LoRa_write_buf_ptr = &(LoRa_write_buf[0]);
uint8_t i = 0;

void setup() {

	Serial1.begin(9600);

  Serial.begin(115200);
/* Setup nRF2401L+ module
 */
  Serial.print(("[nRF24] Initializing ... \r\n"));
  nRF24_rx_ret = rf24_rad.begin();
  if(nRF24_rx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(nRF24_rx_ret);
    while (true) { delay(10); }
  }

  Serial.print("[nRF24] Setting address for receive pipe 0 ... \r\n");
  byte addr[] = {0x01, 0x23, 0x45, 0x67, 0x89};
  nRF24_rx_ret = rf24_rad.setReceivePipe(0, addr);
  if(nRF24_rx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(nRF24_rx_ret);
    while (true) { delay(10); }
  }

  rf24_rad.setPacketReceivedAction(setFlag_nrfRX);

  // start listening
  Serial.print(("[nRF24] Starting to listen ... \r\n"));
  nRF24_rx_ret = rf24_rad.startReceive();
  if (nRF24_rx_ret == RADIOLIB_ERR_NONE) { Serial.print(("success!\r\n")); } else { Serial.print(("failed, code \r\n")); Serial.print(nRF24_rx_ret); while (true) { delay(10); } }

  Serial.println("BOOT");

  LoRa_PK.fstn_id = 9;
  LoRa_PK.type = 9;
  //LoRa_PK.timestamp = usgs_marion[0][0];
  //LoRa_PK.payload = usgs_marion[0][1];

 /*****************************************************************************
 * Setup LoRa module
 */	
  Serial.printf("\r\n[  SX1276  ] initializing ...");
  // initialize SX1276 with user settings:
  //LoRa_tx_ret = lr_radio.begin(434.0, 125.0, 9, 7, RADIOLIB_SX127X_SYNC_WORD, 2, 8, 0);
  LoRa_tx_ret = lr_radio.begin(channels[0], 15.6, 10, 7, RADIOLIB_SX127X_SYNC_WORD, 2, 8, 0);

  if (LoRa_tx_ret == RADIOLIB_ERR_NONE) { Serial.printf("success!"); } else {
    Serial.printf("failed, code ");
    Serial.println(LoRa_tx_ret);
    while (true) { delay(10); }
  }
  Serial.println("Entering FHSS");

  LoRa_tx_ret = lr_radio.setFHSSHoppingPeriod(3);
  if(LoRa_tx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(LoRa_tx_ret);
    while (true) { delay(10); }
  }

  lr_radio.setDio0Action(setFlag_loraTX, RISING);

  lr_radio.setDio1Action(setFlag_FHSS, RISING);

  //lr_radio.setPacketSentAction(setFlag_loraTX);
  //Serial.print("[SX1276] Sending first packet ... \r\n");

  LoRa_tx_flg = true;

}

void loop() {
  uint8_t som;
  uint8_t len;
  uint8_t msg_type;
  uint8_t msg_pyld_buf[256];

//  ------------------------------------
//  | SOM | MSG | LEN |     PAYLOAD    |
//  ------------------------------------

  if( Serial1.available() > 3 ) {   // an expected length
    som = Serial1.read();
    if(som == 0xE7){
      msg_type = Serial1.read();
      len = Serial1.read();

      Serial1.readBytes(msg_pyld_buf, len);

      switch (msg_type) {
        case lora_send_msg:
          //Serial.printf("\r\nMSG read as: %u", msg_type);
          //Serial.printf("\r\nLEN read as: %u", len);

          memcpy(&(LoRa_PK.fstn_id), &(msg_pyld_buf[0]), 1);
          memcpy(&(LoRa_PK.type), &(msg_pyld_buf[1]), 1);
          memcpy(&(LoRa_PK.timestamp), &(msg_pyld_buf[2]), 8);
          memcpy(&(LoRa_PK.payload), &(msg_pyld_buf[10]), 8);
          
          Serial.printf("\r\nfstn_id read as: %u", LoRa_PK.fstn_id);
          Serial.printf("\r\ntype read as: %u", LoRa_PK.type);
          Serial.printf("\r\ntimestamp read as: %f", LoRa_PK.timestamp);
          Serial.printf("\r\npayload read as: %f", LoRa_PK.payload);


          lr_radio.finishTransmit();
          memset(LoRa_write_buf_ptr, 0, sizeof(LoRa_write_buf));
          lr_radio.setFrequency(channels[0]);

          memcpy(LoRa_write_buf_ptr, &(LoRa_PK), sizeof(LoRa_PK));
          LoRa_tx_ret = lr_radio.startTransmit(LoRa_write_buf_ptr, sizeof(LoRa_PK));
          Serial.printf("\r\n%u packets\t timestamp:%f\t payload:%f", i, LoRa_PK.timestamp, LoRa_PK.payload);
          i++;

          digitalWrite(15, LOW);
          break;
        
        default:
          Serial.printf("\r\nno MSG type read");
          Serial.flush();
      }
    } else {
      Serial.flush();
    }
  }

  if(nRF24_rx_flg) {
    nRF24_rx_flg = false;
    rf24_rad.finishReceive();
    nRF24_sz = rf24_rad.getPacketLength();
    nRF24_rx_ret = rf24_rad.readData(nRF24_read_buf_ptr, nRF24_sz);

    deserializePacket(nRF24_PK, nRF24_read_buf_ptr);

    if (nRF24_rx_ret == RADIOLIB_ERR_NONE) {
      // packet was successfully received
      // print raw data of the packet
      Serial.printf("[nRF24] sens_id:\t%d\r\n", nRF24_PK.sens_id);
      Serial.printf("[nRF24] type:\t%d\r\n", nRF24_PK.type);
      Serial.printf("[nRF24] payload:\t%f\r\n", nRF24_PK.payload);
      Serial.printf("idx wrt usgs:\t%u16\r\n\n", nRF24_PK.sequence);
    } else {
      // some other error occurred
        Serial.print(("[nRF24] Failed, code \r\n"));
        Serial.print(nRF24_rx_ret);
      }

    if (nRF24_PK.type == WATERLEVEL_T) {
      LoRa_PK.payload = nRF24_PK.payload;

      lr_radio.finishTransmit();
      memset(LoRa_write_buf_ptr, 0, sizeof(LoRa_write_buf));
      lr_radio.setFrequency(channels[0]);
      memcpy(LoRa_write_buf_ptr, &(LoRa_PK), sizeof(LoRa_PK));
      LoRa_tx_ret = lr_radio.startTransmit(LoRa_write_buf_ptr, sizeof(LoRa_PK));
      Serial.printf("\r\n%u packets\t timestamp:%f\t payload:%f", i, LoRa_PK.timestamp, LoRa_PK.payload);
      i++;
    } else if (nRF24_PK.type == TIMESTAMP_T) {
      LoRa_PK.timestamp = nRF24_PK.payload;
    } else {}

  }

  if (LoRa_tx_flg) {
    LoRa_tx_flg = false;
	  lr_radio.finishTransmit();

    memset(LoRa_write_buf_ptr, 0, sizeof(LoRa_write_buf));

    lr_radio.setFrequency(channels[0]);

    //delay(7000);
    //LoRa_PK.timestamp = usgs_marion[i][0];
    //LoRa_PK.payload = usgs_marion[i][1];
    //i++;
    //memcpy(LoRa_write_buf_ptr, &(LoRa_PK), sizeof(LoRa_PK));
    //LoRa_tx_ret = lr_radio.startTransmit(LoRa_write_buf_ptr, sizeof(LoRa_PK));
    //Serial.printf("\r\n%u packets\t timestamp:%f\t payload:%f", i, usgs_marion[i][0], usgs_marion[i][1]);
  }

  if (lora_FHSS_flg) {
    LoRa_tx_ret = lr_radio.setFrequency(channels[lr_radio.getFHSSChannel() % num_channels]);
    lr_radio.clearFHSSInt();
    lora_FHSS_flg = false;
  }
  
}