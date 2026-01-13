#ifdef ESP8266
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif

#include <PubSubClient.h>
#include <WiFiClient.h>

WiFiClient espClient;
PubSubClient client(espClient);

//*****************Software Serial******************//
char  input_ = '0';
char first_char = 0;
bool valid_flag = 0;
bool start_receive = 0;
bool uart_data_received = 0;
char buff_data[200] = {0x00,};
char temp_buff[200] = {0x00,};
unsigned int rx_counter = 0;

char ssid[] = "ShreyasS10";
char pass[] = "mumbai26";

// ThingSpeak MQTT Settings
const char* mqtt_server = "mqtt3.thingspeak.com";
const char* clientID = "FD0QMjUlAiMCPTAoHwU4KgA";
const char* username = "FD0QMjUlAiMCPTAoHwU4KgA";
const char* password = "TLfhIi6o6VKlLaXl2pIzWIHk";

// Your ThingSpeak Write API Key
const char* writeAPIKey = "4TIO0O6S8579SG9F";

// ThingSpeak channel ID
const char* channelID = "2945216";

// MQTT publishing topic
const char* publishTopic = "channels/2945216/publish";

// MQTT subscribe topics for all fields
const char* subscribeTopic1 = "channels/2945216/subscribe/fields/field1";
const char* subscribeTopic2 = "channels/2945216/subscribe/fields/field2";
const char* subscribeTopic3 = "channels/2945216/subscribe/fields/field3";
const char* subscribeTopic4 = "channels/2945216/subscribe/fields/field4";
const char* subscribeTopic5 = "channels/2945216/subscribe/fields/field5";
const char* subscribeTopic6 = "channels/2945216/subscribe/fields/field6";
const char* subscribeTopic7 = "channels/2945216/subscribe/fields/field7";

// Array to hold the latest values received from each field
String fieldValues[7] = {"0", "0", "0", "0", "0", "0", "0"};

const unsigned long postingInterval = 20L * 1000L; // Post data every 20 seconds

//******************* Sensor Data Variable****************************//
float lat = 19.0760;       // Example latitude
float long_ = 72.8777;     // Example longitude
float temp = 24.50;        // Temperature
int weight = 3;            // Weight
String dt = "03052025100500"; // Date string
int tt = 2;                // Travel time
int wt = 2;                // Waiting time

//------------------------ Variables-----------------------------------

unsigned long lastUploadedTime = 0;

void setup_wifi() 
{
  delay(10);
  Serial.print("\nConnecting to ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  randomSeed(micros());
  Serial.println("\nWiFi connected\nIP address: ");
  Serial.println(WiFi.localIP());
}

//=====================================
void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");

    // Connect to ThingSpeak MQTT broker
    if (client.connect(clientID, username, password)) {
      Serial.println("connected");

      // Subscribe to all field updates
      client.subscribe(subscribeTopic1);
      client.subscribe(subscribeTopic2);
      client.subscribe(subscribeTopic3);
      client.subscribe(subscribeTopic4);
      client.subscribe(subscribeTopic5);
      client.subscribe(subscribeTopic6);
      client.subscribe(subscribeTopic7);

      Serial.println("Subscribed to all field topics");

    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

//=======================================
// Helper function to get field number from topic
int getFieldNumber(const char* topic) {
  if (strstr(topic, "field1")) return 1;
  if (strstr(topic, "field2")) return 2;
  if (strstr(topic, "field3")) return 3;
  if (strstr(topic, "field4")) return 4;
  if (strstr(topic, "field5")) return 5;
  if (strstr(topic, "field6")) return 6;
  if (strstr(topic, "field7")) return 7;
  return 0; // Not found
}

//=======================================
// This function is called when a message is received on a subscribed topic
void callback(char* topic, byte* payload, unsigned int length) {
  // Create a string from the payload
  char message[length + 1];
  for (unsigned int i = 0; i < length; i++) {
    message[i] = (char)payload[i];
  }
  message[length] = '\0';  // Null-terminate the string

  // Get the field number from the topic
  int fieldNum = getFieldNumber(topic);

  if (fieldNum > 0 && fieldNum <= 7) {
    // Store the received value
    fieldValues[fieldNum - 1] = String(message);

    Serial.print("Field ");
    Serial.print(fieldNum);
    Serial.print(" updated: ");
    Serial.println(message);

    // Process specific field data as needed
    switch (fieldNum) {
      case 1: // Latitude
        lat = fieldValues[0].toFloat();
        Serial.println("Updated latitude: " + String(lat));
        break;
      case 2: // Longitude
        long_ = fieldValues[1].toFloat();
        Serial.println("Updated longitude: " + String(long_));
        break;
      case 3: // Temperature
        temp = fieldValues[2].toFloat();
        Serial.println("Updated temperature: " + String(temp));
        break;
      case 4: // Weight
        weight = fieldValues[3].toInt();
        Serial.println("Updated weight: " + String(weight));
        break;
      case 5: // Date/Time
        dt = fieldValues[4];
        Serial.println("Updated date/time: " + dt);
        break;
      case 6: // Travel time
        tt = fieldValues[5].toInt();
        Serial.println("Updated travel time: " + String(tt));
        break;
      case 7: // Waiting time
        wt = fieldValues[6].toInt();
        Serial.println("Updated waiting time: " + String(wt));
        break;
    }

    // You can add additional actions here based on the received values
  }
}

//========================================= setup
void setup()
{
  Serial.begin(9600);
  Serial2.begin(9600);
//  while (!Serial) delay(1);

  setup_wifi();
  client.setServer(mqtt_server, 1883);
  client.setCallback(callback);  // Set the callback function for incoming messages
}

//========================================= loop
void loop()
{
  if (Serial2.available() > 0)
  {
    //    Serial.println("in serial");
    input_ = Serial2.read();
    //    Serial.print(input_);
    rcvd_string(input_);
  }

  if (uart_data_received)
  {
    uart_data_received = 0;
    Serial.print("stm32 data:");
    Serial.println(buff_data);
    memset(temp_buff, '\0', sizeof(temp_buff));
    strcpy(temp_buff, buff_data);
    memset(buff_data, '\0', sizeof(buff_data));
    stm32_data_parser(temp_buff);
  }

  if (!client.connected()) reconnect();
  client.loop();  // This is important to process incoming messages

  if (millis() - lastUploadedTime > postingInterval) {
    // Format data for all fields with proper ampersands between fields
    String payload = String("field1=") + String(lat) +
                     "&field2=" + String(long_) +
                     "&field3=" + String(temp) +
                     "&field4=" + String(weight) +
                     "&field5=" + String(dt) +
                     "&field6=" + String(tt) +
                     "&field7=" + String(wt) +
                     "&status=MQTTPUBLISH&api_key=" + writeAPIKey;

    // Publish to ThingSpeak
    Serial.println("Publishing data to ThingSpeak...");

    if (client.publish(publishTopic, payload.c_str())) {
      Serial.println("Publish successful");

      // Print a summary of all field values
      //      Serial.println("Current values:");
      //      Serial.println("Latitude: " + String(lat));
      //      Serial.println("Longitude: " + String(long_));
      //      Serial.println("Temperature: " + String(temp));
      //      Serial.println("Weight: " + String(weight));
      //      Serial.println("Date/Time: " + dt);
      //      Serial.println("Travel Time: " + String(tt));
      //      Serial.println("Waiting Time: " + String(wt));

    } else {
      Serial.println("Publish failed");
    }

    lastUploadedTime = millis();
  }
}

void rcvd_string(char temp)
{
  if (first_char == 1 && temp != '|' && valid_flag == 1)
  {
    first_char = 0;
    valid_flag = 0;
    rx_counter = 0;
  }
  if (first_char == 0 &&  temp == '$')
  {
    first_char = 1;
    valid_flag = 1;
    buff_data[0] = temp;
    rx_counter = 1;
    //start_receive = 1;
  }
  if (first_char == 1 && temp == '|')
  {
    first_char = 2;
    start_receive = 1;
  }
  if (start_receive)
  {
    buff_data[rx_counter] = temp;
    if (temp == '\n' && buff_data[rx_counter - 1] == '\r')
    {
      start_receive = 0;
      first_char = 0;
      rx_counter = 0;
      valid_flag = 0;
      uart_data_received = true;
    }
    rx_counter = rx_counter + 1;
  }
}

void stm32_data_parser(char master_buff[])
{
  char *p3;
  char slave[20][10] = {'\0', '\0'};
  int index = 0;
  p3 = strtok(master_buff, "|");
  while (p3 != NULL)
  {
    strcpy(slave[index], p3);
    index++;
    Serial.print(p3);
    //Serial.print(slave[index]);
    //Serial.println(index);
    p3 = strtok(NULL, "|");
  }
  //  Serial.println(slave[14]);
  lat = atoi(slave[1]);
  long_ = atoi(slave[2]);
  temp = atoi(slave[3]);
  weight = atoi(slave[4]);
  dt = slave[5];
  tt = atoi(slave[6]);
  wt = atoi(slave[7]);
  Serial.print("lat:");
  Serial.println(lat);
}
