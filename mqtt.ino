
void updateCurrentTemperature(){
  //every 2 minutes
  if( (millis() - lastTempUpdate) >= TEMPERATURE_UPDATE_PERIOD){
    lastTempUpdate = millis();
    if (!mqttClient.connected()) {
      mqtt_connect();
    }
    float curr_temp = currentTemperature;
    int retries = 0;
    //try to read the temperature up to 5 times to account for delays
    while(currentTemperature == curr_temp and retries < 5){
      mqttClient.loop();
      mqttClient.publish("homeassistant/temperature/status", "");
      delay(1000);
      retries++;
    }
    Serial.print(F("Updating Temperature: T = "));
    Serial.println(currentTemperature);
  }
}


void mqtt_connect() {
  int retries = 0;
  while (!mqttClient.connected()) {
    if(retries < 5) {
      Serial.print(F("Attempting MQTT connection..."));
      if (mqttClient.connect("esp8266", mqtt_user, mqtt_pass)) {
        Serial.println(F("connected"));
      } 
      else {
        Serial.print(F("failed, rc="));
        Serial.print(mqttClient.state());
        Serial.println(F(" try again in 5 seconds"));
        retries++;
        delay(5000);
      }
    }
    if(retries > 5) {
      ESP.restart();
    }
  }
  mqttClient.subscribe("homeassistant/temperature/status");
}

void callback(char* topic, byte* payload, unsigned int length) {
  char buffer[length];
  //get temperature value from home assistant
  if (strcmp(topic, "homeassistant/temperature/status") == 0) {
    Serial.print(F("Message arrived ["));
    Serial.print(topic);
    Serial.println(F("]"));
    for (int i = 0; i < length; i++) {
      buffer[i] = (char) payload[i];
    }
    buffer[length] = '\0';
    if (length > 0)
      currentTemperature = std::stof(String(buffer).c_str());
  }
}

