#include <Arduino.h>
#include <Notecard.h>
#include <NotecardPseudoSensor.h>

// Include the Standard libraries
#include <stdint.h>
#include <stdlib.h>

using namespace blues;

// configuring an Arduino sketch to output Serial data over STLINK interface
#define serialDebug Serial
HardwareSerial stlinkSerial(PIN_VCP_RX, PIN_VCP_TX);

#define txRxPinsSerial Serial1

#define productUID "de.hotmail.cgarzon:weather_monitor"

Notecard notecard;
NotecardPseudoSensor sensor(notecard);

unsigned char data[4] = {};
float distance;

void setup()
{
  notecard.begin();
  
  // Initialize the UART for the ultrasonic sensor
  txRxPinsSerial.begin(9600);

  #ifdef serialDebug
  stlinkSerial.begin(115200);
  const size_t usb_timeout_ms = 3000;
  for (const size_t start_ms = millis(); !stlinkSerial && (millis() - start_ms) < usb_timeout_ms;)
    ;
  #endif
  
  notecard.setDebugOutputStream(stlinkSerial);
  stlinkSerial.println("Hello World (Setup)");

  
  {
    J *req = notecard.newRequest("hub.set");
    if (req != NULL) {
      JAddStringToObject(req, "product", productUID);
      JAddStringToObject(req, "mode", "continuous");
      notecard.sendRequest(req);
    }
  }
}

void loop()
{
  delay(2000);
  stlinkSerial.println("Empieza el loop");

   do {
    for (int i = 0; i < 4; i++)
    {
      data[i] = txRxPinsSerial.read();
      stlinkSerial.println(data[i]);
    }
  } while (txRxPinsSerial.read() == 0xff);

    txRxPinsSerial.flush();
  
    int sum;
    sum = (data[0] + data[1] + data[2]) & 0x00FF;
    stlinkSerial.print("distance=");
    stlinkSerial.println((data[1] << 8) + data[2]);

    if (sum == data[3])
    {
      distance = (data[1] << 8) + data[2];
      if (distance > 280)
      {
        stlinkSerial.print("distance=");
        stlinkSerial.print(distance / 10);
        stlinkSerial.println("cm");
      } else
      {
        stlinkSerial.println("Below the lower limit");
      }
    } else stlinkSerial.println("ERROR");
  

  float temperature = sensor.temp();
  float humidity = sensor.humidity();

  stlinkSerial.print("Temperature = ");
  stlinkSerial.print(temperature);
  stlinkSerial.println(" *C");
  stlinkSerial.print("Humidity = ");
  stlinkSerial.print(humidity);
  stlinkSerial.println(" %");

  delay(15000);

  {
    J *req = notecard.newRequest("note.add");
    if (req != NULL) {
      JAddStringToObject(req, "file", "sensors.qo");
      JAddBoolToObject(req, "sync", true);
      J *body = JAddObjectToObject(req, "body");
      if (body) {
        JAddNumberToObject(body, "temp", temperature);
        JAddNumberToObject(body, "humidity", humidity);
      }
      notecard.sendRequest(req);
    }
  }

}