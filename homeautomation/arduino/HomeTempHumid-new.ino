
// (C) Tom Brusehaver 2026 
// Open Source share and share alike. 
// 
// Room monitor system,  NodeMCU controlled over MQTT (node-red)
//
 * The board selected in the IDE is lolin(WeMos) D1 Mini lite. Standard everything 
 * 
// 

#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <PubSubClientTools.h>

#include <ArduinoJson.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include "DHT_Async.h"

const char* room="sunroom";
//const char* room="garage";
//const char* room="diningroom";
//const char* room="lowerlevel";
//const char* room="upstairs";
//const char* room="basement";

// sending ------------
String tempTopic = String(room)+"/temperature";
String humidTopic = String(room)+"/humidity"; 
// subscribing
String line1Topic = String(room)+"/line1";
String ledTopic = String(room)+"/led";    //     led on/off

//const char* ssid = "raspi-webgui";
//const char* password = "xxxxxxxxx";
const char* ssid = "homeInternet_3";
const char* password = "homehomehome3a";
// const char* MQTT_SERVER = "10.3.141.1";
const char* MQTT_SERVER = "192.168.12.220";

/** Global Values **/
long lastMsg = 0;
long publishDelay = 20000;   // 20 seconds between publishing. 

String state="off";   // led state - subscribe
String line1="uninitialized";

WiFiClient espClient;
PubSubClient client(MQTT_SERVER, 1883, espClient);
PubSubClientTools mqtt(client);


/* Uncomment according to your sensortype. */
//#define DHT_SENSOR_TYPE DHT_TYPE_11
//#define DHT_SENSOR_TYPE DHT_TYPE_21
#define DHT_SENSOR_TYPE DHT_TYPE_22


#define MQTT_Name "WallControl"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64 // Change to 32 if text looks vertically stretched

// Your PCB's custom I2C pins
#define OLED_SDA 12 // D6
#define OLED_SCL 13 // D7

static const int DHT_SENSOR_PIN = 14;
DHT_Async dht_sensor(DHT_SENSOR_PIN, DHT_SENSOR_TYPE);


Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

void setup() {
  Serial.begin(115200);
  pinMode(BUILTIN_LED, OUTPUT);     // Initialize the BUILTIN_LED pin as an output

  // Initialize I2C on D6 (GPIO 12) and D7 (GPIO 13) BEFORE display.begin()
  Wire.begin(OLED_SDA, OLED_SCL);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  else
  {
    Serial.println("SSD1306 allocation successful");
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.setCursor(0, 24);
  display.println("Line 2: Middle");
  display.setCursor(0, 54);
  display.println("Line 3: Bottom (64px)");
  display.display();

  setup_wifi();
  String s = "";
    // Connect to MQTT
  Serial.print(s+"Connecting to MQTT: "+MQTT_SERVER+" ... ");
  if (client.connect(MQTT_Name)) {
    Serial.println("connected");
  } else {
    Serial.println(s+"failed, rc="+client.state());
  }

  mqtt.subscribe(line1Topic, line1_subscriber);
  mqtt.subscribe(ledTopic, led_subscriber);
}

void setup_wifi() 
{
  delay(10);
  // We start by connecting to a WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}

//////////////////////////////////////////////////////////////////////////
//////////  MQTT Stuff ///////////////////////////////////////////////////

void reconnect()
{
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect(MQTT_Name)) {
      Serial.println("connected");
      // Once connected, publish an announcement...
      client.publish("outTopic", "Wall connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
  
  mqtt.subscribe(line1Topic, line1_subscriber);
  mqtt.subscribe(ledTopic, led_subscriber);
}

void publisher(float temperature, float humidity) {
  long now = millis();
  if (now - lastMsg > publishDelay) 
  {
    lastMsg = now;  

    String val = String(temperature);
    mqtt.publish(tempTopic, val);

    val = String(humidity);
    mqtt.publish(humidTopic, val);
  }
}

float degCtoF(float deg)
{
  return (deg * 9.0 / 5.0) + 32.0;
}


/*
 * Poll for a measurement, keeping the state machine alive.  Returns
 * true if a measurement is available.
 */
static bool measure_environment(float *temperature, float *humidity) {
    static unsigned long measurement_timestamp = millis();

    /* Measure once every four seconds. */
    //Serial.print(millis());
    //Serial.print("  =  ");
    //Serial.println(measurement_timestamp);
    
    if (millis() - measurement_timestamp > 4000ul) {
        if (dht_sensor.measure(temperature, humidity)) {
            measurement_timestamp = millis();
            return (true);
        }
    }

    return (false);
}


void loop() {
     float temperature;
    float humidity;

    //Serial.println("Loop 1.");
    
    client.loop();


    /* Measure temperature and humidity.  If the functions returns
       true, then a measurement is available. */
    if (measure_environment(&temperature, &humidity)) {
        Serial.print("T = ");
        Serial.print(temperature, 1);
        Serial.print(" deg. C, H = ");
        Serial.print(humidity, 1);
        Serial.println("%");

        display.clearDisplay();
        display.setTextSize(1);
        display.setTextColor(SSD1306_WHITE);
        display.setCursor(0, 0);
        display.println(line1);
        // line 2 and 3 are for temp and humid display
        display.setCursor(0, 24);
        display.print("T = ");
        display.println(temperature);
        display.setCursor(0, 54);
        display.print("H = ");
        display.println(humidity);
        display.display();
 
        publisher(temperature, humidity);
        //Serial.println("displayed and published");
    }
}


/**
 * Update line 1, display
 */
void line1_subscriber(String topic, String message) {
  Serial.println("Message arrived in line 1 ["+topic+"] "+message);

  line1=message;

  // display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.display();
}

void led_subscriber(String topic, String message) {
  Serial.println("Message arrived in function 1 ["+topic+"] "+message);
  if (message.equals("on"))
  {
    digitalWrite(BUILTIN_LED, LOW);   // LED on 
    state = "on";
  }
  else
  {
    digitalWrite(BUILTIN_LED, HIGH);
    state="off";
  }
}
