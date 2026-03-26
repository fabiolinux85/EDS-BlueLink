#include <Arduino.h>
#include "BluetoothSerial.h"

BluetoothSerial SerialBT;

#define RXD2 22
#define TXD2 23

static const uint8_t STX = 0x4F;
static const uint8_t ETX = 0x54;

uint8_t rxBuf[64];
size_t rxLen = 0;

void printHex(uint8_t b) {
  if (b < 16) Serial.print("0");
  Serial.print(b, HEX);
}

uint8_t calcChecksum(const uint8_t *data, size_t len) {
  uint16_t sum = 0;
  for (size_t i = 0; i < len; i++) {
    sum += data[i];
  }
  return (uint8_t)(sum & 0xFF);
}

void dumpFrame(const char *label, const uint8_t *data, size_t len) {
  Serial.print(label);
  Serial.print(" ");
  for (size_t i = 0; i < len; i++) {
    Serial.print("0x");
    printHex(data[i]);
    Serial.print(" ");
  }
  Serial.println();
}

void sendSimulatedResponse() {
  // Esempio risposta simulata:
  // 4F FA 01 00 AA CHK 54

  uint8_t tx[8];
  tx[0] = 0x4F;
  tx[1] = 0xFA;
  tx[2] = 0x01;
  tx[3] = 0x01;
  tx[4] = 0xAA;
    tx[5] = 0xBB;
  tx[6] = calcChecksum(tx, 6); // checksum di 4F FA 01 01 AA BB
  tx[7] = 0x54;

  SerialBT.write(tx, sizeof(tx));
  dumpFrame("[SIM RESPONSE -> BT]", tx, sizeof(tx));
}

void handleFrame(const uint8_t *frame, size_t len) {
  // Frame minimo: STX + ... + CHK + ETX
  if (len < 3) {
    Serial.println("Frame troppo corto");
    return;
  }

  if (frame[0] != STX || frame[len - 1] != ETX) {
    Serial.println("Frame non valido");
    return;
  }

  uint8_t receivedChecksum = frame[len - 2];
  uint8_t calculatedChecksum = calcChecksum(frame, len - 2);

  Serial.print("Checksum ricevuto: 0x");
  printHex(receivedChecksum);
  Serial.print("  calcolato: 0x");
  printHex(calculatedChecksum);
  Serial.println();

  if (receivedChecksum != calculatedChecksum) {
    Serial.println("Checksum ERRATO");
    return;
  }

  Serial.println("Checksum OK");

  // Se vuoi validare anche il contenuto esatto del comando:
  // FA 01 01 99 AA CHK 54
  /*if (len == 7 &&
      frame[0] == 0xSTX &&
      frame[1] == 0x01 &&
      frame[2] == 0xFA &&
      frame[3] == 0x00 &&
      frame[4] == 0x00 &&
      frame[6] == 0x00) {*/
    Serial.println("Comando riconosciuto -> invio risposta simulata");
    sendSimulatedResponse();
 /*/ } else {
    Serial.println("Frame valido ma comando non riconosciuto");
  }*/
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600, SERIAL_8N1, RXD2, TXD2);
  SerialBT.begin("EDS-BlueLink");

  Serial.println("BOOT OK");
  Serial.println("Bluetooth avviato");
}

void loop() {
  while (SerialBT.available()) {
    uint8_t b = SerialBT.read();

    // Debug byte ricevuto da BT
    Serial.print("[BT->UART] 0x");
    printHex(b);
    Serial.println();

    // Se vuoi continuare anche a inoltrarlo sulla UART reale:
    Serial2.write(b);

    // Bufferizzazione per simulazione frame
    if (rxLen < sizeof(rxBuf)) {
      rxBuf[rxLen++] = b;
    } else {
      Serial.println("Buffer pieno, reset");
      rxLen = 0;
    }

    // Fine frame
    if (b == ETX) {
      dumpFrame("[FRAME RX]", rxBuf, rxLen);
      //handleFrame(rxBuf, rxLen);
      rxLen = 0;
    }
  }

  while (Serial2.available()) {
    uint8_t b = Serial2.read();
    SerialBT.write(b);

    Serial.print("[UART->BT] 0x");
    printHex(b);
    Serial.println();
  }

  delay(2);
}