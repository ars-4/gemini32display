#include <Arduino_GFX_Library.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define TFT_BL 14
Arduino_DataBus *bus = new Arduino_ESP32SPI(11, 10, 12, 13, -1);
Arduino_GFX *gfx = new Arduino_ST7789(bus, 1, 1, true, 170, 320, 35, 0, 35, 0);

const char* ssid = "Executive Office";
const char* password = "007007007";
const char* apiUrl = "https://gemini32display.vercel.app/";

unsigned long lastTime = 0;
unsigned long timerDelay = 10000; 

void typeText(String message, uint16_t fg, int size, String alignment, bool clearFirst = true);

void setup() {
  if (!gfx->begin()) while (1);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);

  gfx->fillScreen(0x0000); 
  typeText("Connecting to WiFi...", 0xFFFF, 1, "center", true);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  typeText("Connected!", 0x07E0, 2, "center", true);
  delay(1000);
}

void loop() {
  if ((millis() - lastTime) > timerDelay) {
    if (WiFi.status() == WL_CONNECTED) {
      fetchAPI();
    } else {
      typeText("WiFi Lost", 0xF800, 1, "center", true);
    }
    lastTime = millis();
  }
}

void fetchAPI() {
  HTTPClient http;
  http.begin(apiUrl);
  http.setTimeout(10000); 
  
  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    DynamicJsonDocument doc(4096); 
    DeserializationError error = deserializeJson(doc, payload);

    if (!error) {
      JsonArray array = doc.as<JsonArray>();

      if (array.size() > 0) {
        const char* bgStr = array[0]["bg"] | "0000";
        uint16_t bgColor = (uint16_t)strtol(bgStr, NULL, 16);
        gfx->fillScreen(bgColor);
      }

      for (JsonObject obj : array) {
        const char* msg = obj["msg"] | "";
        const char* fgStr = obj["fg"] | "FFFF";
        int size = obj["size"] | 1;
        const char* align = obj["alignment"] | "center";

        uint16_t fg = (uint16_t)strtol(fgStr, NULL, 16);
        
        typeText(String(msg), fg, size, String(align), false); 
      }
    } else {
      typeText("JSON Parse Error", 0xF800, 1, "center", true);
    }
  } else {
    String errorMsg = "HTTP Error: " + String(httpCode);
    typeText(errorMsg, 0xF800, 1, "center", true);
  }
  http.end();
}

void typeText(String message, uint16_t fg, int size, String alignment, bool clearFirst) {
  if (clearFirst) {
    gfx->fillScreen(0x0000); 
  }
  
  gfx->setTextSize(size);
  gfx->setTextColor(fg);

  int screenWidth = 320;
  int screenHeight = 170;
  int lineHeight = size * 10; 

  String words[50];
  int wordCount = 0;
  String tempMsg = message;
  while (tempMsg.length() > 0 && wordCount < 50) {
    int spaceIndex = tempMsg.indexOf(' ');
    if (spaceIndex != -1) {
      words[wordCount++] = tempMsg.substring(0, spaceIndex);
      tempMsg = tempMsg.substring(spaceIndex + 1);
    } else {
      words[wordCount++] = tempMsg;
      tempMsg = "";
    }
  }

  String lines[10];
  int lineCount = 0;
  String currentLine = "";
  for (int i = 0; i < wordCount; i++) {
    int16_t x1, y1; uint16_t w, h;
    String testLine = currentLine + (currentLine.length() > 0 ? " " : "") + words[i];
    gfx->getTextBounds(testLine.c_str(), 0, 0, &x1, &y1, &w, &h);
    if (w > screenWidth - 20) {
      lines[lineCount++] = currentLine;
      currentLine = words[i];
    } else {
      currentLine = testLine;
    }
  }
  lines[lineCount++] = currentLine;

  int totalBlockHeight = lineCount * lineHeight;
  int startY = 10; 
  if (alignment.startsWith("center")) startY = (screenHeight - totalBlockHeight) / 2;
  else if (alignment.startsWith("bottom")) startY = screenHeight - totalBlockHeight - 10;

  for (int i = 0; i < lineCount; i++) {
    int16_t x1, y1; uint16_t w, h;
    gfx->getTextBounds(lines[i].c_str(), 0, 0, &x1, &y1, &w, &h);
    
    int startX = 10; 
    if (alignment.endsWith("Right")) startX = screenWidth - w - 10;
    else if (alignment.endsWith("enter") || alignment == "center") startX = (screenWidth - w) / 2;

    gfx->setCursor(startX, startY + (i * lineHeight));

    for (int j = 0; j < lines[i].length(); j++) {
      gfx->print(lines[i][j]);
      delay(50); 
    }
  }
}