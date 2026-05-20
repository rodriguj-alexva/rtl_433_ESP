/*
 Basic rtl_433_ESP example for OOK/ASK Devices

 Added using LCD for packet output
*/

#include <ArduinoJson.h>
#include <ArduinoLog.h>
#include <rtl_433_ESP.h>

#ifndef RF_MODULE_FREQUENCY
#  define RF_MODULE_FREQUENCY 433.92
#endif

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// T3 V1.6.1 Pin Definitions
#define OLED_SDA 21
#define OLED_SCL 22
#define LOCAL_OLED_RST -1 // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// Initialize display using the custom pins
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, LOCAL_OLED_RST);

#define JSON_MSG_BUFFER 512

char messageBuffer[JSON_MSG_BUFFER];

rtl_433_ESP rf; // use -1 to disable transmitter

int count = 0;

void rtl_433_Callback(char* message) {
  JsonDocument jsonDocument;
  deserializeJson(jsonDocument,message);
  logJson(jsonDocument);
  count++;
}

int pktReceivedFlag = 0;
char pktModelBuf[128];
float tempC;
int humidity;

void logJson(JsonDocument jsondata) {
#if defined(ESP8266) || defined(ESP32) || defined(__AVR_ATmega2560__) || defined(__AVR_ATmega1280__)
  char JSONmessageBuffer[measureJson(jsondata) + 1];
  serializeJson(jsondata, JSONmessageBuffer, measureJson(jsondata) + 1);
#else
  char JSONmessageBuffer[JSON_MSG_BUFFER];
  serializeJson(jsondata, JSONmessageBuffer, JSON_MSG_BUFFER);
#endif
#if defined(setBitrate) || defined(setFreqDev) || defined(setRxBW)
  Log.setShowLevel(false);
  Log.notice(F("."));
  Log.setShowLevel(true);
#else
  Log.notice(F("X Received message : %s" CR), JSONmessageBuffer);
  
  const char* pktModel = jsondata["model"] | "unknown";
  strcpy( pktModelBuf, pktModel);

  tempC = jsondata["temperature_C"] | NAN;
  humidity = jsondata["humidity"] | -1;
  pktReceivedFlag = 1;
    
//  display.clearDisplay();
//  display.setCursor(0, 0);
//  display.println(pktModel);
//  display.println(tempC);
//  display.println(humidity);
//  display.display();

#endif
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  // Initialize I2C with the specific pins for LILYGO T3
  Wire.begin(OLED_SDA, OLED_SCL);
  delay(100);

  int oled_ok = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  Serial.printf("display.begin = %s\n", oled_ok ? "OK" : "FAILED");
  
//  // Clear the buffer
  display.clearDisplay();
//
//  // Draw a test message
  display.setTextSize(1);      
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("LILYGO T3 V1.6.1"));
//  display.println(F("OLED Test"));
//  display.println(F("----------------"));
//  display.println(F("SDA: 21  SCL: 22"));
  display.display();
  
  Serial.printf("Free heap: %u\n", ESP.getFreeHeap());
  Serial.printf("Largest block: %u\n", ESP.getMaxAllocHeap());
    		
#ifndef LOG_LEVEL
  LOG_LEVEL_SILENT
#endif
  Log.begin(LOG_LEVEL, &Serial);
  Log.notice(F(" " CR));
  Log.notice(F("****** setup ******" CR));
  rf.initReceiver(RF_MODULE_RECEIVER_GPIO, RF_MODULE_FREQUENCY);
  rf.setCallback(rtl_433_Callback, messageBuffer, JSON_MSG_BUFFER);
  rf.enableReceiver();
  Log.notice(F("****** setup complete ******" CR));
  rf.getModuleStatus();
}

unsigned long uptime() {
  static unsigned long lastUptime = 0;
  static unsigned long uptimeAdd = 0;
  unsigned long uptime = millis() / 1000 + uptimeAdd;
  if (uptime < lastUptime) {
    uptime += 4294967;
    uptimeAdd += 4294967;
  }
  lastUptime = uptime;
  return uptime;
}

int next = uptime() + 30;

#if defined(setBitrate) || defined(setFreqDev) || defined(setRxBW)

#  ifdef setBitrate
#    define TEST    "setBitrate" // 17.24 was suggested
#    define STEP    2
#    define stepMin 1
#    define stepMax 300
// #    define STEP    1
// #    define stepMin 133
// #    define stepMax 138
#  elif defined(setFreqDev) // 40 kHz was suggested
#    define TEST    "setFrequencyDeviation"
#    define STEP    1
#    define stepMin 5
#    define stepMax 200
#  elif defined(setRxBW)
#    define TEST "setRxBandwidth"

#    ifdef defined(RF_SX1276) || defined(RF_SX1278)
#      define STEP    5
#      define stepMin 5
#      define stepMax 250
#    else
#      define STEP    5
#      define stepMin 58
#      define stepMax 812
// #      define STEP    0.01
// #      define stepMin 202.00
// #      define stepMax 205.00
#    endif
#  endif
float step = stepMin;
#endif

int pktCount = 0;

void loop() {
    if (pktReceivedFlag == 1) {
    	Serial.println("LOOP LOOP");
    	
    	++pktCount;
    	
    	display.clearDisplay();
    	display.setCursor(0, 0);
    	display.print(F("pkt count "));
    	display.println(pktCount);
    	display.print(F("model "));
    	display.println(pktModelBuf);
    	
    	float tempF = tempC * 9.0 / 5.0 + 32.0;
    	display.print(F("temp F "));
    	display.println(tempF);
    	
    	if (humidity > 0) {
    		display.print(F("hum "));
    		display.println(humidity);
    	}
    	display.display();
    	pktReceivedFlag = 0;
    }
    
  rf.loop();
#if defined(setBitrate) || defined(setFreqDev) || defined(setRxBW)
  char stepPrint[8];
  if (uptime() > next) {
    next = uptime() + 120; // 60 seconds
    dtostrf(step, 7, 2, stepPrint);
    Log.notice(F(CR "Finished %s: %s, count: %d" CR), TEST, stepPrint, count);
    step += STEP;
    if (step > stepMax) {
      step = stepMin;
    }
    dtostrf(step, 7, 2, stepPrint);
    Log.notice(F("Starting %s with %s" CR), TEST, stepPrint);
    count = 0;

    int16_t state = 0;
#  ifdef setBitrate
    state = rf.setBitRate(step);
    RADIOLIB_STATE(state, TEST);
#  elif defined(setFreqDev)
    state = rf.setFrequencyDeviation(step);
    RADIOLIB_STATE(state, TEST);
#  elif defined(setRxBW)
    state = rf.setRxBandwidth(step);
    if ((state) != RADIOLIB_ERR_NONE) {
      Log.notice(F(CR "Setting  %s: to %s, failed" CR), TEST, stepPrint);
      next = uptime() - 1;
    }
#  endif

    rf.receiveDirect();
    // rf.getModuleStatus();
    


  }
#endif
}