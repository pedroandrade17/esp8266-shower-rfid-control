#include <sstream>
#include <time.h>
#include <ESP8266WiFi.h>
#include <WiFiClient.h> 
#include <ESP8266HTTPClient.h>
#include <SPI.h>
#include <MFRC522.h>
#include <PubSubClient.h>
#include "secrets.h"


//---------GLOBAL VARIABLES---------
int Led_OnBoard = 2;                  // Initialize the Led_OnBoard 

const char *ssid = "YOUR_WIFI_SSID";         // Your wifi Name       
const char *password = "YOUR_WIFI_PASSWORD";  // Your wifi Password

//MQTT Server information
const char *mqttserver = "your-homeassistant.duckdns.org";
const int mqttserverport = 8883;
const char *mqtt_user = "your_mqtt_user";
const char *mqtt_pass = "your_mqtt_password";

const char *host = "XX.XX.XX.XX"; //Your pc or server (database) <--- Check if the IP changed regularly

WiFiClientSecure wifiClient;
WiFiClient wifiClientUnsecure;
PubSubClient mqttClient(wifiClient);

#define SS_PIN D2
#define RST_PIN D1
MFRC522 mfrc522(SS_PIN, RST_PIN);  // Create MFRC522 instance.
byte readcard[4];
char str[32] = "";

/* Configuration of NTP to get current datetime */
#define MY_NTP_SERVER "at.pool.ntp.org"           
#define MY_TZ "WET-0WEST-1,M3.5.0/01:00:00,M10.5.0/02:00:00" 
String current_date = "";
String current_time = "";

const unsigned long TEMPERATURE_UPDATE_PERIOD = 30000;  // period in which the current temperature value gets updated
unsigned long lastTempUpdate = 0;
unsigned long now = millis();
const int targetTemperature = 30;
float currentTemperature = 0;

const unsigned int relayON_delay = 10000;       //how much time relays stay on for
const unsigned int tempSonoffON_delay = 10000;  //how much time the temperature sonoff stays on for

struct validUser{
  String tagID;
  String name;
  String lastScanDate;
  String lastScanTime;
  int scansRemaining;
  int maxScans;
  char inUse;
}u;

validUser *user;

//----------------------------------------------------------------------
void setup() {
  pinMode(Led_OnBoard, OUTPUT);       // Initialize the Led_OnBoard pin as an output
  Serial.begin(115200);
  configTime(MY_TZ, MY_NTP_SERVER);   // Config time 
  WiFi.mode(WIFI_OFF);        //Prevents reconnection issue (taking too long to connect)
  //delay(1000);
  WiFi.mode(WIFI_STA);        //This line hides the viewing of ESP as wifi hotspot
  
  WiFi.begin(ssid, password);     //Connect to your WiFi router

  Serial.print(F("Connecting"));
  // Wait for connection
  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(Led_OnBoard, LOW);
    delay(250);
    Serial.print(F("."));
    digitalWrite(Led_OnBoard, HIGH);
    delay(250);
  }

  digitalWrite(Led_OnBoard, HIGH);
  //If connection successful show IP address in serial monitor
  Serial.println(F("\nConnected to Network/SSID on IP address: "));
  Serial.println(WiFi.localIP());  //IP address assigned to your ESP
  
  //setup tls and set ca cert as a trust anchor
  BearSSL::X509List *ca_cert = new BearSSL::X509List(CA_CERT);
  wifiClient.setTrustAnchors(ca_cert);

  //connect to home assistant mqtt broker
  mqttClient.setServer(mqttserver, mqttserverport);
  mqttClient.setCallback(callback);
  mqtt_connect();
  SPI.begin();      // Init SPI bus
  mfrc522.PCD_Init(); // Init MFRC522 card (PCD = Proximity Coupling Device)
  Serial.println(F("\nWaiting for scans...\n"));
}

void loop() {
  // update temperature every two minutes to avoid checking it everytime the system is used
  // reduced overhead time
  updateCurrentTemperature();
  // Waiting for new scan
  String tagStr = getid();
  if (tagStr != "NULL"){
    Serial.print(F(">>>>>>>>>>>>> New Scan : "));
    Serial.print(tagStr);
    Serial.println(F(" <<<<<<<<<<<<<"));
    //search database for user
    user = verifyUserExists(tagStr);
    if (user != NULL) {
      Serial.println("User found: " + String(user->name) + " - " + String(user->tagID));
      //if the user is not using a different shower
      if (user->inUse == 'N'){
        // get current datetime
        current_date = getCurrentDateString();
        current_time = getCurrentTimeString();
        Serial.println("DT: " + String(current_date) + " " + String(current_time));
        //if user has any scansRemaining or they can be refilled
        if(verifyUserRemainingScans()){
          //set inUse an update on database
          user->inUse = 'Y';
          updateDatabase();
          //verify if the temperature is at target. If not, turn on temp sonoff for 10 seconds
          if(currentTemperature < targetTemperature){
            if (!mqttClient.connected())
              mqtt_connect();
            mqttClient.publish("homeassistant/temperature/sonoff/state", "ON", false);
            Serial.println("T: " + String(currentTemperature));
            Serial.println(F("Temperature too low... Turning on temperature sonoff"));
            delay(tempSonoffON_delay);
          }
          if (!mqttClient.connected())
            mqtt_connect();
          //send mqtt message to home assistant to turn on the relay
          String mac = WiFi.macAddress();
          Serial.println(mac);
          if (mac == "XX:XX:XX:XX:XX:XX"){
            mqttClient.publish("homeassistant/relay1/state", "ON", false);
          }
          else if (mac == "YY:YY:YY:YY:YY:YY"){
            mqttClient.publish("homeassistant/relay2/state", "ON", false);
          }
          else
            Serial.println(F("Device MAC address not linked to any relay..."));
          
          //if something breaks put these code under the next if block as it was before
          delay(relayON_delay);
          //reset inUse
          user->inUse = 'N';
          updateDatabase();
        }
      }
    }
  }
  delay(500);
}

//return true if user has sufficient scansRemaining to use the system. False otherwise
//1. if the user is not at maxScans, verify if refillTime was before today. If so, reset scansRemaining to maxScans and
//update database with new 
//2. if scansRemaining is 0, do nothing
//3. reduce scansRemaining and update database
bool verifyUserRemainingScans(){
  if (user->scansRemaining >= user->maxScans){
    user->scansRemaining--;
    return true;
  }
  //convert lastScanDate and current_date strings to struct tm
  struct tm lastScanDate_tm, now_tm;
  strptime(user->lastScanDate.c_str(), "%d-%m-%Y", &lastScanDate_tm);
  strptime(current_date.c_str(), "%d-%m-%Y", &now_tm);
  //if the scansRemaining can be refilled, set them to maxScans and update the lastScanDate
  if (verify_dates(lastScanDate_tm, now_tm)){
    Serial.println(F("Refilling scans..."));
    user->lastScanDate = current_date;
    user->lastScanTime = current_time;
    user->scansRemaining = user->maxScans;
    user->scansRemaining--;
    return true;
  }
  else{
    //if scansRemaining can not be refilled return true if the user has any scansRemaining
    if (user->scansRemaining > 0){
      user->scansRemaining--;
      return true;
    }
  }
  Serial.println(F("-> 0 scans remaining for today..."));
  return false;
}

//verify if custom_tm date is at least 1 day before today (now_tm)
bool verify_dates(struct tm custom_tm, struct tm now_tm){
  if (custom_tm.tm_year < now_tm.tm_year)
    return true;
  else if (custom_tm.tm_year == now_tm.tm_year){
    if (custom_tm.tm_mon < now_tm.tm_mon)
      return true;
    else if(custom_tm.tm_mon == now_tm.tm_mon){
      if (custom_tm.tm_mday < now_tm.tm_mday)
        return true;
      else
        return false;
    }
    else
      return false;
  }
  else
    return false;
}

String getCurrentDateString(){
  time_t now;
  struct tm tm;
  struct tm *temp_ptr = &tm;

  time(&now);                       // read the current time
  localtime_r(&now, &tm);           // update the structure tm with the current time

  char s[25];
  strftime(s, sizeof(s), "%d-%m-%Y", temp_ptr);
  return s;
}

String getCurrentTimeString(){
  time_t now;
  struct tm tm;
  struct tm *temp_ptr = &tm;

  time(&now);                       // read the current time
  localtime_r(&now, &tm);           // update the structure tm with the current time

  char s[25];
  strftime(s, sizeof(s), "%H:%M", temp_ptr);
  return s;
}
