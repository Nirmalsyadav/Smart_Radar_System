#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#include "radar_config.h"
const int mqtt_port = 1884;
WiFiClient espClient;
PubSubClient client(espClient);
String uartData = "";
void setup()
{


  // USB serial communication
    Serial.begin(115200);

    // UART2 communication with STM32
    Serial2.begin(115200, SERIAL_8N1, 16, 17);

    WiFi.begin(ssid,password);

  Serial.println("Connecting to WiFi...");

  while(WiFi.status()!=WL_CONNECTED)
  {
        delay(500);
        Serial.print("");

  }

   Serial.println("\nWiFi Connected!");
     client.setServer(mqtt_server, mqtt_port);


}

void loop()

{

   if (!client.connected())
    {
        Serial.println("Connecting to MQTT...");

        if (client.connect("Smart_Radar_ESP32"))
        {
            Serial.println("MQTT Connected!");
        }
        else
        {
            Serial.print("MQTT Failed: ");
            Serial.println(client.state());
            delay(2000);
        }
    }
  while (Serial2.available() > 0)
{
    char received = Serial2.read();

    if (received == '\n')
    {
        uartData.trim();

        if (uartData.length() > 0 && client.connected())
        {
            client.publish("radar/data", uartData.c_str());
            Serial.println(uartData);
        }

        uartData = "";
    }
    else if (uartData.length() < 150)
    {
        uartData += received;
    }
}
}