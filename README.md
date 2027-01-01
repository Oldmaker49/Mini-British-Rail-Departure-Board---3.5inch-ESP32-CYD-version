

# Mini-British-Rail-Departure-Board-3.5inch-ESP32-CYD-version  
<img width="198" height="332" alt="Departures" src="https://github.com/user-attachments/assets/2be82674-530e-4749-8867-25d3444d4210" />  <img width="241" height="354" alt="Stations List" src="https://github.com/user-attachments/assets/bed8e6e2-ac39-489f-988c-0da9eb03dfef" />  

Uses ESP32 3.5inch smart display commonly known as a "Cheap Yellow Display" (CYD).  
Looks like a standard departure display board. Choose from a list of up to 24 user defined stations.   
This version is based on  https://github.com/Oldmaker49/Mini-National-Rail-Realtime-Departure-Board


This version uses the 3.5inch ESP32 "Cheap Yellow Display" (CYD)  
Funtionality changes:
Utilises the CYD built-in Light Sensor (LDR) to adjust the screen brightness - dims when dark  
Remembers and displays the departures for last station selected on startup.

**INFORMATION ABOUT THE ESP32 3.5inch "Cheap Yellow Display" (CYD)**  

This code has been tested on two variants - one with the USB C connector and the other with the Micro USB connector  
Further information can be found here: https://github.com/chacuavip10/CYD-3.5inch_ESP32-3248S035/tree/master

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
**myStations.txt**: Contains the list of Station Names and their associated CRS station codes. 
Up to 24 can be chosen for selection.  
Station codes can be found here: https://www.nationalrail.co.uk/stations_destinations/48541.aspx  
**WiFi.txt**: contains the SSID and Password for the WiFi router to be connected to.

Sample text files can be found in the SD Files folder within the sketch folder  
These need to be edited to suit. Be careful to only change the text between the delimiters eg >text here<

ACCESSING THE NATIONAL RAIL REAL-TIME DATA FEED
-----------------------------------------------
Apply on-line for a National Rail Darwin Token  
To get the token: Visit: https://www.nationalrail.co.uk/developers/darwin-data-feeds/
Scroll down to the Darwin Data Feeds table. Find the row labelled "LDB Webservice (PV)" and click register here.
Follow the registration steps. Wait for a bit and you should get an email confirming your account is activated.
The email also contains your token.  
In the code below enter the token number e.g.  
#define NATIONAL_RAIL_TOKEN "aaaaaaaa-bbbb-cccc-dddd-eeeeeeeeeeee"  // National Rail Darwin Token

## FOR MORE INFORMATION READ THE USER MANUAL IN THE RESOURCES FOLDER
