#include <RadioLib.h>
#include <SPI.h>

struct LoRa_PK_t;

int LoRa_rx_ret = 0;
int LoRa_sz = 0;

/******************************************************************************
 *
 * LoRa packet structure
 */
struct LoRa_PK_t{
  uint8_t fstn_id;
  uint8_t type;                      // 1 byte = 4 bits; supports 15 field stations
  double timestamp;                     // 8 bytes
  double payload;                   // 8 bytes = 64 bit word
};

#define LORA_PK_LEN sizeof(LoRa_PK_t)

LoRa_PK_t LoRa_PK;

RFM95 lr_radio = new Module(10, 22, 23, 21);  // dio 1

volatile bool LoRa_rx_flg = false;
void setFlag_loraRX(void) {
  LoRa_rx_flg = true;
}

volatile bool lora_FHSS_flg = false;
void setFlag_FHSS(void) {
  lora_FHSS_flg = true;
}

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

uint8_t LoRa_read_buf[LORA_PK_LEN] = {};
uint8_t * LoRa_read_buf_ptr = &(LoRa_read_buf[0]);

uint8_t UART_tx_buf[21] = {};
#define lora_rdy_msg    (const uint8_t) 0x91
#define SOM (const uint8_t) 0xE7

void setup() {
  Serial1.begin(9600);

  Serial.begin(115200);
  Serial.printf("\r\n[  SX1276  ] initializing ...");

  //LoRa_rx_ret = lr_radio.begin(434.0, bw_param[2], 9, 7, RADIOLIB_SX127X_SYNC_WORD, 2, 8, 0);
  LoRa_rx_ret = lr_radio.begin(channels[0], 15.6, 10, 7, RADIOLIB_SX127X_SYNC_WORD, 2, 8, 0);

  if(LoRa_rx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(LoRa_rx_ret);
    while (true) { delay(10); }
  }

  LoRa_rx_ret = lr_radio.setFHSSHoppingPeriod(3);
  if(LoRa_rx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(LoRa_rx_ret);
    while (true) { delay(10); }
  }

  lr_radio.setDio0Action(setFlag_loraRX, RISING);

  lr_radio.setDio1Action(setFlag_FHSS, RISING);

  //lr_radio.setPacketReceivedAction(setFlag_loraRX);

  // start listening
  LoRa_rx_ret = lr_radio.startReceive();
  if (LoRa_rx_ret == RADIOLIB_ERR_NONE) {
    Serial.print(("success!\r\n"));
  } else {
    Serial.print(("failed, code \r\n"));
    Serial.print(LoRa_rx_ret);
    while (true) { delay(10); }
  }

}

void loop() {

    if(LoRa_rx_flg) {

      LoRa_sz = lr_radio.getPacketLength();

      LoRa_rx_ret = lr_radio.readData( LoRa_read_buf_ptr, LORA_PK_LEN);

      Serial.printf("\nLoRa_sz:\t%d\r\n", LoRa_sz);

      memcpy(&(LoRa_PK), LoRa_read_buf, sizeof(LoRa_read_buf));

      if (LoRa_rx_ret == RADIOLIB_ERR_NONE) {
        Serial.printf("\r\n\n\n--------------\r\n");
        Serial.printf("\tfstn_id:\t%d\r\n", LoRa_PK.fstn_id);
        Serial.printf("\ttype:\t%d\r\n", LoRa_PK.type);
        Serial.printf("\ttimestamp:\t%f\r\n", LoRa_PK.timestamp);
        Serial.printf("\tpayload:\t%f\r\n", LoRa_PK.payload);
      } else {
        Serial.print(("[SX1276] Failed, code \r\n"));
        Serial.print(LoRa_rx_ret);
      }

      lr_radio.setFrequency(channels[0]);

      lr_radio.startReceive();

      LoRa_rx_flg = false;

      UART_tx_buf[0] = SOM;
      UART_tx_buf[1] = lora_rdy_msg;
      UART_tx_buf[2] = sizeof(LoRa_PK);
      UART_tx_buf[3] = LoRa_PK.fstn_id;
      UART_tx_buf[4] = LoRa_PK.type;

      memcpy(&(UART_tx_buf[5]), &(LoRa_PK.timestamp), sizeof(LoRa_PK.timestamp));
      memcpy(&(UART_tx_buf[13]), &(LoRa_PK.payload), sizeof(LoRa_PK.payload));

      if ( LoRa_rx_ret != -7) {
        Serial1.write((const uint8_t *)UART_tx_buf, sizeof(UART_tx_buf));
      }

    }

    if(lora_FHSS_flg) {
      LoRa_rx_ret = lr_radio.setFrequency(channels[lr_radio.getFHSSChannel() % num_channels]);

      lr_radio.clearFHSSInt();

      lora_FHSS_flg = false;
    }

}