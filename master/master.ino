#include <Wire.h>
#include <BH1750.h>
#include <ESP32Servo.h>
#include <AccelStepper.h>
#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials (same as collect_images)
const char* WIFI_SSID = "TP-Link_E706";
const char* WIFI_PASSWORD = "ducthien";

#define RXp2 16
#define TXp2 17

HardwareSerial CAM(2);
BH1750 lightMeter;
WebServer server(80);

const int LM393_PIN = 34; // cảm biến vật thể (LOW khi phát hiện)

// Stepper 28BYJ-48 (qua ULN2003)
const int STEPS_PER_REV = 2048;
const int STEPPER_PIN1 = 18;
const int STEPPER_PIN2 = 19;
const int STEPPER_PIN3 = 23;
const int STEPPER_PIN4 = 33;
const int STEPPER_HALF_TURN = STEPS_PER_REV; // 180° (tăng từ /2 lên để quay đúng 180 độ)
AccelStepper cupStepper(AccelStepper::HALF4WIRE, STEPPER_PIN1, STEPPER_PIN3, STEPPER_PIN2, STEPPER_PIN4);

// Servo đẩy quả
const int SERVO_PIN = 26;
const int SERVO_MIN_US = 500;
const int SERVO_MAX_US = 2400;
const int SERVO_HOME_ANGLE = 120;  // góc mặc định (vị trí nghỉ)
const int SERVO_PUSH_ANGLE = 0;    // góc đẩy (khi có lệnh)
const int SERVO_MOVE_DELAY_MS = 700;
Servo pusherServo;

// Ngưỡng ánh sáng (lux)
const float LUX_LOW_THRESHOLD = 40.0f;   // bật đèn khi thấp hơn
const float LUX_HIGH_THRESHOLD = 60.0f;  // tắt đèn khi cao hơn
const unsigned long LUX_SAMPLE_INTERVAL_MS = 500;
const unsigned long STATUS_PRINT_INTERVAL_MS = 2000;

// Thời gian chờ giữa các lệnh RUN
const unsigned long RUN_COOLDOWN_MS = 2000;

enum CupPosition {
  CUP_ONION,
  CUP_GARLIC
};

CupPosition currentCup = CUP_ONION;
bool flashOn = false;
bool waitingForResult = false;
bool objectPreviouslyPresent = false;
unsigned long lastLuxSampleMs = 0;
unsigned long lastRunCommandMs = 0;
unsigned long lastStatusPrintMs = 0;
float currentLux = NAN;
bool objectPresentNow = false;

// Web Dashboard data structures
#define MAX_LOGS 50
String logBuffer[MAX_LOGS];
int logIndex = 0;
int logCount = 0;
bool newLogsAvailable = false;

struct ClassificationRecord {
  String time;
  String label;
  float confidence;
};

#define MAX_HISTORY 20
ClassificationRecord history[MAX_HISTORY];
int historyIndex = 0;
int historyCount = 0;

int garlicCount = 0;
int onionCount = 0;
String lastLabel = "";
float lastConfidence = 0.0;

// Image storage
uint8_t* imageBuffer = nullptr;
size_t imageSize = 0;
bool imageAvailable = false;

void setup() {
  Serial.begin(115200);
  CAM.begin(115200, SERIAL_8N1, RXp2, TXp2);

  Wire.begin();
  lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);

  pinMode(LM393_PIN, INPUT);

  cupStepper.setMaxSpeed(600.0);
  cupStepper.setAcceleration(400.0);
  pusherServo.attach(SERVO_PIN, SERVO_MIN_US, SERVO_MAX_US);
  pusherServo.write(SERVO_HOME_ANGLE);  // Góc mặc định 120
  delay(100);

  // Connect to WiFi
  Serial.print("[MASTER] Connecting to WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int wifiRetries = 0;
  while (WiFi.status() != WL_CONNECTED && wifiRetries < 20) {
    delay(500);
    Serial.print(".");
    wifiRetries++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" Connected!");
    Serial.print("[MASTER] IP Address: ");
    Serial.println(WiFi.localIP());
    addLog("[MASTER] WiFi connected: " + WiFi.localIP().toString());
    
    // Setup HTTP server endpoints
    setupWebServer();
    server.begin();
    Serial.println("[MASTER] HTTP Server started");
    addLog("[MASTER] HTTP Server started on port 80");
  } else {
    Serial.println(" Failed!");
    Serial.println("[MASTER] Running without WiFi");
    addLog("[MASTER] WiFi connection failed");
  }

  Serial.println("[MASTER] READY");
  addLog("[MASTER] System initialized and ready");
}

void loop() {
  server.handleClient();  // Handle web requests
  handleSlaveLogs();
  handleHostCommands();
  updateLightingControl();
  checkObjectSensor();
  printStatusIfNeeded();
}

void setupWebServer() {
  // Enable CORS for all endpoints
  server.enableCORS(true);
  
  // GET /status - Return system status as JSON
  server.on("/status", HTTP_GET, []() {
    String json = "{";
    json += "\"lux\":" + String(currentLux, 1) + ",";
    json += "\"flash\":" + String(flashOn ? "true" : "false") + ",";
    json += "\"objectPresent\":" + String(objectPresentNow ? "true" : "false") + ",";
    json += "\"cupPosition\":\"" + String(currentCup == CUP_GARLIC ? "GARLIC" : "ONION") + "\",";
    json += "\"stepperPos\":" + String(cupStepper.currentPosition()) + ",";
    json += "\"waitingResult\":" + String(waitingForResult ? "true" : "false");
    json += "}";
    
    server.send(200, "application/json", json);
  });
  
  // GET /logs - Return new logs as JSON
  server.on("/logs", HTTP_GET, []() {
    String json = "{\"logs\":[";
    
    if (newLogsAvailable) {
      bool first = true;
      for (int i = 0; i < logCount; i++) {
        if (!first) json += ",";
        json += "\"" + escapeJson(logBuffer[i]) + "\"";
        first = false;
      }
      newLogsAvailable = false;
    }
    
    json += "]}";
    server.send(200, "application/json", json);
  });
  
  // GET /stats - Return statistics as JSON
  server.on("/stats", HTTP_GET, []() {
    String json = "{";
    json += "\"garlicCount\":" + String(garlicCount) + ",";
    json += "\"onionCount\":" + String(onionCount) + ",";
    json += "\"lastLabel\":\"" + lastLabel + "\",";
    json += "\"lastConfidence\":" + String(lastConfidence, 4) + ",";
    json += "\"history\":[";
    
    for (int i = 0; i < historyCount; i++) {
      if (i > 0) json += ",";
      json += "{";
      json += "\"time\":\"" + history[i].time + "\",";
      json += "\"label\":\"" + history[i].label + "\",";
      json += "\"confidence\":" + String(history[i].confidence, 4);
      json += "}";
    }
    
    json += "]}";
    server.send(200, "application/json", json);
  });
  
  // POST /command - Execute manual command
  server.on("/command", HTTP_POST, []() {
    if (server.hasArg("plain")) {
      String body = server.arg("plain");
      
      // Simple JSON parsing (look for "action" field)
      int actionIdx = body.indexOf("\"action\"");
      if (actionIdx >= 0) {
        int colonIdx = body.indexOf(":", actionIdx);
        int quoteStart = body.indexOf("\"", colonIdx);
        int quoteEnd = body.indexOf("\"", quoteStart + 1);
        
        if (quoteStart >= 0 && quoteEnd > quoteStart) {
          String action = body.substring(quoteStart + 1, quoteEnd);
          action.trim();
          
          bool success = executeCommand(action, body);
          
          String response = "{\"status\":\"" + String(success ? "OK" : "ERROR") + "\"}";
          server.send(200, "application/json", response);
          return;
        }
      }
    }
    
    server.send(400, "application/json", "{\"status\":\"ERROR\",\"message\":\"Invalid request\"}");
  });
  
  // GET /image - Return latest captured image
  server.on("/image", HTTP_GET, []() {
    if (imageAvailable && imageBuffer != nullptr && imageSize > 0) {
      server.send(200, "image/jpeg", (const char*)imageBuffer, imageSize);
    } else {
      // Send a placeholder or error
      server.send(404, "text/plain", "No image available");
    }
  });
  
  // OPTIONS requests for CORS preflight
  server.on("/status", HTTP_OPTIONS, []() {
    server.send(200);
  });
  server.on("/logs", HTTP_OPTIONS, []() {
    server.send(200);
  });
  server.on("/stats", HTTP_OPTIONS, []() {
    server.send(200);
  });
  server.on("/command", HTTP_OPTIONS, []() {
    server.send(200);
  });
  server.on("/image", HTTP_OPTIONS, []() {
    server.send(200);
  });
}

bool executeCommand(const String& action, const String& body) {
  addLog("[WEB] Command received: " + action);
  
  if (action == "trigger_run") {
    if (!waitingForResult) {
      triggerRun();
      return true;
    }
  } else if (action == "move_cup_garlic") {
    moveCupTo(CUP_GARLIC);
    return true;
  } else if (action == "move_cup_onion") {
    moveCupTo(CUP_ONION);
    return true;
  } else if (action == "test_servo") {
    dispenseToCup();
    return true;
  } else if (action == "set_servo_angle") {
    // Parse angle from params
    int angleIdx = body.indexOf("\"angle\"");
    if (angleIdx >= 0) {
      int colonIdx = body.indexOf(":", angleIdx);
      int numStart = colonIdx + 1;
      int numEnd = body.indexOf(",", numStart);
      if (numEnd == -1) numEnd = body.indexOf("}", numStart);
      
      if (numEnd > numStart) {
        String angleStr = body.substring(numStart, numEnd);
        angleStr.trim();
        int angle = angleStr.toInt();
        
        if (angle >= 0 && angle <= 180) {
          pusherServo.write(angle);
          addLog("[WEB] Servo set to " + String(angle) + " degrees");
          return true;
        }
      }
    }
  } else if (action == "flash_on") {
    sendCommandToSlave("FLASH_ON");
    flashOn = true;
    return true;
  } else if (action == "flash_off") {
    sendCommandToSlave("FLASH_OFF");
    flashOn = false;
    return true;
  }
  
  return false;
}

String escapeJson(const String& str) {
  String result = str;
  result.replace("\"", "\\\"");
  result.replace("\\", "\\\\");
  result.replace("\n", "\\n");
  result.replace("\r", "\\r");
  result.replace("\t", "\\t");
  return result;
}

void addLog(const String& message) {
  logBuffer[logIndex] = message;
  logIndex = (logIndex + 1) % MAX_LOGS;
  if (logCount < MAX_LOGS) logCount++;
  newLogsAvailable = true;
  
  Serial.println(message);
}

void addToHistory(const String& label, float confidence) {
  // Get timestamp
  unsigned long seconds = millis() / 1000;
  unsigned long minutes = seconds / 60;
  unsigned long hours = minutes / 60;
  String timestamp = String(hours % 24) + ":" + 
                    (minutes % 60 < 10 ? "0" : "") + String(minutes % 60) + ":" +
                    (seconds % 60 < 10 ? "0" : "") + String(seconds % 60);
  
  history[historyIndex].time = timestamp;
  history[historyIndex].label = label;
  history[historyIndex].confidence = confidence;
  
  historyIndex = (historyIndex + 1) % MAX_HISTORY;
  if (historyCount < MAX_HISTORY) historyCount++;
  
  lastLabel = label;
  lastConfidence = confidence;
  
  // Update counters
  if (label.equalsIgnoreCase("garlic")) {
    garlicCount++;
  } else if (label.equalsIgnoreCase("onion")) {
    onionCount++;
  }
}

void handleSlaveLogs() {
  static String incomingData = "";
  static bool receivingImage = false;
  static size_t expectedImageSize = 0;
  static size_t receivedImageSize = 0;
  
  while (CAM.available()) {
    char c = CAM.read();
    
    if (receivingImage) {
      // Receiving binary image data
      if (imageBuffer && receivedImageSize < expectedImageSize) {
        imageBuffer[receivedImageSize++] = c;
        
        if (receivedImageSize >= expectedImageSize) {
          // Image complete
          imageSize = expectedImageSize;
          imageAvailable = true;
          receivingImage = false;
          addLog("[MASTER] Image received (" + String(imageSize) + " bytes)");
        }
      }
    } else {
      if (c == '\n') {
        incomingData.trim();
        
        if (incomingData.length() > 0) {
          // Check for IMAGE_START command
          if (incomingData.startsWith("IMAGE_START:")) {
            int colonPos = incomingData.indexOf(':');
            if (colonPos >= 0) {
              String sizeStr = incomingData.substring(colonPos + 1);
              expectedImageSize = sizeStr.toInt();
              
              if (expectedImageSize > 0 && expectedImageSize < 100000) { // Max 100KB
                // Allocate buffer
                if (imageBuffer) free(imageBuffer);
                imageBuffer = (uint8_t*)malloc(expectedImageSize);
                
                if (imageBuffer) {
                  receivingImage = true;
                  receivedImageSize = 0;
                  addLog("[MASTER] Receiving image (" + String(expectedImageSize) + " bytes)");
                } else {
                  addLog("[MASTER] Failed to allocate image buffer");
                }
              }
            }
          } else {
            // Normal log message
            addLog("[CAM] " + incomingData);
            processSlaveMessage(incomingData);
          }
        }
        
        incomingData = "";
      } else {
        incomingData += c;
      }
    }
  }
}

void handleHostCommands() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    if (cmd.length() == 0) {
      return;
    }
    sendCommandToSlave(cmd);
    addLog("[MASTER] SENT → " + cmd);
  }
}

void updateLightingControl() {
  unsigned long now = millis();
  if (now - lastLuxSampleMs < LUX_SAMPLE_INTERVAL_MS) {
    return;
  }
  lastLuxSampleMs = now;

  float lux = lightMeter.readLightLevel();
  if (isnan(lux) || lux < 0) {
    addLog("[MASTER] BH1750 read error");
    return;
  }

  currentLux = lux;

  if (!flashOn && lux < LUX_LOW_THRESHOLD) {
    sendCommandToSlave("FLASH_ON");
    flashOn = true;
    addLog("[MASTER] Lux low (" + String(lux, 1) + "), requesting flash ON");
  } else if (flashOn && lux > LUX_HIGH_THRESHOLD) {
    sendCommandToSlave("FLASH_OFF");
    flashOn = false;
    addLog("[MASTER] Lux high (" + String(lux, 1) + "), requesting flash OFF");
  }
}

void checkObjectSensor() {
  bool objectPresent = (digitalRead(LM393_PIN) == LOW); // tùy cảm biến, LOW thường là có vật
  objectPresentNow = objectPresent;

  if (objectPresent && !objectPreviouslyPresent) {
    if (!waitingForResult && (millis() - lastRunCommandMs) > RUN_COOLDOWN_MS) {
      triggerRun();
    }
  }

  if (!objectPresent) {
    objectPreviouslyPresent = false;
  } else if (!objectPreviouslyPresent) {
    objectPreviouslyPresent = true;
  }
}

void triggerRun() {
  sendCommandToSlave("RUN");
  waitingForResult = true;
  lastRunCommandMs = millis();
  addLog("[MASTER] RUN command sent");
}

void processSlaveMessage(const String& msg) {
  if (msg.indexOf("FLASH ON") >= 0) {
    flashOn = true;
  } else if (msg.indexOf("FLASH OFF") >= 0) {
    flashOn = false;
  }

  if (msg.indexOf("RUN END") >= 0) {
    waitingForResult = false;
    // Request image after classification
    sendCommandToSlave("GET_IMAGE");
  }

  int majorityIdx = msg.indexOf("Final majority over 5 runs:");
  if (majorityIdx >= 0) {
    String result = msg.substring(majorityIdx);
    int colonPos = result.indexOf(':');
    if (colonPos >= 0) {
      int start = colonPos + 2;
      int spacePos = result.indexOf(' ', start);
      if (spacePos == -1) {
        spacePos = result.length();
      }
      String label = result.substring(start, spacePos);
      label.trim();
      
      // Extract confidence if available
      float confidence = 0.5;
      int avgIdx = result.indexOf("avg=");
      if (avgIdx >= 0) {
        int avgStart = avgIdx + 4;
        int avgEnd = result.indexOf(",", avgStart);
        if (avgEnd == -1) avgEnd = result.indexOf(")", avgStart);
        if (avgEnd > avgStart) {
          String confStr = result.substring(avgStart, avgEnd);
          confidence = confStr.toFloat();
        }
      }
      
      addToHistory(label, confidence);
      handleClassificationResult(label);
    }
    waitingForResult = false;
  }
}

void handleClassificationResult(const String& label) {
  if (label.length() == 0) {
    addLog("[MASTER] Empty label received");
    return;
  }

  String lower = label;
  lower.toLowerCase();

  CupPosition target;
  if (lower.indexOf("garlic") >= 0) {
    target = CUP_GARLIC;
  } else if (lower.indexOf("onion") >= 0) {
    target = CUP_ONION;
  } else {
    addLog("[MASTER] Unknown label: " + label);
    return;
  }

  moveCupTo(target);
  dispenseToCup();
}

void moveCupTo(CupPosition target) {
  if (target == currentCup) {
    addLog("[MASTER] Cup already at target");
    return;
  }

  int steps = (target == CUP_GARLIC) ? STEPPER_HALF_TURN : -STEPPER_HALF_TURN;
  addLog("[MASTER] Rotating stepper " + String(steps) + " steps");
  long targetSteps = cupStepper.currentPosition() + steps;
  cupStepper.moveTo(targetSteps);
  while (cupStepper.distanceToGo() != 0) {
    cupStepper.run();
  }
  currentCup = target;
}

void dispenseToCup() {
  addLog("[MASTER] Activating servo to dispense");
  pusherServo.write(SERVO_PUSH_ANGLE);  // Quay về 0
  delay(SERVO_MOVE_DELAY_MS);
  pusherServo.write(SERVO_HOME_ANGLE);  // Quay trở về 120
  delay(SERVO_MOVE_DELAY_MS);
}

void sendCommandToSlave(const String& cmd) {
  CAM.println(cmd);
}

void printStatusIfNeeded() {
  unsigned long now = millis();
  if (now - lastStatusPrintMs < STATUS_PRINT_INTERVAL_MS) {
    return;
  }
  lastStatusPrintMs = now;

  String status = "[STATUS] ";
  status += "Lux=";
  if (isnan(currentLux)) {
    status += "N/A";
  } else {
    status += String(currentLux, 1);
  }
  status += ", Flash=";
  status += flashOn ? "ON" : "OFF";
  status += ", Object=";
  status += objectPresentNow ? "YES" : "NO";
  status += ", WaitingResult=";
  status += waitingForResult ? "YES" : "NO";
  status += ", Cup=";
  status += (currentCup == CUP_GARLIC) ? "GARLIC" : "ONION";
  status += ", StepPos=";
  status += cupStepper.currentPosition();

  Serial.println(status);
}
