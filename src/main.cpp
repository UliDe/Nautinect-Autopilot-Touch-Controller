/** Nautinect Touch-Controller
 *
 *  control the Nautinect Autopilot via TouchScreen
 *
 *  Version 1.0, 2025-10-18, uda
 * 
 */

#include <Arduino.h>
#include <NimBLEDevice.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <SPI.h>
#include <TouchManager.h>

/**
 * Display
 */
#define CS_PIN    33  //15  // Touchscreen CS
// #define TIRQ_PIN  25  //4  // Optional: Interrupt-Pin - not used

TFT_eSPI tft = TFT_eSPI();
XPT2046_Touchscreen ts(CS_PIN);

unsigned int course = 888;
unsigned int lastCourse = 888;
uint16_t const TFT_AP_RD = 0xd224;
uint16_t const TFT_AP_GN = 0x55c5;
uint16_t const TFT_AP_GR = 0x738E;

TouchManager touch;
uint const TS_MIN_X = 216;
uint const TS_MAX_X = 3916;
uint const TS_MIN_Y = 160;
uint const TS_MAX_Y = 3967;

/**
 * Bluetooth
 */
static NimBLEUUID serviceUUID("AB0828B1-198E-4351-B779-901FA0E0371E");
static NimBLEUUID charUUIDSensor("0972EF8C-7613-4075-AD52-756F33D4Da91");
static NimBLEUUID charUUIDStatus("0438da27-ea40-461a-b9bc-f486f40f401c");
static NimBLEUUID charUUIDDebugLog("260fa370-1e43-4c17-bedd-69b540b76116");
static NimBLEUUID charUUIDLog("3c81b902-f9db-45ae-920e-f902c0ad59ca");
static NimBLEUUID charUUIDcmd("4ac8a682-9736-4e5d-932b-e9b31405049c");

NimBLEClient* pClient = nullptr;
NimBLERemoteCharacteristic* pSensorChar = nullptr;
NimBLERemoteCharacteristic* pStatusChar = nullptr;
NimBLERemoteCharacteristic* pLogChar = nullptr;
NimBLERemoteCharacteristic* pDebugLogChar = nullptr;
NimBLERemoteCharacteristic* pCmdChar = nullptr;
unsigned long lastConnectionCheckTime = 0;
bool apConnected = true;

struct SensorData {
  float heading;
  float headingD;
  float pitch;
  float roll;
  String infoString;
};

SensorData latestData;
unsigned long lastUpdate = 0;
bool apState = false;    // true: AP active, false: AP STBY
bool apStateChanged = false;
int targetHeading = -1;
bool targetHeadingChanged = false;


const int btnPin = 27;
bool lastBtnState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;
unsigned int reconnectCounts = 0;

bool sendCommand (String cmd);
void drawCourse();

void setAP(bool state) {
	Serial.printf("setAP(): last known AP-Status is %s  --> %s\n", (apState?"true":"false"), (state?"true":"false"));
	if (state != apState) {
		String befehl = apState ? "apOff,1" : "apOn,1";
		sendCommand(befehl);
		apState = state;
		drawCourse();
	}
}

void setTargetHeading (int delta) {
  if (apState) {
    targetHeading = (targetHeading + delta + 360) % 360;	// targetHeading always wihtin 0 - 359
    Serial.printf("Did change course by %d to new value %d\n", delta, targetHeading);
		char _targetHeading[14];
		sprintf(_targetHeading, "apTarget,%3d", targetHeading);
		sendCommand(_targetHeading);
		drawCourse();
  }
  else {
    Serial.println("AutoPilot isn't active.");
  }
}

/**
 * (Touch-)Display-Handling
 */
void drawCourse() {
	tft.setTextFont(7);
  tft.setTextSize(2);
  tft.setTextColor(apConnected ? TFT_WHITE : TFT_AP_GR);
  tft.setTextDatum(MC_DATUM);
	
	int h = tft.fontHeight();	// just numbers ...
	int x = tft.width()/2;
	int y = h;

	int currHeading = apConnected ? int (latestData.heading + 0.5) : 888;
	
	int w=tft.textWidth("888");
	
	Serial.printf ("target: x: %d, y %d, w: %d, h: %d\n", x, y, w, h);
  tft.fillRect(x-w/2,y-h/2,w,h, TFT_BLACK);
  char valueStr[4];
	if (apConnected && apState)
	  sprintf(valueStr, "%03d", targetHeading);
	else
	  strcpy(valueStr, "---");
		

  tft.drawString(valueStr, x, y, 7);

	tft.setTextSize(1);
	w = tft.textWidth("888");
	y = y + h + 5;
	Serial.printf ("sensor: x: %d, y %d, w: %d, h: %d\n", x, y, w, h);
  tft.fillRect(x-w/2,y-h/2,w,h, TFT_BLACK);
	if (apConnected)
		sprintf(valueStr, "%03d", currHeading);
  tft.drawString(valueStr, x, y, 7);
}
/**
 * /(Touch-)Display-Handling
 */



/**
 * BLE-Handling
 */
void sensorNotifyCallback(NimBLERemoteCharacteristic* pChar, uint8_t* data, size_t length, bool isNotify) {
  String raw = String((char*)data);
  // Serial.println("Value: " + String((char*)data, length));
  sscanf(raw.c_str(), "%f,%f,%f,%f", &latestData.heading, &latestData.headingD, &latestData.pitch, &latestData.roll);
	if (targetHeading == -1) {
		targetHeading = latestData.heading;
	}
}

void statusNotifyCallback(NimBLERemoteCharacteristic* pChar, uint8_t* data, size_t length, bool isNotify) {
	std::string received((char*)data, length);
	char cmd[50] = {0};
	int value = -99;

	sscanf(received.c_str(), "%49[^,],%d", cmd, &value);
	// Serial.print("Info: ");
	// Serial.write ((const uint8_t*) data, length);
	// Serial.println();
	Serial.printf("  ->  cmd: %s / value: %d\n", cmd, value);
	apState = (strcmp(cmd, "apOn") == 0) ? true : (strcmp(cmd, "apOff") == 0) ? false : apState;
	if ((strcmp(cmd, "apOn") == 0) || (strcmp(cmd, "apOff") == 0)) {	
		Serial.printf ("Autopilot gesetzt auf %s\n", (apState ? "AKTIV" : "STANDBY"));
		apStateChanged = true;
	}
	if (strcmp(cmd, "apTarget") == 0) {
		targetHeading = (value + 360) % 360;
		targetHeadingChanged = true;
		Serial.printf("targetHeading gesetzt auf %d\n", targetHeading);
	}
}

void logNotifyCallback(NimBLERemoteCharacteristic* pChar, uint8_t* data, size_t length, bool isNotify) {
  Serial.println(String((char*)data, length));
}

void debugLogNotifyCallback(NimBLERemoteCharacteristic* pChar, uint8_t* data, size_t length, bool isNotify) {
  Serial.println(String((char*)data, length));
}


bool sendCommand(String cmd) {
	/**
	 * Commands:
	 * headingSource,<n>	n=0:AP compass, n=1:PhoneCompass, n=2:phone GPS, n=3: AWA, n=44:TWA
	 * apOn,<n>	n is headingSource
	 * apOff,<n> n is headingSource
	 * apTarget,<n>	n is target-course
	 * sendSettings	-> get current AP status data 
	 * 
	 * PID Settings
	 * precision,<n> -> precision(degrees), default is 2 
	 * precision_route,<n>	->	route precision (1.0)
	 * gainP,<n>	-> default 
	 * gainI,<n>	-> default 0
	 * gainD,<n>	-> default 30
	 * gainFF,<n>	-> default 10
	 * gainDD,<n>	-> default 10
	 */
  Serial.printf("Sende Befehl: %s\n", cmd.c_str());
  if (pCmdChar->canWrite()) {
    bool success =  pCmdChar->writeValue(cmd.c_str(), cmd.length(), false);   //  false: don't expect return value
    Serial.printf(" Befehl %s gesendet.\n", (success ? "erfolgreich" : "NICHT"));
    return success;
  }
  else {
    Serial.println ("ERROR: characteristic is r/o.");
    return false;
  }
}


bool connectToAP () {

	if (pClient && pClient->isConnected()) {
    pClient->disconnect();
		// delete subscriptions
		if (pSensorChar) {pSensorChar->unsubscribe(); pSensorChar=nullptr;}
		if (pStatusChar) {pStatusChar->unsubscribe(); pStatusChar=nullptr;}
		if (pLogChar) {pLogChar->unsubscribe(); pLogChar=nullptr;}
		if (pDebugLogChar) pDebugLogChar->unsubscribe();
    NimBLEDevice::deleteClient(pClient);
    pClient = nullptr;
    delay(100);
		Serial.printf("pClient disonnected and deleted.\n");
  }

  NimBLEScan* pScan = NimBLEDevice::getScan();
  pScan->setActiveScan(true);
  NimBLEScanResults results = pScan->getResults(5*1000, false);  //scans for 5" blocking
	pScan->stop();
	delay(200);

  Serial.printf("%d devices found\n", results.getCount());
  int APIdx = -1;

	// find AP via advertised Service UUID
  for (int i = 0; i < results.getCount(); i++) {  // look for AutoPilot
    const NimBLEAdvertisedDevice* device = results.getDevice(i);
		
		delay (50);
    // Serial.println("address: " + String(device->getAddress().toString().c_str()));
    // Serial.println("name: " + String(device->getName().c_str()));
    // Serial.println("RSSI: " + String(device->getRSSI()));
    // Serial.println("complete advertising: " + String(device->toString().c_str()));
		std::string nameStr = device->getName().empty() ? "" : "\"" + device->getName() + "\"";
    Serial.printf(
			"device #%d: %s %s\n", 
			i, 
			device->getAddress().toString().c_str(), 
			nameStr.c_str()
		);
    if (device->haveServiceUUID() && device->isAdvertisingService(serviceUUID) || device->getName() == "AutoPilot") {
			APIdx = i;
			Serial.printf("  %s found as #%d in list of devices nearby.\n", device->getName().c_str(), APIdx);
			break;
		}
  }

	if (APIdx == -1) {
		Serial.println("AutoPilot not found -> Controller disabled.");
    return false;
	}

	const NimBLEAdvertisedDevice* device = results.getDevice(APIdx);
  if (!device) {
    Serial.printf("ERROR: getDevice(%d) returned nullptr\n", APIdx);
    return false;
  }	

	// create & configure client
	pClient = NimBLEDevice::createClient();
  if (!pClient) {
    Serial.println("ERROR: Failed to create NimBLE client!");
    return false;
  }

  class MyClientCallbacks : public NimBLEClientCallbacks {
    void onDisconnect(NimBLEClient* pClient) {
      Serial.println("Disconnected from server.");
      apConnected = false;
    }
  };
  pClient->setClientCallbacks(new MyClientCallbacks(), false);

	// NimBLEDevice::setSecurityAuth(true, true, true);
	NimBLEDevice::setSecurityAuth(false, false, false);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

	// Establish connection	
	delay(200);
	if (!pClient->connect(device, true)) {
    Serial.printf(
			"Client was not able to connect to \"%s\" (@ %s)\n",
			device->getName().c_str(),
			device->getAddress().toString().c_str()
		);
    return false;
	}

	Serial.printf("Client connected, Services advertised: ");
  for (int j = 0; j < device->getServiceUUIDCount(); j++) {
    Serial.printf("%s   ", device->getServiceUUID(j).toString().c_str());
  }
  Serial.printf("\nnegotiated MTU: %d\n", pClient->getMTU());

	// get Service and Characteristics 
  NimBLERemoteService* pService = pClient->getService(serviceUUID);
  if (!pService) {
    Serial.printf(
			"Service %s not found on \"%s\"\n",
			serviceUUID.toString().c_str(),
			device->getName().c_str()
		);
    return false;
  }

  Serial.printf("Connected to %s\n", device->getName().c_str());
  pSensorChar = pService->getCharacteristic(charUUIDSensor);
  pStatusChar = pService->getCharacteristic(charUUIDStatus);
  pLogChar = pService->getCharacteristic(charUUIDLog);
  pDebugLogChar = pService->getCharacteristic(charUUIDDebugLog);
  pCmdChar = pService->getCharacteristic(charUUIDcmd);

  // set subscriptions
  if (pSensorChar && pSensorChar->canNotify()) {
    pSensorChar->subscribe(true, sensorNotifyCallback);
    Serial.println("  -> cb for sensordata registered.");
  }
  if (pStatusChar && pStatusChar->canNotify()) {
    pStatusChar->subscribe(true, statusNotifyCallback);
    Serial.println("  -> cb for statusdata registered.");
  }
  if (pLogChar && pLogChar->canNotify()) {
    pLogChar->subscribe(true, logNotifyCallback);
    Serial.println("  -> cb for logging-data registered.");
  } else {
    Serial.println("  !!! Logging does not notify. !!!");
  }
  if (pDebugLogChar && pDebugLogChar->canNotify()) {
    pDebugLogChar->subscribe(true, debugLogNotifyCallback);
    Serial.println("  -> cb for debug-log registered.");
  } else {
    Serial.println("  !!! Debug-Logging does not notify. !!!");
  }
  if (pCmdChar && !pCmdChar->canWrite()) {
    Serial.println("  !!! Command characteristic is r/o. !!!");
  }

  // connection established
  if (pClient->isConnected()) {
    Serial.println("will set all buttons to active");
    touch.drawAll(true);
    sendCommand("sendSettings");
    touch.setButtonState(0, apState);
    apConnected = true;
    reconnectCounts = 0;
    return true;
  }

  return false;
}
// /connectToAP()
/**
 * BLE-Handling
 */



void setup() {
  Serial.begin(115200);
  Serial.printf("Starting Nautinect-Controller\n");

  pinMode(btnPin, INPUT_PULLUP); // just for testing

  tft.init();
  tft.setRotation(1); // Landscape
	tft.fillScreen(TFT_BLACK);

	SPI.begin();
  ts.begin();
  ts.setRotation(1);

  touch.addTouchButton(TouchShape::CIRCLE, 80, 80, 40, 0, TFT_AP_RD, "-1", -1, &setTargetHeading);
  touch.addTouchButton(TouchShape::CIRCLE, 80, 180, 50, 0, TFT_AP_RD, "-10", -10, &setTargetHeading);
  touch.addTouchButton(TouchShape::CIRCLE, 420, 80, 40, 0, TFT_AP_GN, "+1", 1, &setTargetHeading);
  touch.addTouchButton(TouchShape::CIRCLE, 420, 180, 50, 0, TFT_AP_GN, "+10", 10, &setTargetHeading);
	touch.addToggleButton(TouchShape::RECT, 240-80+4, 250, 160,60, TFT_AP_GR, TFT_AP_RD, "STBY", "AUTO", 0, &setAP);


  /** Initialize NimBLE and set the device name */
  NimBLEDevice::init("Nautinect-Controller");
  /** Optional: set the transmit power */
  NimBLEDevice::setPower(3); /** 3dbm */

  connectToAP();
}

void loop() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int x = tft.width() - map(p.x, TS_MIN_X, TS_MAX_X, 0, tft.width());
    int y = tft.height() - map(p.y, TS_MIN_Y, TS_MAX_Y, 0, tft.height());
    Serial.print("Touch detected. ");
    Serial.printf("X: %d (%d) / Y: %d (%d)\n", x, p.x, y, p.y);
    touch.processTouch(x,y);
    delay(200); // Entprellung
  }

  if ((millis() - lastConnectionCheckTime) > 500) {
    if (pClient&& pClient->isConnected()) {
			/*
			// physical button
      int btnState = digitalRead(btnPin);
    
      if (btnState == LOW) {
        lastDebounceTime = millis();
        lastBtnState = btnState;
      }
    
      if (lastBtnState == LOW && btnState == HIGH && (millis() - lastDebounceTime > debounceDelay)) {
        Serial.println("TASTE LOSGELASSEN");
        apState = !apState;
        String befehl = apState ? "apOn,1" : "apOff,1";
        sendCommand(befehl);
        lastBtnState = btnState;
      }
			*/

      if (pClient && pClient->isConnected() && (millis() - lastUpdate > 2000)) {
        lastUpdate = millis();
        Serial.printf("Heading: %.1f, HeadingD: %.1f, Pitch: %.1f, Roll: %.1f\n", 
          latestData.heading, latestData.headingD, latestData.pitch, latestData.roll);
        if (int(latestData.heading+.5) != lastCourse) {
					lastCourse = int(latestData.heading+.5);
          drawCourse();
        }
				if (apStateChanged || targetHeadingChanged) {
					touch.setButtonState(0, apState);
					drawCourse();
					if (apStateChanged) apStateChanged = false;
					if (targetHeadingChanged) targetHeadingChanged = false;
				}
      }
    }
    else {
			if (reconnectCounts++ >= 10) 
				ESP.restart();

      Serial.printf("\n-----\n#%d - Trying to connect to AutoPilot.\n", reconnectCounts);
			if (apConnected) {
				Serial.printf("apConnected is false -> redrawing Buttons\n");
				apConnected = false;
				touch.drawAll(false);		// set all buttons inactive
				drawCourse();
			}
      connectToAP();
    }
  }


}


