#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP32Servo.h>
#include <freertos/queue.h>
#include <WiFi.h>
#include <Adafruit_MQTT.h>
#include <Adafruit_MQTT_Client.h>
#define WLAN_SSID "GITAM"
#define WLAN_PASS "Gitam$$123"

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pins
#define POT 34
#define LED 13
#define BUZZER 12
#define SERVO_PIN 27

Servo myServo;
bool wifiConnected = true;
bool mqttConnected = true;
String systemStatus = "OFFLINE";

QueueHandle_t sensorQueue;

int sensorValue = 0;

//---------------- SENSOR TASK ----------------
void sensorTask(void *parameter) {

  while (true) {

    sensorValue = analogRead(POT);
    if (systemStatus == "OFFLINE") {
      xQueueSend(sensorQueue, &sensorValue, 0);
    }
    if (sensorValue > 2000) {

      digitalWrite(LED, HIGH);

      tone(BUZZER, 1000);

      myServo.write(90);

    } else {

      digitalWrite(LED, LOW);

      noTone(BUZZER);

      myServo.write(0);
    }

    vTaskDelay(100 / portTICK_PERIOD_MS);
  }
}

//---------------- DISPLAY TASK ----------------
void displayTask(void *parameter) {

  while (true) {

    display.clearDisplay();

    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println("Sensor");

    display.setTextSize(2);
    display.setCursor(20, 20);
    display.println(sensorValue);
    display.setTextSize(1);
    display.println(systemStatus);
    if (systemStatus == "OFFLINE") {
      display.println("LOGGING OFFLINE");
    }
    if (sensorValue > 2000)
      display.println("ALERT");

    display.display();

    vTaskDelay(500 / portTICK_PERIOD_MS);
  }
}

//---------------- HEART TASK ----------------
void heartTask(void *parameter) {

  while (true) {

    Serial.print("Sensor Value: ");
    Serial.println(sensorValue);

    vTaskDelay(1000 / portTICK_PERIOD_MS);
  }
}
//---------------- OFFLINE TASK ----------------
void offlineTask(void *parameter) {

  while (true) {

    if (!wifiConnected) {
      systemStatus = "OFFLINE";
    }
    else if (!mqttConnected) {
      systemStatus = "DEGRADED";
    }
    else {
      systemStatus = "ONLINE";
      int storedValue;
      while (xQueueReceive(sensorQueue, &storedValue, 0) == pdPASS) {
        Serial.print("Uploading Stored Value: ");
        Serial.println(storedValue);
      }
    }

    Serial.print("System Status: ");
    Serial.println(systemStatus);

    vTaskDelay(2000 / portTICK_PERIOD_MS);
  }
}

void setup() {

  Serial.begin(115200);

  pinMode(LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  myServo.attach(SERVO_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {

    Serial.println("OLED Failed");

    while (true);
  }

  display.clearDisplay();
  display.display();
  sensorQueue = xQueueCreate(20, sizeof(int));
  xTaskCreate(
    sensorTask,
    "Sensor",
    2048,
    NULL,
    1,
    NULL
  );

  xTaskCreate(
    displayTask,
    "Display",
    2048,
    NULL,
    1,
    NULL
  );

  xTaskCreate(
    heartTask,
    "Monitor",
    2048,
    NULL,
    1,
    NULL
  );

  xTaskCreate(
    offlineTask,
    "Offline",
    2048,
    NULL,
    1,
    NULL
  );
}

void loop() {

}



















































































































































































































































