/* =================================================================
 * MATRIX32: 400 LED Matrix with 100 LEDs/m for ESP32
 * February, 2025
 * Version 0.26
 * Copyright ResinChemTech - released under the Apache 2.0 license
 * ================================================================= */

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <LittleFS.h>
#include "time.h"
#include "esp_sntp.h"
#include <ESP32Time.h>          //For setting and getting RTC time from ESP32: https://github.com/fbiego/ESP32Time (v2.0.6)
#include <ArduinoJson.h>        //Needed for saved config file: https://arduinojson.org/ (v7.2.0)
#include <Wire.h>
#include <WiFiUdp.h>
#define FASTLED_INTERNAL        //Suppress FastLED SPI/bitbanged compiler warnings (only applies after first compile)
#include <FastLED.h>
#include <esp_now.h>

#include "homepage_js.h" // Include the auto-generated header
#include "game_and_shot_clk_js.h" // Include the auto-generated header
#include "shot_clk_js.h" // Include the auto-generated header
#include "game_clk_js.h" // Include the auto-generated header
#include "utils_js.h" // Include the auto-generated header
#include "shot_clk_only_js.h" // Include the auto-generated header
#include "game_clk_only_js.h" // Include the auto-generated header
#include "pace_clk_js.h" // Include the auto-generated header
#include "pace_clk_html.h" // Include the auto-generated header


#define VERSION "v0.1"
#define APPNAME "MATRIX CLOCK"
#define TIMEZONE "EST+5EDT,M3.2.0/2,M11.1.0/2"        // Set your custom time zone from this list: https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
#define GMT_OFFSET -5                                 // Manually set time zone offset hours from GMT (e.g EST = -5) - only used if useCustomOffsets is true below
#define DST_OFFSET 1                                  // Manually set DST hour adjustment (add one hour) - only used if useCustomOffsets is true below
#define SYNC_INTERVAL 15                              // How often, in minutes, to sync to NTP server (15-60 minutes recommended) - can be changed via web app
#define WIFIMODE 2                                    // 0 = Only Soft Access Point, 1 = Only connect to local WiFi network with UN/PW, 2 = Both (both needed for onboarding)
#define SERIAL_DEBUG 1                                // 0 = Disable (must be disabled if using RX/TX pins), 1 = enable
#define FORMAT_LITTLEFS_IF_FAILED true                // DO NOT CHANGE

#if defined(SERIAL_DEBUG) && (SERIAL_DEBUG == 1)
  #define DEBUG_PRINT(x)      Serial.print(x)
  #define DEBUG_PRINTLN(x)    Serial.println(x)
  #define DEBUG_SERIALIZE(doc) serializeJson(doc, Serial)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_SERIALIZE(doc)
#endif
// ==============================================================================================
//  *** REVIEW AND UPDATE THESE VARIABLES TO MATCH YOUR ENVIRONMENT/BUILD ***
// ==============================================================================================
//Pin Definitions - Update if your build is different
#define BUZZER_OUTPUT 13  //Output pin to drive buzzer or other device upon countdown expiration
#define LED_DATA_PIN 2   //LED Data Output
#define NUM_LEDS 1024      //Total of 400 LED's if matrix built as shown
#define MILLI_AMPS 5000   //Update to match <80% max milliamp output of your power suppy (e.g. 20A supply = 16000 max milliamps). Do not set above 15000.
#define MAX_NUM_LEDS_PER_SEGMENT 5 //Max Number of LEDs in each 7 segment digit
#define NUM_SEPARATOR_SEGS 2 //Number of segments in the separator (colon) for game clock
#define PIXELS_PER_SEPARATOR_SEG 2

//Web page colors
#define PAGE_BACKGROUND_COLOR "#cccccc"
#define RUN_BUTTON_COLOR "#63de3e"
#define STOP_BUTTON_COLOR "#c9535a"
#define MODE_ACTIVE_COLOR "#95f595"
#define MODE_INACTIVE_COLOR "#d6c9d6"
#define HTML_LINE_SPACE "<br><br>"

enum ClockMode {
    GameAndShotClkMode,    
    GameClkMode,  
    ShotClkMode,
    PaceClkMode    
};

/* ================ Default Starting Values ================
 * All of these following values can be modified and saved via
 * the web interface and the values below normally do not need to be modified.
 * Using the web settings is the preferred way to change these default values.  
 * Values listed here are just starting values before the config file exists or
 * if it can't be read.
 */

String ntpServer = "pool.ntp.org";      // Default server for syncing time

String timeZone = TIMEZONE;             // Loaded from #define above.  Change #define if you wish to change this value.
bool useCustomOffsets = false;          // Set to true to use custom offsets instead of timezone (need for some zones that use 1/2 hours - no auto-DST adjustments)
long gmtOffsetHours = -5;               // Example: EST is -5 hours from GMT for standard hours (only used if useCustomOffsets = true)
int dstOffsetHours = 1;                 // Example: 1 'springs forward' one hour.  Set to 0 if your zone does not observe DST (only used if useCustomOffsets = true)
              
bool binaryClock = false;               // Show clock in binary mode (no temperature, 24-hour mode only)
byte brightness = 64;                   // Default starting brightness at boot. 255=max brightness (based on milliamp rating of power supply)
byte hourFormat = 12;                   // Change this to 24 if you want default 24 hours format instead of 12
String scoreboardTeamLeft = "&V";       // Default visitor (left) team name on scoreboard
String scoreboardTeamRight = "&H";      // Default home (right) team name on scoreboard
bool useBuzzer = true;                  // Sound buzzer when countdown time expires           

//Define Color Arrays

CRGB clockColor = CRGB::Blue;              // Main time display color

//For web interface.  The value should match the webColor[] index for the matching color above.  These values can be change via web app.
byte webColorClock = 0;              //Blue

//Local Variables (wifi/onboarding)
String deviceName = "MatrixClock";  //Default Device Name - 16 chars max, no spaces.
String wifiHostName = deviceName;
String wifiSSID = "";
String wifiPW = "";
byte macAddr[6];                //Array of device mac address as hex bytes (reversed)
String strMacAddr;              //Formatted string of device mac address
String baseIPAddress;           //Device assigned IP Address
bool onboarding = false;        //Will be set to true if no config file or wifi cannot be joined
long daylightOffsetHours = 0;   //EDT: offset of 1 hour (GMT -4) during DST dates (set in code when time obtained)
int milliamps = MILLI_AMPS;     //Limited to 5,000 - 25,000 milliamps.

//Misc. App Variables
byte holdBrightness = brightness;         //Hold variable for toggling LEDs off/on
bool ledsOn = true;                       //Set to false when LEDs turned off via web or rotary knob.
byte scoreboardLeft = 0;                  // Starting "Visitor" (left) score on scoreboard
byte scoreboardRight = 0;                 // Starting "Home" (right) score on scoreboard
long lastReconnectAttempt = 0;

//Instaniate objects
time_t now;
tm timeinfo;
WiFiUDP ntpUDP;
ESP32Time rtc(0);  // offset handled via NTP time server
WebServer server(80);

CRGB LEDs[NUM_LEDS];

WiFiClient espClient;

uint8_t receiverAddress[] = {0x24, 0x6F, 0x28, 0xAA, 0xBB, 0xCC}; // Replace with receiver MAC

typedef struct struct_message {
  int clockTime;
  bool ledState;
} struct_message;

struct_message myData;

ClockMode defaultClockMode = GameAndShotClkMode;
ClockMode clockMode = defaultClockMode;

//Shot Clock Variables
const unsigned long shotClkMilliSecRstCnt = 30000;  //30 seconds
long lastShotClkMilliSecCnt = shotClkMilliSecRstCnt;
long shotClkMilliSecCnt = shotClkMilliSecRstCnt;
bool runShotClk;
bool enShotClk;   //Display shot clock on matrix

//Game CLock Variables
const unsigned long gameClkMilliSecRstCnt = 420000;  //7 min = 420 seconds
long lastGameClkMilliSecCnt = gameClkMilliSecRstCnt;
long gameClkMilliSecCnt = gameClkMilliSecRstCnt;
bool runGameClk;
bool enGameClk;   //Display game clock on matrix
bool syncGameAndShotClks = true;  //Set to true to sync starting and stopping of the game and shot clocks 

//Pace Clock Variables
unsigned long paceClkRolloverMilliSecCnt = 60000;  //60 seconds
long lastPaceClkMilliSecCnt = paceClkRolloverMilliSecCnt;
long paceClkMilliSecCnt = paceClkRolloverMilliSecCnt;
bool runPaceClk;
bool enPaceClk;   //Display pace clock on matrix
bool paceCountdown = false;

//Pixel positions of the seven segments of one digit (negative one indicates an unused pixel)
typedef int SevenSegPixelPos[7][MAX_NUM_LEDS_PER_SEGMENT];

//---- Create arrays for characters: These turn on indiviual pixels to create letters/numbers
//7 segments Digits
//Segment Order
// 0 = Top, 1 = Top Right, 2 = Bottom Right, 3 = Bottom, 4 = Bottom Left, 5 = Top Left, 6 = Middle
unsigned long SevenSegDigits[10] = {
  // 7-Segment Font
    0b0111111,  // [0,0] 0
    0b0000110,  // [1] 1
    0b1011011,  // [2] 2
    0b1001111,  // [3] 3
    0b1100110,  // [4] 4
    0b1101101,  // [5] 5
    0b1111101,  // [6] 6
    0b0000111,  // [7] 7
    0b1111111,  // [8] 8
    0b1101111,  // [9] 9
};

//Pixel Locations for 7 segment digits.
// Negative one indicates and unsed pixel
SevenSegPixelPos shotClkPixelPos[2] = {
  {{974,961,958,945,-1},{945,944,79,78, 77},{77,76,75,74,73},{73,70,57,54,-1},{54,53,52,51,50},{50,49,48,975,974},{50,61,66,77,-1}},  //[0] Unit Seconds
  {{1009,1006,993,990,-1},{990,991,32,33,34},{34,35,36,37,38},{38,25,22,9,-1},{9,10,11,12,13},{13,14,15,1008,1009},{13,18,29,34,-1}},  //[1] Ten Seconds
  };

SevenSegPixelPos gameClkPixelPos[3] = {
  {{545,542,529,526,-1},{526,527,496,497,498},{497,499,500,501,502},{502,489,486,473,-1},{473,474,475,476,477},{477,478,479,544,545},{477,482,493,498,-1}},  //[0] Unit Seconds
  {{590,577,574,561,-1},{561,560,463,462,461},{461,460,459,458,457},{457,454,441,438,-1},{438,437,436,435,434},{434,433,432,591,590},{434,445,450,461,-1}},  //[1] Ten Second
  {{641,638,625,622,-1},{622,623,400,401,402},{402,403,404,405,406},{406,393,390,377,-1},{377,378,379,380,381},{381,382,383,640,641},{381,386,397,402,-1}},  //[2] Unit Minutes
  };

int gameClkSeparatorPixelPos[NUM_SEPARATOR_SEGS][PIXELS_PER_SEPARATOR_SEG] = {
  {417,416},  //[0] Top Separator
  {420,421},  //[1] Bottom Separator
  };

SevenSegPixelPos paceClkPixelPos[2] = {
  {{974,961,958,945,-1},{945,944,79,78, 77},{77,76,75,74,73},{73,70,57,54,-1},{54,53,52,51,50},{50,49,48,975,974},{50,61,66,77,-1}},  //[0] Unit Seconds
  {{1009,1006,993,990,-1},{990,991,32,33,34},{34,35,36,37,38},{38,25,22,9,-1},{9,10,11,12,13},{13,14,15,1008,1009},{13,18,29,34,-1}},  //[1] Ten Seconds
  };

//Forward Declarations
void listFiles(fs::FS &fs, const char * dirname, uint8_t levels);
bool waitForWifiConnection(const char * failureMessage);

//=======================================
// Read config file from flash (LittleFS)
//=======================================
void readConfigFile() {

  if (LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
    DEBUG_PRINTLN("mounted file system");
    if (LittleFS.exists("/config.json")) {
      //file exists, reading and loading
      DEBUG_PRINTLN("reading config file");
      File configFile = LittleFS.open("/config.json", "r");
      if (configFile) {
        DEBUG_PRINTLN("opened config file");
        size_t size = configFile.size();
        // Allocate a buffer to store contents of the file.
        std::unique_ptr<char[]> buf(new char[size]);

        configFile.readBytes(buf.get(), size);
        DynamicJsonDocument json(1024);
        auto deserializeError = deserializeJson(json, buf.get());
        serializeJson(json, Serial);
        if (!deserializeError) {

          DEBUG_PRINTLN("\nparsed json");
          // Read values here from LittleFS (use defaults for all values in case they don't exist to avoid potential boot loop)
          //DON'T NEED TO STORE OR RECALL WIFI INFO - Written to flash automatically by library when successful connection.
          deviceName = json["device_name"] | "MatrixClock";
          defaultClockMode = ClockMode( json["clock_mode"] | 0);
          milliamps = json["max_milliamps"] | 5000;
          brightness = json["led_brightness"] | 64;

          hourFormat = json["hour_format"] | 12;                  // 12 or 24
          timeZone = json["time_zone"] | TIMEZONE;                // Custom tz string to use instead of offsets
          int custom = json["use_custom_tz"] | 0;
          if (custom == 1) {                                      // 1 = use custom offsets instead of timezone string (no auto-DST adjustments)
            useCustomOffsets = true;
          } else {
            useCustomOffsets = false;
          }
          gmtOffsetHours = json["gmt_offset"] | -5;               // -5 = Eastern Standard Time (DST will be handled via NTP server)
          dstOffsetHours = json["dst_offset"] | 1;                // 1 = 'spring forward'. Set to 0 if not observing Daylight Savings time.

          ntpServer = json["ntp_server"] | "us.pool.ntp.org";     //Default ntp server to use for time sync
          scoreboardTeamLeft = json["score_team_left"] | "&V";    
          scoreboardTeamRight = json["score_team_right"] | "&H";  
        
          int buzzer = json["use_buzzer"] | 1;
          if (buzzer == 1) {
            useBuzzer = true;
          } else {
            useBuzzer = false;
          }
      
          webColorClock = json["clock_color"] | 0;        

          //=== Set or calculate other globals =====
          wifiHostName = deviceName;
          clockMode = defaultClockMode;
          //Assure milliamps between 5000 - 25000
          if (milliamps > 25000) {
            milliamps = 25000;
          } else if (milliamps < 5000) {
            milliamps = 5000;
          }

          //Default Team Names
          if (scoreboardTeamLeft.length() > 3) {
            scoreboardTeamLeft = scoreboardTeamLeft.substring(0, 4);
          } else if (scoreboardTeamLeft.length() < 1) {
            scoreboardTeamLeft = "&V";
          }
          if (scoreboardTeamRight.length() > 3) {
            scoreboardTeamRight = scoreboardTeamRight.substring(0, 4);
          } else if (scoreboardTeamRight.length() < 1) {
            scoreboardTeamRight = "&H";
          }
          defaultClockMode = clockMode;
        } else {
         DEBUG_PRINTLN("failed to load json config");
          onboarding = true;
        }
        configFile.close();
      } else {
        onboarding = true;
      }
    } else {
      // No config file found - set to onboarding
      onboarding = true;
    }

    // LittleFS.end();  //End - need to prevent issue with OTA updates
  } else {
    //could not mount filesystem
    DEBUG_PRINTLN("failed to mount FS");
    DEBUG_PRINTLN("LittleFS Formatted. Restarting ESP.");
    onboarding = true;
  }
}

//======================================
// Write config file to flash (LittleFS)
//======================================
void writeConfigFile(bool restart_ESP) {
  //Write settings to LittleFS (reboot to save)

  if (LittleFS.begin()) {
    DynamicJsonDocument doc(1024);
    doc.clear();
    //Add any values to save to JSON document
    doc["device_name"] = deviceName;
    doc["clock_mode"] = defaultClockMode;
    doc["max_milliamps"] = milliamps;
    doc["led_brightness"] = brightness;

    doc["hour_format"] = hourFormat;
    doc["time_zone"] = timeZone;
    doc["gmt_offset"] = gmtOffsetHours;
    doc["dst_offset"] = dstOffsetHours;

    doc["ntp_server"] = ntpServer;
    doc["score_team_left"] = scoreboardTeamLeft;
    doc["score_team_right"] = scoreboardTeamRight;

    if (useBuzzer) {
      doc["use_buzzer"] = 1;
    } else {
      doc["use_buzzer"] = 0;
    }

    doc["clock_color"] = webColorClock;

    File configFile = LittleFS.open("/config.json", "w");
    if (!configFile) {
      DEBUG_PRINTLN("failed to open config file for writing");
      configFile.close();
      return;
    } else {
      DEBUG_SERIALIZE(doc);
      serializeJson(doc, configFile);
      DEBUG_PRINTLN("Settings saved.");
      configFile.close();
      // LittleFS.end();
      if (restart_ESP) {
        ESP.restart();
      }
    }
  } else {
//could not mount filesystem
    DEBUG_PRINTLN("failed to mount FS");
  }
}

/* =========================
    HTML BUILDING BLOCKS
   =========================*/
//Opening tags, responsive viewport and page style shared by every page
String htmlPageStart(const String &title, const String &textColor, const String &extraHead) {
  String html = "<html><head>";
  html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";  //make page responsive
  html += extraHead;
  html += "<title>" + title + "</title>";
  html += "<style>body { background-color: " PAGE_BACKGROUND_COLOR "; font-family: Arial, Helvetica, Sans-Serif; Color: " + textColor + "; }</style>";
  html += "</head><body>";
  return html;
}

String htmlPageStart(const String &title, const String &textColor) {
  return htmlPageStart(title, textColor, "");
}

String htmlControlButton(const String &id, const String &label, const String &backgroundColor) {
  String html = "<button type=\"button\" id=\"" + id + "\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px;";
  if (backgroundColor.length() > 0) {
    html += " background-color: " + backgroundColor + ";";
  }
  html += "\">" + label + "</button>";
  return html;
}

String htmlRunStopButton(const String &id, bool running) {
  return htmlControlButton(id, running ? "Stop" : "Run", running ? STOP_BUTTON_COLOR : RUN_BUTTON_COLOR);
}

String htmlHomeButton() {
  return htmlControlButton("btnHome", "Home", RUN_BUTTON_COLOR);
}

//Mode/navigation button on the main page
String htmlModeButton(const String &id, const String &label, const String &href, bool active) {
  String html = "<td><button id=\"" + id + "\" style=\"font-size: 20px; ";
  html += active ? "background-color: " MODE_ACTIVE_COLOR "; font-weight: bold; " : "background-color: " MODE_INACTIVE_COLOR "; ";
  html += "text-align: center; border-radius: 8px; width: 140px; height: 60px;\" onclick=\"location.href = '" + href + "';\">" + label + "</button></td>";
  return html;
}

//Reset/Run/Display/Edit block shared by all of the clock control pages.
//name is the clock's button suffix, e.g. "GameClk" -> btnRstGameClk/btnRunGameClk/btnEditGameClk/gameClkTimer
String htmlClkControls(const String &heading, const String &name, bool running) {
  String timerId = name;
  timerId.setCharAt(0, tolower(name.charAt(0)));
  timerId += "Timer";

  String html = "<H1>" + heading + "</H1>";
  html += htmlControlButton("btnRst" + name, "Reset", "");
  html += HTML_LINE_SPACE;
  html += htmlRunStopButton("btnRun" + name, running);
  html += HTML_LINE_SPACE;
  html += "<div id=\"" + timerId + "\" style=\"font-size: 48px; color: black; \"></div>";
  html += htmlControlButton("btnEdit" + name, "Edit", "");
  html += HTML_LINE_SPACE;
  return html;
}

String htmlGameClkControls() {
  return htmlClkControls("Game Clock Controls", "GameClk", syncGameAndShotClks ? (runGameClk|runShotClk) : runGameClk);
}

String htmlShotClkControls() {
  return htmlClkControls("Shot Clock Controls", "ShotClk", syncGameAndShotClks ? (runGameClk|runShotClk) : runShotClk);
}

void replaceGameClkPlaceholders(String &page) {
  page.replace("INITIAL_GAME_CLK_VAL", String(gameClkMilliSecCnt));
  page.replace("RESET_GAME_CLK_VAL", String(gameClkMilliSecRstCnt));
  page.replace("GAME_CLK_ENABLE", String(runGameClk));
}

void replaceShotClkPlaceholders(String &page) {
  page.replace("INITIAL_SHOT_CLK_VAL", String(shotClkMilliSecCnt));
  page.replace("RESET_SHOT_CLK_VAL", String(shotClkMilliSecRstCnt));
  page.replace("SHOT_CLK_ENABLE", String(runShotClk));
}

/* =========================
    PRIMARY WEB PAGES
   =========================*/
void webMainPage() {
  String mainPage;
  if (onboarding) {
    //Show portal/onboarding page
    mainPage = htmlPageStart("VAR_APP_NAME Onboarding", "#000000");
    mainPage += "<h1>VAR_APP_NAME Onboarding</h1>";
    mainPage += "Please enter your WiFi information below. These are CASE-SENSITIVE and limited to 64 characters each.<br><br>";
    mainPage += "<form method=\"post\" enctype=\"application/x-www-form-urlencoded\" action=\"/onboard\">\
      <table>\
      <tr>\
      <td><label for=\"ssid\">SSID:</label></td>\
      <td><input type=\"text\" name=\"ssid\" maxlength=\"64\" value=\"";
    mainPage += wifiSSID;
    mainPage += "\"></td></tr>\
        <tr>\
        <td><label for=\"wifipw\">Password:</label></td>\
        <td><input type=\"password\" name=\"wifipw\" maxlength=\"64\" value=\"";
    mainPage += wifiPW;
    mainPage += "\"></td></tr></table><br>";
    mainPage += "<b>Device Name: </b>Please give this device a unique name from all other devices on your network, including other installs of VAR_APP_NAME. ";
    mainPage += "This will be used to set the WiFi and OTA hostnames.<br><br>";
    mainPage += "16 alphanumeric (a-z, A-Z, 0-9) characters max, no spaces:";
    mainPage += "<table>\
        <tr>\
        <td><label for=\"devicename\">Device Name:</label></td>\
        <td><input type=\"text\" name=\"devicename\" maxlength=\"16\" value=\"";
    mainPage += deviceName;
    mainPage += "\"></td></tr>";
    mainPage += "</table><br><br>";
    mainPage += "<b>Max Milliamps: </b>Enter the max current the LEDs are allowed to draw.  This should be about 80% of the rated peak max of the power supply. ";
    mainPage += "Valid values are 5000 to 25000.  See documentation for more info.<br><br>";
    mainPage += "<table>\
        <tr>\
        <td><labelfor=\"maxmilliamps\">Max Milliamps:</label></td>\
        <td><input type=\"number\" name=\"maxmilliamps\" min=\"5000\" max=\"25000\" step=\"1\" value=\"";
    mainPage += String(milliamps);
    mainPage += "\"></td></tr>";
    mainPage += "</table><br><br>";
    mainPage += "<input type=\"submit\" value=\"Submit\">";
    mainPage += "</form>";

  } else {
    //Normal Settings Page
    mainPage = htmlPageStart("VAR_APP_NAME Main Page", "#0000ff");
    mainPage += "<H1>VAR_APP_NAME Settings and Options</H1>";
    mainPage += "Firmware Version: VAR_CURRENT_VER<br><br>";
    mainPage += "<table border=\"1\" >";
    mainPage += "<tr><td>Device Name:</td><td>" + deviceName + "</td</tr>";
    mainPage += "<tr><td>WiFi Network:</td><td>" + WiFi.SSID() + "</td</tr>";
    mainPage += "<tr><td>MAC Address:</td><td>" + strMacAddr + "</td</tr>";
    mainPage += "<tr><td>IP Address:</td><td>" + baseIPAddress + "</td</tr>";
    mainPage += "<tr><td>Max Milliamps:</td><td>" + String(milliamps) + "</td></tr>";
    mainPage += "</table><br>";

    //Standard mode button header
    mainPage += "<H2>Mode Display & Control</H2>";
    mainPage += "<table><tr><td>";

    mainPage += "<button type=\"button\" id=\"btnLEDToggle\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px; "; 
    if (ledsOn) {
      mainPage += "background-color: #63de3e;\" \">Display On";
    } else {
      mainPage += "background-color: #c9535a;\" \">Display Off";
    }
    
    mainPage += "</button></td>";

    mainPage += "<td>&nbsp;</td><td>&nbsp;</td>";
    mainPage += "</tr><tr><td>&nbsp;</td></tr><tr>";

    mainPage += htmlModeButton("btnclock", "Shot Clock", "./shot_clock", clockMode == ShotClkMode);
    mainPage += htmlModeButton("btnclock", "Game Clock", "./game_clock", clockMode == GameClkMode);
    mainPage += htmlModeButton("btnclock", "Game &amp; Shot Clock", "./game_and_shot_clk", clockMode == GameAndShotClkMode);
    mainPage += HTML_LINE_SPACE;

    mainPage += htmlModeButton("btnclock", "Pace Clock", "./pace_clk", clockMode == PaceClkMode);
    mainPage += HTML_LINE_SPACE;

    //Display JSON Config File
    mainPage += htmlModeButton("btnDisplayConfigFile", "View Config", "./view_config", true);
  }

  //JavaScript Section
  mainPage += "<script>";
  mainPage += homepage_js;
  mainPage += "</script>";

  mainPage += "</body></html>";
  mainPage.replace("VAR_APP_NAME", APPNAME);
  mainPage.replace("VAR_CURRENT_VER", VERSION);
  mainPage.replace("INITIAL_DISPLAY_ON_STATE", String(ledsOn));
  server.send(200, "text/html", mainPage);
}

void webShotClockPage() {
  clockMode = ShotClkMode;

  String message = htmlPageStart("Shot Clock Controls", "#0000ff");
  message += htmlShotClkControls();
  message += HTML_LINE_SPACE;
  message += htmlHomeButton();
  message += HTML_LINE_SPACE;

  //JavaScript Section
  message += "<script>";
  message += utils_js;
  message += shot_clk_only_js;
  message += shot_clk_js;
  message += "</script>";

  message += "</body></html>";

  replaceShotClkPlaceholders(message);

  server.send(200, "text/html", message);
}

void webGameClockPage() {
  clockMode = GameClkMode;

  String message = htmlPageStart("Game Clock Controls", "#0000ff");
  message += htmlGameClkControls();
  message += htmlHomeButton();
  message += HTML_LINE_SPACE;

  //JavaScript Section
  message += "<script>";
  message += utils_js;
  message += game_clk_only_js;
  message += game_clk_js;
  message += "</script>";

  message += "</body></html>";

  replaceGameClkPlaceholders(message);

  server.send(200, "text/html", message);
}

void webGameAndShotClockPage() {
  clockMode = GameAndShotClkMode;

  String message = htmlPageStart("Game & Shot Clock Controls", "#0000ff");
  message += htmlGameClkControls();
  message += htmlShotClkControls();
  message += HTML_LINE_SPACE;
  message += htmlHomeButton();
  message += HTML_LINE_SPACE;

  //Sync Clocks Checkbox
  message += "<label><input type=\"checkbox\" id=\"syncClksCheckbox\"";
  if (syncGameAndShotClks) {
    message += " checked";
  }
  message += "> Sync Shot Clock to Game Clock</label>";

  //JavaScript Section
  message += "<script>";
  message += utils_js;
  message += game_and_shot_clk_js;
  message += game_clk_js;
  message += shot_clk_js;
  message += "</script>";

  message += "</body></html>";

  replaceGameClkPlaceholders(message);
  replaceShotClkPlaceholders(message);
  message.replace("INITIAL_CHECKBOX_STATE", String(syncGameAndShotClks));
  message.replace("SYNC_CLKS", String(syncGameAndShotClks)); // Set the initial sync state

  server.send(200, "text/html", message);
}

void webPaceClockPage() {
  clockMode = PaceClkMode;
  // String message;

  // message = "<html><head>";

  // //Shot Clock Controls
  // message += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";  //make page responsive
  // message += "<title>Pace Clock Controls</title>\
  //   <style>\
  //   body { background-color: #cccccc; font-family: Arial, Helvetica, Sans-Serif; Color: #0000ff; }\
  //   </style>\
  //   </head>\
  //   <body>";

  // //Pace Clock Controls
  // message += "<H1>Pace Clock Controls</H1>";
  // message += "</td></tr>";

  // //Reset Pace Clock Button
  // message += "<button type=\"button\" id=\"btnRstPaceClk\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px; "; 
  // message += "\">Reset</button>";

  // message += "<input type=\"number\" inputmode=\"numeric\" pattern=\"\d*\" id=\"txtboxRolloverVal\" name=\"rolloverVal\" placeholder=60>";

  // message += "<br><br>";    //Line Space

  // //Pace Clock Run/Stop Button
  // message += "<button type=\"button\" id=\"btnRunPaceClk\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px; "; 
  // if (runPaceClk) {
  //   message += "background-color: #c9535a;\"\">Stop";
  // } else {
  //   message += "background-color: #63de3e;\"\">Run";
  // }
  // message += "</button></td>";

  // message += "<br><br>";    //Line Space

  // //Pace Clock Display
  // message += "<div id=\"paceClkTimer\" style=\"font-size: 48px; color: black; \"></div>";

  // //Edit Pace Clock Button
  // message += "<button type=\"button\" id=\"btnEditPaceClk\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px; "; 
  // message += "\">Edit</button>";

  // //Count Down Checkbox
  // if(paceCountdown) {
  //   message += R"rawliteral(
  //             <label>
  //               <input type="checkbox" id="checkboxPaceCountdown" checked>
  //               Countdown
  //             </label>)rawliteral";
  // } else {
  //   message += R"rawliteral(
  //             <label>
  //               <input type="checkbox" id="checkboxPaceCountdown">
  //               Countdown
  //             </label>)rawliteral";
  // }

  // message += "<br><br>";    //Line Space
  // message += "<br><br>";    //Line Space

  // //Home Button
  // message += "<button type=\"button\" id=\"btnHome\" style=\"font-size: 16px; border-radius: 8px; width: 140px; height: 40px; "; 
  // message += "background-color: #63de3e;\">";
  // message += "Home";
  // message += "</button></td>";

  // message += "<br><br>";    //Line Space

  // //JavaScript Section
  // message += "<script>";
  // message += utils_js;
  // message += pace_clk_js;
  // message += "</script>";

  // message += "</body></html>";

  // message.replace("INITIAL_PACE_CLK_VAL", String(paceClkMilliSecCnt));
  // message.replace("PACE_CLK_ROLLOVER_VAL", String(paceClkRolloverMilliSecCnt));
  // message.replace("PACE_CLK_ENABLE", String(runPaceClk));
  // message.replace("INITIAL_PACE_COUNTDOWN_STATE", boolToString(paceCountdown));

  // // HTML Section
  // message = pace_clk_html;

  // // JavaScript Section
  // message += "<script>";
  // message += utils_js;
  // message += pace_clk_js;
  // message += "</script>";

  // server.send(200, "text/html", message);

  // LittleFS.begin();

  // listFiles(LittleFS, "/", 1);  // Start at root, 1 level deep

  // LittleFS.begin();
  // File file = LittleFS.open("/pace_clk.html", "r");

  // if (!file) {
  //   server.send(404, "text/plain", "File not found");
  // } else {
  //   server.streamFile(file, "text/html");
  //   file.close();
  // }
  // LittleFS.end();
}

void webViewConfigPage() {
  LittleFS.begin();

  if (LittleFS.exists("/config.json")) {
      //file exists, reading and loading
      DEBUG_PRINTLN("reading config file");
      File file = LittleFS.open("/config.json", "r");
      String content;
      while (file.available()) {
        content += (char)file.read();
      }
      file.close();

      server.send(200, "text/plain", content);
  } else {
    server.send(404, "text/plain", "Config file not found");
  }
  
  //Dump a list of the files
  listFiles(LittleFS, "/", 1);  // Start at root, 1 level deep

  // LittleFS.end();
}

// ============================
//  Web Page Handlers
// ============================
//Every action handler replies with the same acknowledgement
void sendOk() {
  server.send(200, "text/plain", "OK");
}

//Read the "time" query argument (in milliseconds). Returns false when it is absent.
bool readTimeArgMillis(long &timeMillis) {
  if (!server.hasArg("time")) return false;
  timeMillis = server.arg("time").toInt();
  return true;
}

void handleOnboard() {
  uint32_t currentMillis = millis();
  uint32_t pageDelay = currentMillis + 5000;
  //Output web page to show while trying wifi join (refreshes once per second)
  String webPage = htmlPageStart("VAR_APP_NAME Onboarding", "#000000", "<meta http-equiv=\"refresh\" content=\"1\">");
  webPage += "<h3>Attempting to connect to Wifi</h3><br>";
  webPage += "Please wait...  If WiFi connection is successful, device will reboot and you will be disconnected from the VAR_APP_NAME AP.<br><br>";
  webPage += "Reconnect to normal WiFi, obtain the device's new IP address and go to that site in your browser.<br><br>";
  webPage += "If this page does remains after one minute, reset the controller and attempt the onboarding again.<br>";
  webPage += "</body></html>";
  webPage.replace("VAR_APP_NAME", APPNAME);
  server.send(200, "text/html", webPage);
  while (pageDelay > millis()) {
    yield();
  }

  //Handle initial onboarding - called from main page
  //Get vars from web page
  wifiSSID = server.arg("ssid");
  wifiPW = server.arg("wifipw");
  deviceName = server.arg("devicename");
  milliamps = server.arg("maxmilliamps").toInt();
  wifiHostName = deviceName;

  //Attempt wifi connection
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);  //Disable WiFi Sleep
#elif defined(ESP32)
  WiFi.setSleep(false);
#endif
  WiFi.mode(WIFI_STA);
  WiFi.hostname(wifiHostName);
  WiFi.begin(wifiSSID, wifiPW);
  DEBUG_PRINT("SSID:");
  DEBUG_PRINTLN(wifiSSID);
  DEBUG_PRINT("password: ");
  DEBUG_PRINTLN(wifiPW);
  DEBUG_PRINT("Connecting to WiFi (onboarding)");

  if (waitForWifiConnection("Could not connect to WiFi during onboarding.")) {
    //Save settings to LittleFS and reboot
    writeConfigFile(true);
  }
}

void handleRestart() {
  String restartMsg = htmlPageStart("Controller Restart", "#000088");
  restartMsg += "<H1>Controller restarting...</H1><br>\
      <H3>Please wait</H3><br>\
      After the controller completes the boot process, you may click the following link to return to the main page:<br><br>\
      <a href=\"http://";
  restartMsg += baseIPAddress;
  restartMsg += "\">Return to settings</a><br>";
  restartMsg += "</body></html>";
  server.send(200, "text/html", restartMsg);
  delay(1000);
  ESP.restart();
}

void handleDisplayOnToggle() {
  //Function for turning display "off", while allowing controller to run
  //Equivalent to setting brightness to 0 or non-zero 
  ledsOn = !ledsOn; //Toggle the LED State
  if (ledsOn) {
    if ((holdBrightness > 250) || (holdBrightness < 5)) {
      holdBrightness = 25;   //provide default value
    } 
    brightness = holdBrightness;
  } else {
    holdBrightness = brightness;
    brightness = 0;
  }
  FastLED.setBrightness(brightness);
  FastLED.show();

  sendOk();
}

void handleRstShotClk() {
  unsigned long deltaMilliSecCnt;
  //Reset the LED Counter
  shotClkMilliSecCnt = shotClkMilliSecRstCnt;
  lastShotClkMilliSecCnt = shotClkMilliSecRstCnt;

  //If the shot clock is greater than the game clock then make them equal
  if(shotClkMilliSecCnt > gameClkMilliSecCnt) {
    displayShotClkValue(gameClkMilliSecCnt/1000, CRGB::Green);
  } else {
    displayShotClkValue(shotClkMilliSecCnt/1000, CRGB::Green);
  }
  
  FastLED.show();
  DEBUG_PRINTLN("shotClkMilliSecCnt " + String(shotClkMilliSecCnt/1000));
  sendOk();
}

void handleEditShotClk() {

  readTimeArgMillis(shotClkMilliSecCnt);

  //If the shot clock is greater than the game clock then make them equal
  if(gameClkMilliSecCnt < shotClkMilliSecCnt) {
    shotClkMilliSecCnt = gameClkMilliSecCnt;
    displayShotClkValue(round((float(shotClkMilliSecCnt))/1000), CRGB::Green);
  }
  displayShotClkValue(round((float(shotClkMilliSecCnt))/1000), CRGB::Green);
  lastShotClkMilliSecCnt = shotClkMilliSecCnt;

  FastLED.show();
  DEBUG_PRINTLN("shotClkMilliSecCnt " + String(shotClkMilliSecCnt/1000));

  sendOk();
}

void handleSyncClks() {
  syncGameAndShotClks = true;
  //If either clock is running, make them both run
  runGameClk = runShotClk | runGameClk;
  runShotClk = runShotClk | runGameClk;
  sendOk();
}

void handleUnSyncClks() {
  syncGameAndShotClks = false;
  sendOk();
}

void handleToggleRunShotClk() {
  runShotClk = !runShotClk;
  if(syncGameAndShotClks) {
    runGameClk = runShotClk;
  }
  sendOk();
}

void handleRstGameClk() {
  //Reset the LED Counter
  gameClkMilliSecCnt = gameClkMilliSecRstCnt;
  lastGameClkMilliSecCnt = gameClkMilliSecRstCnt;
  displayGameClkValue(gameClkMilliSecCnt/1000, CRGB::Green);
  FastLED.show();
  DEBUG_PRINTLN("gameClkMilliSecCnt " + String(gameClkMilliSecCnt/1000));
  sendOk();
}

void handleEditGameClk() {

  readTimeArgMillis(gameClkMilliSecCnt);

  displayGameClkValue(round((float(gameClkMilliSecCnt))/1000), CRGB::Green);
  lastGameClkMilliSecCnt = gameClkMilliSecCnt;

  //If the shot clock is greater than the game clock then make them equal
  if(gameClkMilliSecCnt < shotClkMilliSecCnt) {
    shotClkMilliSecCnt = gameClkMilliSecCnt;
    lastShotClkMilliSecCnt = gameClkMilliSecCnt;
    displayShotClkValue(round((float(shotClkMilliSecCnt))/1000), CRGB::Green);
  }

  FastLED.show();
  DEBUG_PRINTLN("gameClkMilliSecCnt " + String(gameClkMilliSecCnt/1000));

  sendOk();
}

void handleToggleRunGameClk() {
  runGameClk = !runGameClk;
  if(syncGameAndShotClks) {
    runShotClk = runGameClk;
  }
  // #if defined(SERIAL_DEBUG) && (SERIAL_DEBUG == 1)
  //   Serial.println("test = " + String(test));
  // #endif
  // test++;

  sendOk();
}

void handleRstPaceClk() {
  unsigned long deltaMilliSecCnt;
  //Reset the LED Counter
  paceClkMilliSecCnt = paceCountdown ? paceClkRolloverMilliSecCnt : 0;
  lastPaceClkMilliSecCnt = paceCountdown ? paceClkRolloverMilliSecCnt : 0;

  displayPaceClkValue(paceClkMilliSecCnt/1000, CRGB::Green);
  
  FastLED.show();
  DEBUG_PRINTLN("paceClkMilliSecCnt " + String(paceClkMilliSecCnt/1000));
  sendOk();
}

void handleToggleRunPaceClk() {
  runPaceClk = !runPaceClk;
  sendOk();
}

void handleEditPaceClk() {
  readTimeArgMillis(paceClkMilliSecCnt);

  displayPaceClkValue(round((float(paceClkMilliSecCnt))/1000), CRGB::Green);
  lastPaceClkMilliSecCnt = paceClkMilliSecCnt;

  FastLED.show();
  DEBUG_PRINTLN("paceClkMilliSecCnt " + String(paceClkMilliSecCnt/1000));

  sendOk();
}

void handleTogglePaceCountdown() {
  if (server.hasArg("paceCountdown")) {
    // Get the value of the 'paceCountdown' parameter as a string
    String paceCountdownString = server.arg("paceCountdown");
    paceCountdown = stringToBool(paceCountdownString);
    DEBUG_PRINTLN("paceCountdownString = " + paceCountdownString);
    DEBUG_PRINTLN("paceCountdown = " + String(paceCountdown));
  }
  sendOk();
}

void handleSetPaceRolloverVal() {
  if (server.hasArg("paceClkRolloverCnt")) {
    // Get the value of the 'paceClkRolloverMilliSecCnt' parameter as a string
    String paceClkRolloverCntString = server.arg("paceClkRolloverCnt");
    paceClkRolloverMilliSecCnt = 1000*paceClkRolloverCntString.toInt();
    DEBUG_PRINTLN("paceClkRolloverCntString = " + paceClkRolloverCntString);
    DEBUG_PRINTLN("paceClkRolloverMilliSecCnt = " + String(paceClkRolloverMilliSecCnt));
  }
  sendOk();
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ----------------------------
//  Setup Web Handlers
// -----------------------------
void setupWebHandlers() {
  //Main pages
  server.on("/", webMainPage);
  server.on("/shot_clock", webShotClockPage);
  server.on("/game_clock", webGameClockPage);
  server.on("/game_and_shot_clk", webGameAndShotClockPage);
  // server.on("/pace_clk", webPaceClockPage);
  server.on("/view_config", webViewConfigPage);

  //Handlers/process actions
  server.on("/toggleDisplayOn", handleDisplayOnToggle);
  server.on("/rstShotClk", handleRstShotClk);
  server.on("/editShotClk", handleEditShotClk);
  server.on("/toggleRunShotClk", handleToggleRunShotClk);
  server.on("/rstGameClk", handleRstGameClk);
  server.on("/editGameClk", handleEditGameClk);
  server.on("/toggleRunGameClk", handleToggleRunGameClk);
  server.on("/onboard", handleOnboard);
  server.on("/restart", handleRestart);
  server.on("/syncClks", handleSyncClks);
  server.on("/unsyncClks", handleUnSyncClks);

  server.on("/rstPaceClk", handleRstPaceClk);
  server.on("/editPaceClk", handleEditPaceClk);
  server.on("/toggleRunPaceClk", handleToggleRunPaceClk);
  server.on("/togglePaceCountdown", handleTogglePaceCountdown);
  server.on("/setPaceRolloverVal", handleSetPaceRolloverVal);
  

  server.onNotFound(handleNotFound);
}

/* =====================================
    WIFI SETUP 
   =====================================
*/
void setupSoftAP() {
  //for onboarding
  WiFi.mode(WIFI_AP);
  WiFi.softAP(deviceName + "_AP");
  IPAddress Ip(192, 168, 4, 1);
  IPAddress NMask(255, 255, 255, 0);
  WiFi.softAPConfig(Ip, Ip, NMask);
DEBUG_PRINTLN("SoftAP Created");
DEBUG_PRINTLN("Web server starting...");
  // server.begin();
}

//Wait (up to 30 seconds) for the WiFi connection started by the caller to come up.
bool waitForWifiConnection(const char * failureMessage) {
  byte count = 0;
  while (WiFi.status() != WL_CONNECTED) {
    DEBUG_PRINT(".");
    // Stop if cannot connect
    if (count >= 60) {
      DEBUG_PRINTLN("");
      DEBUG_PRINTLN(failureMessage);
      return false;
    }
    delay(500);
    yield();
    count++;
  }
  return true;
}

bool setupWifi() {
  //attempt connection
  //if successful, return true else false
  delay(200);
  WiFi.hostname(wifiHostName);
  WiFi.begin();
  if (!waitForWifiConnection("Could not connect to WiFi.")) {
    return false;
  }
  //Successfully connected
  baseIPAddress = WiFi.localIP().toString();
  WiFi.macAddress(macAddr);
  strMacAddr = WiFi.macAddress();
DEBUG_PRINTLN("Connected to wifi... yay!");
DEBUG_PRINT("MAC Address: ");
DEBUG_PRINTLN(strMacAddr);
DEBUG_PRINT("IP Address: ");
DEBUG_PRINTLN(baseIPAddress);
DEBUG_PRINTLN("Starting web server...");
  // server.begin();
  return true;
}

// ============================================
//   MAIN SETUP
// ============================================
void setup() {
#if defined(SERIAL_DEBUG) && (SERIAL_DEBUG == 1)
  Serial.begin(115200);
  Serial.println("Starting setup...");
#endif
  esp_netif_init();
  setupWebHandlers();
  delay(500);

  readConfigFile();

  //Setup LEDs
  FastLED.addLeds<WS2812B, LED_DATA_PIN, GRB>(LEDs, NUM_LEDS);
  FastLED.setDither(false);
  FastLED.setCorrection(TypicalLEDStrip);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, milliamps);
  FastLED.setBrightness(brightness);
  fill_solid(LEDs, NUM_LEDS, CRGB::Black);
  FastLED.show();

  if (onboarding) {
    DEBUG_PRINTLN("Entering Onboarding setup...");
      LEDs[0] = CRGB::Blue; FastLED.show(); //TODO: In the future I should display an onboarding message on the LED Panel
      setupSoftAP();
  } else if (!setupWifi()) {
    DEBUG_PRINTLN("Wifi connect failed. Reentering onboarding...");
    LEDs[0] = CRGB::Red; FastLED.show(); //TODO: In the future I should display an onboarding message on the LED Panel
    setupSoftAP();
    onboarding = true;
  }
      
  runShotClk = 0;
  enShotClk = 1;
  shotClkMilliSecCnt = shotClkMilliSecRstCnt;

  runGameClk = 0;
  enGameClk = 1;
  gameClkMilliSecCnt = gameClkMilliSecRstCnt;

  fill_solid(LEDs, NUM_LEDS, CRGB::Black);
  displayShotClkValue(round((float(shotClkMilliSecCnt))/1000), CRGB::Green);
  displayGameClkValue(round((float(gameClkMilliSecCnt))/1000), 0, CRGB::Green);
  FastLED.show();

  //Setup for syncing to other slave clock controllers
  // esp_now_init();
  // esp_now_peer_info_t peerInfo = {};
  // memcpy(peerInfo.peer_addr, receiverAddress, 6);
  // peerInfo.channel = 0;
  // peerInfo.encrypt = false;
  // esp_now_add_peer(&peerInfo);
  // esp_now_register_send_cb(onSend);

  LittleFS.begin();
  server.serveStatic("/style.css", LittleFS, "/style.css");
  server.serveStatic("/pace_clk", LittleFS, "/pace_clk.html");
  server.serveStatic("/utils.js", LittleFS, "/utils.js");
  server.serveStatic("/pace_clk.js", LittleFS, "/pace_clk.js");
  server.begin();
};

// ===============================================================
//   MAIN LOOP
// ===============================================================
void loop() {
  int pixelPos;
  unsigned long milliSecCntr;
  unsigned long deltaMilliSecCnt;
  static unsigned long lastMilliSecCnt = 0;

  //Check if one sec has elasped
  milliSecCntr = millis();
  deltaMilliSecCnt = milliSecCntr - lastMilliSecCnt;
  if(runShotClk) shotClkMilliSecCnt = shotClkMilliSecCnt - deltaMilliSecCnt;
  if(runGameClk) gameClkMilliSecCnt = gameClkMilliSecCnt - deltaMilliSecCnt;
  if(runPaceClk) {
    if(paceCountdown) paceClkMilliSecCnt = paceClkMilliSecCnt - deltaMilliSecCnt;
    else paceClkMilliSecCnt = paceClkMilliSecCnt + deltaMilliSecCnt;
  }
  lastMilliSecCnt = milliSecCntr;

  //Shot Clock Update
  if((lastShotClkMilliSecCnt - shotClkMilliSecCnt) > 1000) {
    if(shotClkMilliSecCnt < 0) shotClkMilliSecCnt = 0; //Prevent negative count)
    lastShotClkMilliSecCnt = shotClkMilliSecCnt;

    //If the shot clock is greater than the game clock the shot clk will get 
    // update with the game clk below to keep them in sync.
    if(shotClkMilliSecCnt < gameClkMilliSecCnt) {
      displayShotClkValue(round((float(shotClkMilliSecCnt))/1000), CRGB::Green);
    }
    
    FastLED.show();
    DEBUG_PRINTLN("shotClkMilliSecCnt " + String(shotClkMilliSecCnt));

    // myData.clockTime = millis() / 1000;
    // myData.ledState = true;
    // esp_now_send(receiverAddress, (uint8_t *)&myData, sizeof(myData));
  }
  
  //Game Clock Update
  if((lastGameClkMilliSecCnt - gameClkMilliSecCnt) > 1000) {
    if(gameClkMilliSecCnt < 0) gameClkMilliSecCnt = 0; //Prevent negative count)
    lastGameClkMilliSecCnt = gameClkMilliSecCnt;
    displayGameClkValue(round((float(gameClkMilliSecCnt))/1000), CRGB::Green);

    //If the shot clock is greater than the game clock then make them equal
    if(shotClkMilliSecCnt > gameClkMilliSecCnt) {
      displayShotClkValue(round((float(gameClkMilliSecCnt))/1000), CRGB::Green);
    }

    FastLED.show();
    DEBUG_PRINTLN("gameClkMilliSecCnt " + String(gameClkMilliSecCnt));
  }

  //Pace Clock Update
  if(abs((lastPaceClkMilliSecCnt - paceClkMilliSecCnt)) > 1000) {
    int paceClkCnt = round((float(paceClkMilliSecCnt))/1000);
    if(paceClkCnt <= 0) {
      paceClkMilliSecCnt = paceClkMilliSecCnt + paceClkRolloverMilliSecCnt; //Rollover for countdown
      paceClkCnt = paceClkRolloverMilliSecCnt/1000;
    } else if(paceClkCnt >= paceClkRolloverMilliSecCnt/1000) { 
      paceClkMilliSecCnt = paceClkMilliSecCnt - paceClkRolloverMilliSecCnt; //Rollover for count up
      paceClkCnt = 0;
    }
    lastPaceClkMilliSecCnt = paceClkMilliSecCnt;

    displayPaceClkValue(paceClkCnt, CRGB::Green);
    
    FastLED.show();
    DEBUG_PRINTLN("paceClkMilliSecCnt " + String(paceClkMilliSecCnt));
  }

  server.handleClient();

}

//Black out every pixel of a single 7 segment digit
void blankSevenSegDigit(const SevenSegPixelPos &digitPixels) {
  for (byte seg = 0; seg < 7; seg++) {
    for (byte j = 0; j < MAX_NUM_LEDS_PER_SEGMENT; j++) {
      int pixelPos = digitPixels[seg][j];
      if (pixelPos >= 0) LEDs[pixelPos] = CRGB::Black;  //Negative one indicates an unused pixel
    }
  }
}

//Draw a single digit (0-9) into a 7 segment digit position
void displaySevenSegDigit(const SevenSegPixelPos &digitPixels, byte digit, CRGB color) {
  blankSevenSegDigit(digitPixels);
  for (byte seg = 0; seg < 7; seg++) {
    if (!((SevenSegDigits[digit] >> seg) & 1)) continue;  //Skip the segments that are not active
    for (byte j = 0; j < MAX_NUM_LEDS_PER_SEGMENT; j++) {
      int pixelPos = digitPixels[seg][j];
      if (pixelPos >= 0) LEDs[pixelPos] = color;
    }
  }
}

void blankSevenSegDigits(const SevenSegPixelPos digits[], byte numDigits) {
  for (byte digitPlace = 0; digitPlace < numDigits; digitPlace++) {
    blankSevenSegDigit(digits[digitPlace]);
  }
}

//Draw a two digit (00-99) value, digits[0] being the ones place
void displayTwoDigitValue(const SevenSegPixelPos digits[], int value, CRGB color) {
  displaySevenSegDigit(digits[1], value/10, color); //Tens Place
  displaySevenSegDigit(digits[0], value%10, color); //Ones Place
}

void setGameClkSeparatorColor(CRGB color) {
  for (byte seg = 0; seg < NUM_SEPARATOR_SEGS; seg++) {
    for (byte j = 0; j < PIXELS_PER_SEPARATOR_SEG; j++) {
      LEDs[gameClkSeparatorPixelPos[seg][j]] = color;
    }
  }
}

void allBlank() {
  for (int i = 0; i < NUM_LEDS; i++) {
    yield();
    LEDs[i] = CRGB::Black;
  }
  FastLED.show();
}

void disableShotClkValue() {
  blankSevenSegDigits(shotClkPixelPos, 2);
}

void displayShotClkValue(int value, CRGB color) {
  displayTwoDigitValue(shotClkPixelPos, value, color);
}

void disableShotClkDigit(byte digitPlace) {
  //digitPlace: 0 = Units, 1 = Tens
  blankSevenSegDigit(shotClkPixelPos[digitPlace]);
}

void displayShotClkDigit(byte digit, byte digitPlace, CRGB color) {
  //digitPlace: 0 = Units, 1 = Tens
  displaySevenSegDigit(shotClkPixelPos[digitPlace], digit, color);
}

void disableGameClkValue() {
  blankSevenSegDigits(gameClkPixelPos, 3);
  disableGameClkSeparator();
}

void displayGameClkValue(int min, int sec, CRGB color) {
  displayGameClkDigit(min%10,2,color); //Ones Minutes
  displayGameClkSeparator(CRGB::Green); //":"  TODO this only need to be called when the game clk is first enabled
  displayTwoDigitValue(gameClkPixelPos, sec, color); //Tens and Ones Seconds
}

void displayGameClkValue(int sec, CRGB color) {
  int min = sec / 60; //Calculate minutes from seconds
  sec = sec - min * 60; //Calculate remaining seconds
  displayGameClkValue(min, sec, color);
}

void disableGameClkDigit(byte digitPlace) {
  //digitPlace: 0 = Units, 1 = Tens, 2 = Minutes
  blankSevenSegDigit(gameClkPixelPos[digitPlace]);
}

void displayGameClkDigit(byte digit, byte digitPlace, CRGB color) {
  //digitPlace: 0 = Units, 1 = Tens, 2 = Minutes
  displaySevenSegDigit(gameClkPixelPos[digitPlace], digit, color);
}

void disableGameClkSeparator() {
  setGameClkSeparatorColor(CRGB::Black);
}

void displayGameClkSeparator(CRGB color) {
  setGameClkSeparatorColor(color);
}

void disablePaceClkValue() {
  blankSevenSegDigits(paceClkPixelPos, 2);
}

void displayPaceClkValue(int value, CRGB color) {
  displayTwoDigitValue(paceClkPixelPos, value, color);
}

void disablePaceClkDigit(byte digitPlace) {
  //digitPlace: 0 = Units, 1 = Tens
  blankSevenSegDigit(paceClkPixelPos[digitPlace]);
}

void displayPaceClkDigit(byte digit, byte digitPlace, CRGB color) {
  //digitPlace: 0 = Units, 1 = Tens
  displaySevenSegDigit(paceClkPixelPos[digitPlace], digit, color);
}

void onSend(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("Send Status: ");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

bool stringToBool(const String str) {
    return (str == "1" || str == "true" || str == "True");
}

void listFiles(fs::FS &fs, const char * dirname, uint8_t levels) {
  Serial.printf("Listing directory: %s\n", dirname);

  File root = fs.open(dirname);
  if (!root || !root.isDirectory()) {
    Serial.println("Failed to open directory");
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      Serial.print("DIR : ");
      Serial.println(file.name());
      if (levels) {
        listFiles(fs, file.name(), levels - 1);
      }
    } else {
      Serial.print("FILE: ");
      Serial.print(file.name());
      Serial.print("  SIZE: ");
      Serial.println(file.size());
    }
    file = root.openNextFile();
  }
}