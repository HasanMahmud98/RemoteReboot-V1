#include <EEPROM.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <WiFiManager.h> // WiFiManager by tzapu
#include <ArduinoJson.h>
#define IP_ADDRESS_START 10  // Starting address in EEPROM for saving IP configuration
#define EEPROM_SIZE 512
#define PASSWORD_ADDRESS 0
#define BUTTON_PIN 12
#define LED_PIN 5
#define SENSOR_PIN 14
// IP address variables
IPAddress savedIP;
IPAddress savedGateway;
IPAddress savedSubnet;
IPAddress savedDNS;
unsigned long sessionStartTime = 0;
const unsigned long sessionTimeout = 120000; // 10 minutes

String sessionToken = ""; // Global variable to hold the session token
unsigned long buttonPressStartTime = 0;
bool buttonHeld = false;
const unsigned long holdTime = 5000;
// API key for validation
const char* apiKey = "df6fg45ds98w4er643244tgfx6bc4b";
// Web server and WebSocket server
ESP8266WebServer server(9980);
WebSocketsServer webSocket = WebSocketsServer(9981);

bool isAuthenticated = false;
bool ledState = false;
const String validEmail = "cpsd.rnd@gmail.com";
const String validPassword = "12345678";
String npassword;

// Function to handle incoming WebSocket messages
/*void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  if (type == WStype_TEXT) {
    String message = String((char *)payload).substring(0, length);
    Serial.println("Received WebSocket message: " + message);
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, message);

    if (error) {
      Serial.println("Invalid JSON received");
      return;
    }

    if (isAuthenticated && doc.containsKey("button")) {
      ledState = doc["button"];
      Serial.print("ledState:");
      Serial.println(ledState);
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      Serial.println(ledState ? "LED ON" : "LED OFF");
    }
    sendSensorDataToClient(num);
  }
}*/
void webSocketEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  if (type == WStype_TEXT) {
    String message = String((char *)payload).substring(0, length);
    Serial.println("Received WebSocket message: " + message);
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, message);

    if (error) {
      Serial.println("Invalid JSON received");
      return;
    }

    if (doc.containsKey("token")) {
      String token = doc["token"];
      if (token != sessionToken) {
        Serial.println("Invalid session token");
        return;
      }
    } else {
      Serial.println("Missing session token");
      return;
    }

    if (isAuthenticated && doc.containsKey("button")) {
      ledState = doc["button"];
      Serial.print("ledState:");
      Serial.println(ledState);
      digitalWrite(LED_PIN, ledState ? HIGH : LOW);
      Serial.println(ledState ? "LED ON" : "LED OFF");
    }
    //sendSensorDataToClient(num);
  }
}



/*void handleLogin() {
  checkHeader();

  if (server.method() == HTTP_POST) {
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));
    if (error) {
      server.send(400, "application/json", "{\"authenticated\":false}");
      return;
    }

    String email = doc["email"];
    String password = doc["password"];
    String savedPassword = readPassword();
    if (email == validEmail && password == savedPassword) {
      isAuthenticated = true;
      server.send(200, "application/json", "{\"authenticated\":true, \"sessionID\":\"12345\"}");
    } else {
      server.send(200, "application/json", "{\"authenticated\":false}");
    }
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}*/
void handleLogin() {
  checkHeader();

  if (server.method() == HTTP_POST) {
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));
    if (error) {
      server.send(400, "application/json", "{\"authenticated\":false}");
      return;
    }

    String email = doc["email"];
    String password = doc["password"];
    String savedPassword = readPassword();
    if (email == validEmail && password == savedPassword) {
      isAuthenticated = true;
      sessionStartTime = millis();
      sessionToken = generateToken(); // Generate a session token
      String jsonResponse = "{\"authenticated\":true, \"sessionID\":\"" + sessionToken + "\"}";
      server.send(200, "application/json", jsonResponse);
    } else {
      server.send(200, "application/json", "{\"authenticated\":false}");
    }
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}


void handleFindDevice() {
  checkHeader();
  if (server.method() == HTTP_POST) {
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));
    if (error) {
      server.send(400, "application/json", "{\"authenticated\":false}");
      return;
    }

    String header = doc["RemoteReboot"];
    if (header == "0001") {
      server.send(200, "application/json", "{\"RemoteReboot\":\"uf83kjfue8RemoteReboot40kdyu6tfj\", \"sessionID\":\"12345\"}");
    } else {
      server.send(200, "application/json", "{\"RemoteReboot\":false}");
    }
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}

void handleSetting() {
  checkHeader();
  if (server.method() == HTTP_POST) {
    StaticJsonDocument<200> doc;
    DeserializationError error = deserializeJson(doc, server.arg("plain"));
    if (error) {
      server.send(400, "application/json", "{\"authenticated\":false}");
      return;
    }

    String npassword = doc["password"];
    if (isAuthenticated) {
      saveDefaultPassword(npassword);
      String jsonResponse = "{\"pass\":\"" + npassword + "\"}";
      server.send(200, "application/json", jsonResponse);
    } else {
      server.send(401, "application/json", "{\"authenticated\":false}");
    }
  } else {
    server.send(405, "text/plain", "Method Not Allowed");
  }
}

void setup() {
  Serial.begin(115200);

  // Pin modes
  pinMode(LED_PIN, OUTPUT);
  pinMode(SENSOR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT);
  digitalWrite(LED_PIN, LOW);
  EEPROM.begin(EEPROM_SIZE);
    // Read saved IP configuration
  readNetworkConfig();

  // If an IP is stored, use it to configure the ESP
  if (isIPStored()) {
    WiFi.config(savedIP, savedGateway, savedSubnet, savedDNS);
    Serial.println("Using saved static IP:");
    Serial.print("IP: "); Serial.println(savedIP);
    Serial.print("Gateway: "); Serial.println(savedGateway);
    Serial.print("Subnet: "); Serial.println(savedSubnet);
    Serial.print("DNS: "); Serial.println(savedDNS);
  } else {
    Serial.println("No static IP saved. Using DHCP to get IP.");
  }
  // WiFiManager for configuration
  //WiFiManager wifiManager;
  //wifiManager.autoConnect("ESP8266_AP");
      WiFiManager wm;

    // reset settings - wipe stored credentials for testing
    // these are stored by the esp library
    // wm.resetSettings();

    // Automatically connect using saved credentials,
    // if connection fails, it starts an access point with the specified name ( "AutoConnectAP"),
    // if empty will auto generate SSID, if password is blank it will be anonymous AP (wm.autoConnect())
    // then goes into a blocking loop awaiting configuration and will return success result

    bool res;
    // res = wm.autoConnect(); // auto generated AP name from chipid
    // res = wm.autoConnect("AutoConnectAP"); // anonymous ap
       res = wm.autoConnect("Remote Reboot"); // password protected ap

    if(!res) {
        Serial.println("Failed to connect");
        // ESP.restart();
    } 
    else {
        //if you get here you have connected to the WiFi    
        Serial.println("connected...yeey :)");
    }
    // If no static IP is stored, save the current IP as static
  if (!isIPStored()) {
    IPAddress currentIP = WiFi.localIP();
    IPAddress currentGateway = WiFi.gatewayIP();
    IPAddress currentSubnet = WiFi.subnetMask();
    IPAddress currentDNS = WiFi.dnsIP();

    saveNetworkConfig(currentIP, currentGateway, currentSubnet, currentDNS);
    Serial.println("Saved new static IP:");
    Serial.println(currentIP);
  }
  // Start WebSocket server
  webSocket.begin();
  webSocket.onEvent(webSocketEvent);
  // Collect headers that you want to check for
  const char* headerKeys[] = {"Authorization", "If-None-Match", "Header"};
  server.collectHeaders(headerKeys, sizeof(headerKeys) / sizeof(headerKeys[0]));

  // Configure server routes
  server.on("/login", handleLogin);
  server.on("/FindDevice", handleFindDevice);
  server.on("/Setting", handleSetting);

  server.begin();
  Serial.println("Server started");
}

void loop() {
  server.handleClient();
  webSocket.loop();
  sendSensorDataToClient(0);
  //sendSensorData();
  if (isAuthenticated && millis() - sessionStartTime > sessionTimeout) {
    isAuthenticated = false;
    sessionToken = "";
    Serial.println("Session expired");
  }

  int buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == HIGH && !buttonHeld) {
    if (buttonPressStartTime == 0) {
      buttonPressStartTime = millis();
    } else if (millis() - buttonPressStartTime > holdTime) {
      buttonHeld = true;
      //digitalWrite(LED_PIN, HIGH);
      //delay(500);
      //digitalWrite(LED_PIN, LOW);
      delay(500);
      WiFiManager wm;
      resetEEPROM();
      saveDefaultPassword(validPassword);
      delay(10);
      wm.resetSettings();
      
      
      ESP.restart();
    }
  } else if (buttonState == LOW) {
    buttonPressStartTime = 0;
    buttonHeld = false;
  }
}

String readPassword() {
  String password = "";
  for (int i = 0; i < 8; i++) {
    char character = EEPROM.read(PASSWORD_ADDRESS + i);
    password += character;
  }
  return password;
}

void saveDefaultPassword(String newPassword) {
  for (int i = 0; i < newPassword.length(); i++) {
    EEPROM.write(PASSWORD_ADDRESS + i, newPassword[i]);
  }
  EEPROM.commit();
}
void sendSensorDataToClient(uint8_t num) {
  StaticJsonDocument<200> doc;
  
  // Example: Let's say you read a digital sensor value (e.g., a button or other digital sensor)
  bool sensorValue = digitalRead(SENSOR_PIN);  // Replace with your actual sensor pin
  
  // Create a JSON object with the sensor data
  doc["sensor"] = !sensorValue;

  // Serialize the JSON to a string
  String jsonString;
  serializeJson(doc, jsonString);

  // Send the data over WebSocket to the client
  if(isAuthenticated){
  webSocket.sendTXT(num, jsonString);}
}
