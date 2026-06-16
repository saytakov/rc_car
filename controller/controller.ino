#include <SPI.h>
#include <RF24.h>

// Пины для nRF24L01
#define CE_PIN 7
#define CSN_PIN 8

// Создаем объект радио
RF24 radio(CE_PIN, CSN_PIN);

// Адрес трубы (должен быть одинаковым на передатчике и приемнике)
const byte address[6] = "1Node";

int transmitData[2] = {80, 1500};

// Создаем пакет данных

void setup() {
  Serial.begin(9600);
  Serial.println("=== TRANSMITTER STARTED ===");
  
  // Инициализация радио
  if (!radio.begin()) {
    Serial.println("Radio hardware error!");
    while (1) {}
  }
  
  // Настройка радио
  radio.setChannel(0x60);           // Канал 96
  radio.setDataRate(RF24_2MBPS);     // Скорость 1Mbps
  radio.setPALevel(RF24_PA_MAX);      // Мощность MAX
  radio.setPayloadSize(sizeof(transmitData)); // Размер пакета
  radio.setRetries(0, 0);             // Без повторных попыток
  radio.setAutoAck(false);             // Без подтверждения
  
  // Открываем трубу для передачи
  radio.openWritingPipe(address);
  
  // Режим передачи
  radio.stopListening();
  
  // Инициализация данных
  transmitData[0] = 0;
  transmitData[1] = 0;

  
  Serial.println("Radio configured successfully");
  Serial.println("Sending data...");
  Serial.println("-------------------");
}

void loop() {
  int degree = analogRead(A5);
  int speed = analogRead(A6);

  Serial.println("Speed from stick:");
  Serial.println(speed);
  
  transmitData[0] = map(degree, 0, 1023, 50, 110);  // degree
  transmitData[1] = map(speed, 0, 1023, 1300, 1700);  // speed
  
  // Отправка данных
  bool result = radio.write(&transmitData, sizeof(transmitData));
  
  // Вывод результата в монитор порта
  Serial.print("Degree: ");
  Serial.print(degree);
  Serial.print(" | Mapped: ");
  Serial.print(transmitData[0]);
  Serial.print(" | Status: ");
  Serial.print("--------------------------");
  Serial.print("Speed: ");
  Serial.print(speed);
  Serial.print(" | Mapped: ");
  Serial.print(transmitData[1]);
  Serial.print(" | Status: ");
  
  if (result) {
    Serial.println("✓ SENT");
  } else {
    Serial.println("✗ FAILED");
  }
  
  delay(50);
}