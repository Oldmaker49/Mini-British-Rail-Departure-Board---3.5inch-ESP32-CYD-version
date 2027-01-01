
/* 
FILE: DepartureBoard_3-5inch_CYD_V1_0
By: Oldmaker49
January 2027
MIT License
Copyright (c) 2027 Oldmaker49

This version is based on
https://github.com/Oldmaker49/Mini-National-Rail-Realtime-Departure-Board

This version uses the 3.5inch ESP32 "Cheap Yellow Display" (CYD)
Funtionality changes:
Utilises the CYD built-in Light Sensor (LDR) to adjust the screen brightness - dims when dark
Remembers and displays the departures for last station selected on startup.

******* INFOMATION ABOUT THE ESP32 3.5inch "Cheap Yellow Display" (CYD)  ************
This code has been tested on two variants - one with the USB C connector and the other wiith the Micro USB coonnector
Further information can be found here: https://github.com/chacuavip10/CYD-3.5inch_ESP32-3248S035/tree/master
Both versions have an RGB LED and a Light Dependant Resistor (LDR) on the display side of the board. The LDR is used to change the brightness
of the display so that dims in the dark. To rermove this feature comment out #define AUTO_BACKLIGHT.

The TFT_eSPI graphics library is used.
The TFT display driver is ST7796
The User_Setup.h file for this display must be saved in the the root directory of the TFT_eSPI library folder
A copy of the User_Setup.h file is held in the Resources folder for this Sketch

NOTE: For testing purposes the BOOT button connected the ESP32 GPIO 0 on the display is used to select the station from the list 
If a separate button is to be used, it can be connected to the  board's spare GPIO input 35 on connector P3

CODE
-----
The code is developed using Arduino IDE 2.3.11
esp32 by Espressive Systems v2.0.17 
Additional Libraries used:
TFT_eSPI by Bodmer v2.5.34 Graphics Library
Button2  by Laennart Henning v2.7.0 : pushbutton handling library
NoDelay by Mario Avenoso v2.2.0: convenient non-blocking delay handler

SD CARD FILES:
-------------
myStations.txt: Contains the list of Station Names and their associates CRS station codes up to 24 can be chosen for selection
Station code can be found here: https://www.nationalrail.co.uk/stations_destinations/48541.aspx
WiFi.txt: contains the SSID and Password for the WiFi router to be connected to.

Sample text files can be found in the SD Files folder within the  sketch folder. These need to be edited to suit.
Be careful to only change the text between the delimiters eg >text here<

ACCESSING THE NATIONAL RAIL REAL-TIME DATA FEED
-----------------------------------------------
Apply on-line for a National Rail Darwin Token
To get the token: Visit: https://www.nationalrail.co.uk/developers/darwin-data-feeds/ 
Scroll down to the Darwin Data Feeds table. Find the row labelled "LDB Webservice (PV)" and click register here.
Follow the registration steps. Wait for a bit and you should get an email confirming your account is activated.
The email also contains your token.
In the code below enter the token number
e.g.
#define NATIONAL_RAIL_TOKEN "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"  // National Rail Darwin Token

*/

#include <string>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <TFT_eSPI.h>
#include <User_Setup.h>  // TFT_eSPI Setup for the CYD ESP32 LCD-3.5 display: Use Resources/User_Setup.h
#include "Free_Fonts.h"
#include <SPI.h>
#include "FS.h"
#include "SD.h"
#include <time.h>
#include <Button2.h> 
#include <NoDelay.h> // non-blocking delay used in the autoBacklight.ino routine
#include <EEPROM.h>
#define EEPROM_SIZE 1  // Stores current stationIndex

#define AUTO_BACKLIGHT // rem this out if the CYD Light sensor is not used to automaticlly adjust the screen brightness

// SD Card Reader pin connections///////////////
// Use SPI1 (VSPI) default SPI pins
const int SD_CS = 5;
/////////////////////////
File myFile;  // for reading files on SD card

////////////////////////
// WIFI CREDENTIALS
String SSID = "";      // holds WiFi network name read from SD card
String Password = "";  // holds  WiFi pasword read from SD card
///////////////////////
#define TFT_BKL 27    // TFT Display Backlight

#ifdef AUTO_BACKLIGHT
#define LDR_PIN 34    // Light Sensor (LDR) used to adjust backlight according to ambient light level
#endif

#define BUTTON_PIN 0  // GPIO (BOOT) pin of the button used to select and scroll the list of stations for testing
                      // otherwise use GPIO 35 for deparate push-button
// NATIONAL RAIL  DETAILS //////////////////
// Type your National Rail Darwin Token between the "" below
#define NATIONAL_RAIL_TOKEN "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"  
// To get the station codes: https://www.nationalrail.co.uk/stations_destinations/48541.aspx
#define NATIONAL_RAIL_ROWS 15  // DO NOT CHANGE THIS!! maximum number of departures to be displayed
#define UPDATE_INTERVAL 30000  // Data update interval 30s

//defines for station select functions
#define STATIONS_LIST 24  // 24 is the maximum. This can be changed but ensure that the const String stationCRS[STATIONS_LIST] array has the correct number of entries


unsigned long api_previous_check = -50000;  // Force update immediately
int apiRetries = 0;
//int services_total = 0; // Total number of services returned
//int service_rounds = 0; // Keep count of how many loops a row has been shown
//int service_display = 1; // service_display, which service to display in the bottom row
int departureRows = NATIONAL_RAIL_ROWS;

//TFT Display constants
// 320 x 480 pixels - potrait orientation
// Plat Destination  Plat  Exp
int PlatHeader_Xpos = 220;
int Time_Xpos = 0;    // X position of start of Time columb
int Dest_Xpos = 50;   // X position of Start of Destination column
int Plat_Xpos = 240;  // X position of start of Platform column
int Exp_Xpos = 260;   // X position of start of Expected Column
int Disp_Width = 320;



// Strings for the departure data returned
String depTime[NATIONAL_RAIL_ROWS];  // scheduled departure time
String depDest[NATIONAL_RAIL_ROWS];  // departure destination
String depPlat[NATIONAL_RAIL_ROWS];  // platform name or number - can be blank
String depExp[NATIONAL_RAIL_ROWS];   // expected departure - "on-time", "delayed", "cancelled", or hh:mm

String XMLresponse;      // contians only information related to train services derived fromm fullXMLresponse
String fullXMLresponse;  // response from National Rail Web Server
String xmlCRS;           // the station code for the data returned
bool forceUpdate;        // 1 if data update required immediately
//Time variables
const char* ntpServer = "pool.ntp.org";
struct tm timeinfo;  // structure to hold the time iformation obtained from NTP server
char timeNow[6];
const char* TZ_UK = "GMT0BST,M3.5.0/1,M10.5.0";  // rule for UK timezone GMT/BST adjustment
time_t t;                                        // current UNIX time


WiFiClientSecure client;

TFT_eSPI tft = TFT_eSPI();

Button2 button;  // invoke the button functions from button2.h

//variables for station select functions
bool firstTime;

int stationIndex = 0;  //pointer to current position in the stations list

// STATION LIST ////////////
// define station names and associated CRS code
// the number of entries defined must match the value of STATIONS_LIST (default 24)
String stationCRS[STATIONS_LIST];
String stationName[STATIONS_LIST];

int listPosition = 0;                  // the current position in the stations list
String stringStationCRS;               // used within the message to obtain the real-time data for that station from the Nationl Rail web server
String stringStationName;              // string containg the name of the station selected
bool triggerDisplayStations;           // allows the station list to be displayed once
bool triggerDisplayDepartureHeadings;  // allows the fixed departure board headings to be displayed once
int mode = 0;                          // 0  = display station list, 1 = save station and display departures
bool triggerGetData;
//
// SUROUTINES ////////////////////

void displayTime() {  // real-time cloch displayed at the bottonm of the display
  time(&t);
  localtime_r(&t, &timeinfo);
  Serial.print("Current time: ");
  Serial.println(asctime(&timeinfo));
  strftime(timeNow, 6, "%H:%M", &timeinfo);
  //timeNow =
  Serial.println(timeNow);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextFont(FONT7);
  tft.setTextPadding(tft.textWidth("     ", FONT7));
  tft.drawCentreString(timeNow, 160, 400, FONT7);
}

void displayData() {  // displays the rows for each departure
  Serial.println("Updating Display");
  tft.setTextColor(TFT_ORANGE, TFT_BLACK);
  tft.setTextFont(FONT2);
  // Time     Destination   Plat  Expected
  for (int i = 0; i < NATIONAL_RAIL_ROWS; i++) {
    int row_Ypos = (i + 1) * 20;
    tft.setTextPadding(Dest_Xpos - Time_Xpos);
    tft.drawString(depTime[i], Time_Xpos, row_Ypos, FONT2);
    tft.setTextPadding(PlatHeader_Xpos - Dest_Xpos);
    tft.drawString(depDest[i], Dest_Xpos, row_Ypos, FONT2);
    tft.setTextPadding(Exp_Xpos - PlatHeader_Xpos);
    tft.drawRightString(depPlat[i], Plat_Xpos, row_Ypos, FONT2);
    tft.setTextPadding(Disp_Width - Exp_Xpos);
    tft.drawString(depExp[i], Exp_Xpos, row_Ypos, FONT2);
  }
}

void printData() {
  for (int i = 0; i < departureRows; i++) {
    Serial.print(depTime[i]);
    Serial.print("  ");
    Serial.print(depDest[i]);
    Serial.print("  ");
    Serial.print(depPlat[i]);
    Serial.print("  ");
    Serial.println(depExp[i]);
  }
}

void setClock() {                  // initialise the NTP clock
  configTzTime(TZ_UK, ntpServer);  // configure and connect to sntp server with Timezone and DST information
  Serial.print("Waiting for NTP time sync: ");
  time(&t);
  while (t < 1748736000) {  // 1 June 2025
    delay(500);
    Serial.print(".");
    time(&t);
  }
  Serial.println("");
  localtime_r(&t, &timeinfo);
  Serial.print("Current time: ");
  Serial.print(asctime(&timeinfo));
}

void stringReserve() {  // the Strings for the XMl response returned can be large -
  fullXMLresponse.reserve(18000);
  XMLresponse.reserve(18000);

  for (int i = 0; i < NATIONAL_RAIL_ROWS; i++) {
    depDest[i].reserve(30);
    depTime[i].reserve(8);
    depExp[i].reserve(12);
    depPlat[i].reserve(8);
  }
}


// Does the device have a working wifi connection?
bool Network_wifi_check() {
  if (WiFi.status() != WL_CONNECTED) {
    return false;
  } else {
    return true;
  }
}

void displayNetworkStatus() {
  if (mode == 1) {
    if (Network_wifi_check()) {
      tft.setTextColor(TFT_GREEN);
      tft.setTextFont(FONT4);
      tft.drawString("!", 10, 460, FONT4);
    } else {
      tft.setTextColor(TFT_ORANGE);
      tft.setTextFont(FONT4);
      tft.drawString("!", 10, 460, FONT4);
    }
  }
}
void setup() {
  Serial.begin(115200);
  EEPROM.begin(EEPROM_SIZE);
  delay(500);
  ////setup SD Card/////////////////////
  bool sdInitialized = false;
  Serial.print("Initializing SD card...");
  sdInitialized = SD.begin(SD_CS); // Uses default VSPI SPI pins
  if (!sdInitialized) {
    Serial.println("initialization failed!");
    return;
  }
  delay(1000);
  getWiFidetailsFromSD();
  getStationListFromSD();
  SD.end();
  
  /////Set up TFT display////
  tft.begin(); // Uses default HSPI SPI pins (TFT_eSPI / User_Setup.h)
  tft.setRotation(0);  // Portrait
  tft.fillScreen(TFT_BLACK);
  //Turn on LCD baklight
  pinMode(TFT_BKL , OUTPUT);
  digitalWrite(TFT_BKL, HIGH);  // Turn TFT backlight ON
  //tft.fillScreen(TFT_BLACK);
  Serial.print("Connecting to ");
  tft.setTextFont(FONT4);
  tft.setTextColor(TFT_ORANGE, TFT_BLACK);
  tft.drawCentreString("Connecting.....", 160, 240, FONT4);

  //////////////////////////////////////////////////////
  //// Set up WiFi  ////////////////////////////////
  delay(500);
  //Serial.print("SSID : ");Serial.print(SSID);Serial.print("Password : "); Serial.println(Password);
  WiFi.begin(SSID.c_str(), Password.c_str());

  Serial.println(SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected.");
  //Serial.println("IP address: ");
  // SSL setup
  client.setInsecure();
  ///////////////////////////////////
  ///////////Connect to NTP server////////////
  setClock();
  ////////////////////////////////////////////

  tft.fillScreen(TFT_BLACK);

  ///// define the button functions in Button2.h
  button.begin(BUTTON_PIN);
  button.setLongClickDetectedHandler(longClick);  // long press to enter/leave station select mode
  button.setLongClickTime(500);
  button.setClickHandler(released);  // short click to scroll list of stations

  //////////////////////////////////
  if (EEPROM.read(0) == 0xFF) {  // no previous station selected
    //display list of stations on startup and enter station select mode (mode = 0) /////
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextFont(FONT2);
    for (int i = 0; i < STATIONS_LIST; i++) {
      tft.drawString(stationName[i], 10, 20 * i, FONT2);
    }
    // highlight first station in list in Orange text
    tft.setTextColor(TFT_ORANGE, TFT_BLACK);
    listPosition = 0;  // current position in list
    tft.drawString(stationName[listPosition], 10, 20 * listPosition);

    firstTime = 1;
    mode = 0;  // display station list on startup
  } else {
    stationIndex = EEPROM.read(0);
    stringStationCRS = stationCRS[stationIndex];
    stringStationName = stationName[stationIndex];
    firstTime = 0;
    mode = 1;
    triggerDisplayDepartureHeadings = 1;
  }
}

void loop() {
  button.loop();  // check pushbutton state
  //displayNetworkStatus();// use this if you want to display an indication of the status of the network connection
                  // at the bottom of the departure display screen
  
  #ifdef AUTO_BACKLIGHT
  autoAdjustBacklight(LDR_PIN, TFT_BKL);// adjujst TFT baklight according to LDR reading of ambient light level
  #endif
  
  if (!firstTime && mode == 1) {

    displayDepartureHeadings();

    unsigned long currentMillis = millis();
    if (((currentMillis - api_previous_check) >= UPDATE_INTERVAL) || forceUpdate) {

      api_previous_check = currentMillis;
      API_update_data();  //
    }
  }

  if (firstTime) {
    triggerDisplayStations = 1;
    firstTime = 0;
  }
  if (firstTime || mode == 0) {
    displayStationsList();
  }
}
