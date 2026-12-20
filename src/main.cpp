
#include <FS.h> 
#include <WiFiManager.h>
#include <Ticker.h>
#include <NTPClient.h>
#include <DoubleResetDetector.h>
#include <Hash.h>
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <WiFiUdp.h>
#include <Wire.h>
#include <Ticker.h>
#include <SPI.h>
#include "ESPAsyncUDP.h"
#include <ESP8266WebServer.h>
#include <ElegantOTA.h>
#include <ESP8266mDNS.h>



#define DRD_TIMEOUT 1
#define DRD_ADDRESS 0
#define UDP_PORT 4410

const int PWM_Out1 = D6;
const int PWM_Out2 = D7;
const int Max_PWM = 255;

int Led1Value = 0;
int Led2Value = 0;
int SetLed1Value = 127;
int SetLed2Value = 127;

int LedState;
int power 	= 0;
int sunrise = 0;
int sunset = 0;
int currentime = 0;


bool Debug = true;
bool shouldSaveConfig = false;
bool debugLeds= false;
bool sunrised = false;
bool sunsetted= false;

unsigned long messageInterval = 30000;
unsigned long lastUpdate = millis();
unsigned long ota_progress_millis = 0;

DoubleResetDetector drd(DRD_TIMEOUT, DRD_ADDRESS);
Ticker wifiConnect;
WiFiUDP ntpUDP;
//NTPClient timeClient(ntpUDP);
NTPClient timeClient(ntpUDP, "europe.pool.ntp.org",3600);
String weekDays[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
AsyncUDP udp;
ESP8266WebServer server(80);



char static_ip[16] = "192.168.1.81";
char static_gw[16] = "192.168.1.1";
char static_sn[16] = "255.255.255.0";
char static_dns[16] = "8.8.8.8";
IPAddress primaryDNS(8, 8, 8, 8);   //optional
const char* ssid     = "hippo_grijs";
const char* password = "Crestron@Thuis01";
const char* host = "LEDS_Tuin";

void onOTAStart()
{
  // Log when OTA has started
  Serial.println("OTA update started!");
  // <Add your own code here>
}

void onOTAProgress(size_t current, size_t final)
{
  // Log every 1 second
  if (millis() - ota_progress_millis > 1000)
  {
    ota_progress_millis = millis();
    Serial.printf("OTA Progress Current: %u bytes, Final: %u bytes\n", current, final);
  }
}

void onOTAEnd(bool success)
{
  // Log when OTA has finished
  if (success)
  {
    Serial.println("OTA update finished successfully!");
  }
  else
  {
    Serial.println("There was an error during OTA update!");
  }
  // <Add your own code here>
}

void SetPWM()
{
  analogWrite(PWM_Out1,Led1Value);
  analogWrite(PWM_Out2,Led2Value);
  Serial.print("PWM_Out1 = ");
  Serial.println(Led1Value);
  Serial.print("PWM_Out2 = ");
  Serial.println(Led2Value);
}

void parseUDPPacket()
{
  Serial.print("UDP Listening on IP: ");
  Serial.println(WiFi.localIP());
  udp.onPacket([](AsyncUDPPacket packet)
               {
           /* Serial.print("UDP Packet Type: ");
            Serial.print(packet.isBroadcast()?"Broadcast":packet.isMulticast()?"Multicast":"Unicast");
            Serial.print(", From: ");
            Serial.print(packet.remoteIP());
            Serial.print(":");
            Serial.print(packet.remotePort());
            Serial.print(", To: ");
            Serial.print(packet.localIP());
            Serial.print(":");
            Serial.print(packet.localPort());
            Serial.print(", Length: ");
            Serial.print(packet.length());
            Serial.print(", Data: ");
            Serial.write(packet.data(), packet.length());
            Serial.println();*/
            //reply to the client
           // packet.printf("Got %u bytes of data", packet.length()); 
          
  int packetSize = packet.length();
    char dataPacket[255];
  memcpy(dataPacket, packet.data(),(packet.length()));
   
  if (packetSize)
  {
    Serial.print("Received packet! Size: ");
    Serial.println(packetSize);

    if (packet.length() > 0)
    {
      dataPacket[packet.length()] = '\0'; // Afsluiten met NULL anders rare tekens erachter
    }
    Serial.print("dataPacket = ");
    Serial.println(dataPacket);
   
  
    if (strcmp(dataPacket, "LED1Preset1") == 0)
    {
        Led1Value = 255;
        SetLed1Value = 255;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED2Preset1") == 0)
    {
        Led2Value = 255;
        SetLed2Value = 255;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED1Preset2") == 0)
    {
        Led1Value = 190;
        SetLed1Value = 190;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED2Preset2") == 0)
    {
        Led2Value = 190;
        SetLed2Value = 190;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED1Preset3") == 0)
    {
        Led1Value = 127;
        SetLed1Value = 127;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED2Preset3") == 0)
    {
        Led2Value = 127;
        SetLed2Value = 127;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED1Preset4") == 0)
    {
        Led1Value = 64;
        SetLed1Value = 64;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED2Preset4") == 0)
    {
        Led2Value = 64;
        SetLed2Value = 64;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED1PowerOff") == 0)
    {
        Led1Value = 0;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED2PowerOff") == 0)
    {
        Led2Value = 0;
        SetPWM();
    }
    else if (strcmp(dataPacket, "PowerAllOff") == 0)
    {
        Led1Value = 0;
        Led2Value = 0;
        SetPWM();
    }
    else if (strcmp(dataPacket, "LED1Bright+") == 0)
    {
      Serial.println("LED1Bright+");
      if (Led1Value < 245)
      {
        Led1Value = Led1Value + 10;
        SetLed1Value = Led1Value;
        Serial.print("Led1value = ");
        Serial.println(Led1Value);
        packet.printf("Led1value = %d \r\n", Led1Value);
        SetPWM();
      }
    }
    else if (strcmp(dataPacket, "LED1Bright-") == 0)
      {
        Serial.println("LED1Bright-");
        if (Led1Value > 10)
        {
          Led1Value = Led1Value - 10;
          SetLed1Value = Led1Value;
          analogWrite(PWM_Out1, Led1Value);
          Serial.print("Led1value = ");
          packet.printf("Led1value = %d \r\n", Led1Value);
          SetPWM();
        }
      }
      else if (strcmp(dataPacket, "LED2Bright+") == 0)
    {
      Serial.println("LED2Bright+");
      if (Led2Value < 245)
      {
        Led2Value = Led2Value + 10;
        SetLed2Value = Led2Value;
        Serial.print("Led2value = ");
        Serial.println(Led2Value);
        packet.printf("Led2value = %d \r\n", Led2Value);
        SetPWM();
      }
    }
    else if (strcmp(dataPacket, "LED2Bright-") == 0)
      {
        Serial.println("LED2Bright-");
        if (Led2Value > 10)
        {
          Led2Value = Led2Value - 10;
          SetLed2Value = Led2Value;
          analogWrite(PWM_Out2, Led2Value);
          Serial.print("Led2value = ");
          packet.printf("Led2value = %d \r\n", Led2Value);
          SetPWM();
        }
      }
     else if (strcmp(dataPacket, "Sunrise") == 0)
        {
          Led1Value = 0;
          Led2Value = 0;
          SetPWM();
        }
     else if (strcmp(dataPacket, "Sunset") == 0)
        {
          Led1Value = SetLed1Value;
          Led2Value = SetLed2Value;
          SetPWM();
        }
      } });
}

void Blinker()
{
  int state = digitalRead(LED_BUILTIN);
  if (Debug)
  {
    Serial.print("State is ");
    Serial.println(state);
  }

  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
  state = digitalRead(LED_BUILTIN);
  if (Debug)
  {
    Serial.print("State is ");
    Serial.println(state);
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    wifiConnect.detach();
    if (Debug)
      Serial.println("Wifi connected");
    digitalWrite(LED_BUILTIN, LOW);
  }
  else
  {
    Serial.println("Wifi disconnected");
    if (Debug)
      wifiConnect.attach(1, Blinker);
  }
}

void saveConfigCallback()
{
  Serial.println("Should save config");
  shouldSaveConfig = true;
}

void setup()
{
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  
  

  Serial.println();

  // read configuration from FS json
  Serial.println("mounting FS...");

  if (LittleFS.begin())
  {
    Serial.println("mounted file system");
    if (LittleFS.exists("/config.json"))
    {
      // file exists, reading and loading
      Serial.println("reading config file");
      File configFile = LittleFS.open("/config.json", "r");
      if (configFile)
      {
        Serial.println("opened config file");
        size_t size = configFile.size();
        // Allocate a buffer to store contents of the file.
        std::unique_ptr<char[]> buf(new char[size]);

        configFile.readBytes(buf.get(), size);

        // #ifdef ARDUINOJSON_VERSION_MAJOR >= 6
        DynamicJsonDocument json(1024);
        auto deserializeError = deserializeJson(json, buf.get());
        serializeJson(json, Serial);
        if (!deserializeError)
        {
          Serial.println("\nparsed json");

          if (json["ip"])
          {
            Serial.println("setting custom ip from config");
            strcpy(static_ip, json["ip"]);
            strcpy(static_gw, json["gateway"]);
            strcpy(static_sn, json["subnet"]);
            //strcpy(static_dns, json["DNS"]);
            Serial.println(static_ip);
          }
          else
          {
            Serial.println("no custom ip in config");
          }
        }
        else
        {
          Serial.println("failed to load json config");
        }
        configFile.close();
      }
    }
  }
  else
  {
    Serial.println("failed to mount FS");
  }
 
  // WiFiManager
  // Local intialization. Once its business is done, there is no need to keep it around
  WiFiManager wifiManager;

  // set config save notify callback
  wifiManager.setSaveConfigCallback(saveConfigCallback);

  // set static ip
  IPAddress _ip, _gw, _sn;
  _ip.fromString(static_ip);
  _gw.fromString(static_gw);
  _sn.fromString(static_sn);
  //_dns.fromString(static_dns);
  

  wifiManager.setSTAStaticIPConfig(_ip, _gw, _sn);
  WiFi.config(_ip, _gw, _sn,primaryDNS);
  WiFi.begin(ssid, password);
  // add all your parameters here

  if (drd.detectDoubleReset())
  {
    Serial.println("Double Reset Detected");
    digitalWrite(LED_BUILTIN, LOW);
    Blinker();
    wifiManager.startConfigPortal("theLEDS", "Triplezzz");
  }
  else
  {
    Serial.println("No Double Reset Detected");
    digitalWrite(LED_BUILTIN, LOW);
  }

  Blinker();

  if (!wifiManager.autoConnect("theLEDS", "password"))
  {
    Serial.println("failed to connect and hit timeout");
    delay(3000);
    // reset and try again, or maybe put it to deep sleep
    ESP.reset();
    delay(5000);
  }

  // if you get here you have connected to the WiFi
  Serial.println("connected...yeey :)");

  // read updated parameters

  // save the custom parameters to FS
  if (shouldSaveConfig)
  {
    Serial.println("saving config");
    DynamicJsonDocument json(1024);
   
    json["ip"] = WiFi.localIP().toString();
    json["gateway"] = WiFi.gatewayIP().toString();
    json["subnet"] = WiFi.subnetMask().toString();
    //json["dns"] = WiFi.dnsIP().toString();


    File configFile = LittleFS.open("/config.json", "w");
    if (!configFile)
    {
      Serial.println("failed to open config file for writing");
    }

    serializeJson(json, Serial);
    serializeJson(json, configFile);
     configFile.close();
  }

  Serial.println("local ip");
  Serial.println(WiFi.localIP());
  Serial.println(WiFi.dnsIP());
  timeClient.begin(); 

  if (udp.listen(UDP_PORT))
  {
    parseUDPPacket();
  }

  MDNS.begin(host);
  server.on("/", []() {
    server.send(200, "text/plain", "Firmware update Lights Garden.");
  });

  ElegantOTA.begin(&server);    // Start ElegantOTA
  // ElegantOTA callbacks
  ElegantOTA.onStart(onOTAStart);
  ElegantOTA.onProgress(onOTAProgress);
  ElegantOTA.onEnd(onOTAEnd);

  server.begin();
  MDNS.addService("http", "tcp", 80);
  Serial.println("HTTP server started");
  Serial.printf("HTTPUpdateServer ready! Open http://%s.local/update in your browser\n", host);

  timeClient.begin();
}

void getNTPData()
{
  // sunrise formule t=avg+0.5Δ*cos((doy+8)/58.09)
  // avg = (vroegste zon op(in min) + laatste zon op(in min))/2
  // Δ = (laatste zon op - vroegste zon op)/2
  // sunset formule t=avg-0.5Δ*cos((doy+8)/58.09)
  // avg = (vroegste zon onder(in min) + laatste zon onder(in min))/2
  // Δ = (laatste zon onder - vroegste zon onder)/2
  // https://arduinodiy.wordpress.com/2017/03/07/calculating-sunrise-and-sunset-on-arduino-or-other-microcontroller/
  // Vroegste zon op = 4.19 zonder DST
  // Laatste zon op = 8.48
  // Vroeste zon onder = 16.28
  // Laatste zon onder 21.04 zonder DST
  // doy = dag van het jaar(integer)

  String weekDay = weekDays[timeClient.getDay()];
        Serial.print("Week Day: ");
        Serial.println(weekDay);
  String formattedTime = timeClient.getFormattedTime();
        Serial.print("Formatted Time: ");
        Serial.println(formattedTime);    
  time_t epochTime = timeClient.getEpochTime();
        Serial.print("Epoch Time: ");
        Serial.println(epochTime);
  struct tm *ptm = gmtime ((time_t *)&epochTime);
  int currentDay = ptm->tm_yday;
        Serial.print("Day: ");
        Serial.println(currentDay);
  int currentdst = ptm->tm_isdst;
        Serial.print("Dst: ");
        Serial.println(currentdst);
  int currenthour = ptm->tm_hour;
        Serial.print("currenthour: ");
        Serial.println(currenthour);
  int currentmin = ptm->tm_min;
        Serial.print("currentmin: ");
        Serial.println(currentmin);

  currentime = currenthour * 60 + currentmin;
         Serial.print("currentime: ");
         Serial.println(currentime);

  sunrise = (393 + 134 * cos((currentDay + 8) / 58.09)) - 60 * currentdst;
        Serial.print("Zonsopkomst = ");
        Serial.print(sunrise/60);
        Serial.print(":");
        Serial.println(sunrise%60);
  sunset = (1126 - 138 * cos((currentDay + 8) / 58.09)) - 60 * currentdst;
        Serial.print("Zonsondergang = ");
        Serial.print(sunset/60);
        Serial.print(":");
        Serial.println(sunset%60);

  if((currentime < sunset) && (currentime >= sunrise))    //Day time
  {
    if(!sunrised)
    {
      sunrised = true;
      sunsetted = false;
      Led1Value = 0;
      Led2Value = 0;
      SetPWM();
    }
  }
  else if(currentime >= (sunset - 30))  //Night time
  {
    if(!sunsetted)
    {
      sunsetted = true;  
      sunrised = false;
      Led1Value = SetLed1Value;
      Led2Value = SetLed2Value;
      SetPWM();
    }
  }
}

void loop()
{
  server.handleClient();
  ElegantOTA.loop();
  MDNS.update();
  timeClient.update();
  if (lastUpdate + messageInterval < millis())
  {
    lastUpdate = millis();
    getNTPData();
  }
}