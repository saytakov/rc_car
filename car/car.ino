#include <SPI.h>
#include <RF24.h>
#include <Servo.h>

// Пины для nRF24L01
#define CE_PIN 7
#define CSN_PIN 8

// Пины для сервопривода и моторчика
#define SERVO_DEGREE_PIN 3
#define SERVO_SPEED_PIN 5

// Создаем объекты
RF24 radio(CE_PIN, CSN_PIN);
Servo myservo_degree;
Servo myservo_speed;
Servo esc;

const byte address[6] = "1Node";
int receivedData[2] = { 80, 1500 };

int prev_degree = 80;
int prev_speed = 1500;
int cur_degree = 80;
int cur_speed = 1500;

// Калибровка серво
unsigned long calibrationStartTime = 0;
int calibrationStep = 0;
bool calibrationInProgress = true;

// Задержка между обновлениями серво
unsigned long lastServoUpdate = 0;
const int servoMoveDelay = 50;

// Задержка перед подключением аккумулятора
unsigned long powerOnTime = 0;
bool powerMessageShown = false;

// Общая задержка цикла
unsigned long lastLoopRun = 0;
const int loopDelay = 50;

void setup() {
  esc.attach(SERVO_SPEED_PIN);

  Serial.begin(9600);
  Serial.println("=== RECEIVER STARTED ===");

  // Подключаем серво и начинаем калибровку
  myservo_degree.attach(SERVO_DEGREE_PIN);
  calibrationStartTime = millis();
  calibrationInProgress = true;
  calibrationStep = 0;
  
  // Установим первый угол калибровки сразу
  myservo_degree.write(65);
  Serial.println("Калибровка серво: 65°");

  // Инициализация радио (пока идет калибровка, но не блокируем)
  if (!radio.begin()) {
    Serial.println("Radio hardware error!");
    while (1) {}
  }

  Serial.println("Калибровка серво запущена...");

  // Настройка радио (ВСЕ параметры ДОЛЖНЫ совпадать с передатчиком!)
  radio.setChannel(0x60);                      // Канал 96
  radio.setDataRate(RF24_2MBPS);               // Скорость 2Mbps
  radio.setPALevel(RF24_PA_MAX);               // Мощность MAX
  radio.setPayloadSize(sizeof(receivedData));  // Размер пакета
  radio.setRetries(90, 1500);                  // Без повторных попыток
  radio.setAutoAck(false);                     // Без подтверждения

  radio.openReadingPipe(1, address);
  radio.startListening();

  Serial.println("Radio configured successfully");
  Serial.println("Waiting for data...");
  Serial.println("-------------------");
}

void loop() {
  unsigned long currentMillis = millis();

  // ----- 1. Обработка калибровки серво (без delay) -----
  if (calibrationInProgress) {
    static unsigned long lastCalibrationStepTime = 0;
    
    if (calibrationStep == 0 && currentMillis - lastCalibrationStepTime >= 500) {
      myservo_degree.write(105);
      Serial.println("Калибровка серво: 110°");
      calibrationStep = 1;
      lastCalibrationStepTime = currentMillis;
    }
    else if (calibrationStep == 1 && currentMillis - lastCalibrationStepTime >= 500) {
      myservo_degree.write(65);
      Serial.println("Калибровка серво: 80°");
      calibrationStep = 2;
      lastCalibrationStepTime = currentMillis;
    }
    else if (calibrationStep == 2 && currentMillis - lastCalibrationStepTime >= 500) {
      Serial.println("Калибровка серво завершена");
      calibrationInProgress = false;
      
      // Сообщение про аккумулятор (без задержки)
      Serial.println("Теперь подключите аккумулятор к ESC");
      powerMessageShown = true;
      powerOnTime = currentMillis;
    }
    // Если калибровка еще идет — выходим, не читаем радио и не управляем ESC
    return;
  }

  // ----- Чтение данных с радио -----
  if (radio.available()) {
    radio.read(&receivedData, sizeof(receivedData));
    Serial.print("Пойманные данные: ");
    Serial.print(receivedData[0]);
    Serial.print(", ");
    Serial.println(receivedData[1]);

    if (receivedData[0] != 0) {
      cur_degree = receivedData[0];
      Serial.print("Пойманный градус: ");
      Serial.println(cur_degree);
    }

    if (receivedData[1] != 0) {
      cur_speed = receivedData[1];
      Serial.print("Пойманная скорость: ");
      Serial.println(cur_speed);
    }
  }

  // Вывод в Serial (можно закомментировать, если слишком часто)
  Serial.print("Градус: ");
  Serial.print(cur_degree);
  Serial.print(" Скорость: ");
  Serial.println(cur_speed);

  // ----- Управление серво (с задержкой 50 мс между изменениями) -----
  if (cur_degree != prev_degree && currentMillis - lastServoUpdate >= servoMoveDelay) {
    myservo_degree.write(cur_degree);
    Serial.print("Измененный градус: ");
    Serial.println(cur_degree);
    prev_degree = cur_degree;   // исправлено: теперь сохраняем актуальное значение
    lastServoUpdate = currentMillis;
  } 

  // ----- Управление ESC -----
  if (cur_speed >= 1400 && cur_speed <= 1560) {
    esc.writeMicroseconds(1500);
  } else if (cur_speed >= 1000 && cur_speed <= 2000) {
    esc.writeMicroseconds(cur_speed);
    Serial.print("Скорость: ");
    Serial.println(cur_speed);
  }
  prev_speed = cur_speed;
}