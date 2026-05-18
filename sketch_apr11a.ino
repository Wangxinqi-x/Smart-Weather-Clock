#include <WiFi.h>
#include <time.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

// ========== WiFi配置 ==========
const char* ssid     = "魈";
const char* password = "xiao0417";

// ========== 心知天气API配置 ==========
const char* weatherApiKey = "Sr6xeZ3a86VREpl19";
const char* city          = "hefei";

// ========== NTP服务器配置 ==========
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 8 * 3600;
const int   daylightOffset_sec = 0;

// ========== UART配置 ==========
HardwareSerial Stm32Serial(1);

bool wifiConnected = false;
bool ntpSynced = false;
unsigned long lastNtpSend = 0;
int fetchCount = 0;

int mapWeatherCode(int seniverseCode) {
    switch(seniverseCode) {
        case 0:  return 0;   // 晴
        case 1:  return 1;   // 多云
        case 2:  return 2;   // 阴
        case 3:  return 3;   // 阵雨
        case 4:  return 6;   // 雷阵雨
        case 5:  return 7;   // 冰雹
        case 6:  return 3;   // 雨
        case 7:  return 3;   // 小雨
        case 8:  return 3;   // 大雨
        case 9:  return 4;   // 雪
        case 10: return 5;   // 雾
        case 30: return 5;   // 雾
        default: return 1;
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    
    Serial.println("\n================================");
    Serial.println("ESP32-C3 Weather Sender");
    Serial.println("================================");
    
    Stm32Serial.begin(115200, SERIAL_8N1, 6, 7);
    delay(100);
    Serial.println("UART1: GPIO6=RX, GPIO7=TX -> STM32 USART1");
    
    Serial.print("Connecting to WiFi: ");
    Serial.println(ssid);
    WiFi.begin(ssid, password);
    
    int wifiRetry = 0;
    while (WiFi.status() != WL_CONNECTED && wifiRetry < 30) {
        delay(500);
        Serial.print(".");
        wifiRetry++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.println("\nWiFi connected!");
        Serial.print("IP: ");
        Serial.println(WiFi.localIP());
        
        configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
        Serial.println("NTP syncing...");
        
        struct tm timeinfo;
        int ntpRetry = 0;
        while (!getLocalTime(&timeinfo) && ntpRetry < 20) {
            delay(500);
            Serial.print(".");
            ntpRetry++;
        }
        
        if (ntpRetry < 20) {
            ntpSynced = true;
            Serial.println("\nNTP synced!");
            sendNTPTime();
            sendWiFiInfo();
            fetchAndSendWeather();
        }
    } else {
        Serial.println("\nWiFi connection failed!");
    }
    
    Serial.println("================================\n");
}

void loop() {
    unsigned long now = millis();
    
    if (now - lastNtpSend >= 1000) {
        lastNtpSend = now;
        if (ntpSynced) {
            sendNTPTime();
        }
        if (fetchCount % 10 == 0) {
            sendWiFiInfo();
        }
        if (fetchCount % 30 == 0 && wifiConnected) {
            fetchAndSendWeather();
        }
        fetchCount++;
    }
    
    if (wifiConnected && WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi lost, reconnecting...");
        WiFi.reconnect();
        delay(5000);
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("WiFi reconnected");
        }
    }
    
    delay(100);
}

void sendNTPTime() {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        char timeBuf[64];
        strftime(timeBuf, sizeof(timeBuf), "[NTP]%Y-%m-%d %H:%M:%S", &timeinfo);
        Stm32Serial.println(timeBuf);
        Serial.println("Sent: " + String(timeBuf));
    }
}

void sendWiFiInfo() {
    if (WiFi.status() == WL_CONNECTED) {
        String result = "[WIFI]Xiao";
        Stm32Serial.println(result);
        Serial.println("Sent: " + result);
    }
}

void fetchAndSendWeather() {
    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("WiFi not connected, skip weather");
        return;
    }
    
    HTTPClient http;
    String url = "http://api.seniverse.com/v3/weather/now.json?key=" + 
                 String(weatherApiKey) + "&location=" + String(city) + 
                 "&language=zh-Hans&unit=c";
    
    Serial.println("Fetching weather...");
    http.begin(url);
    http.setTimeout(5000);
    int httpCode = http.GET();
    
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("HTTP failed: %d\n", httpCode);
        http.end();
        return;
    }
    
    String payload = http.getString();
    http.end();
    
    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, payload);
    if (error) {
        Serial.println("JSON parse error");
        return;
    }
    
    String temperature = doc["results"][0]["now"]["temperature"].as<String>();
    int seniverseCode = doc["results"][0]["now"]["code"].as<int>();
    int iconIndex = mapWeatherCode(seniverseCode);
    String weatherText = doc["results"][0]["now"]["text"].as<String>();
    
    // 发送拼音城市名 + 温度数字（不带单位）
    String result = "[WEATHER]hefei," + temperature + "," + String(iconIndex);
    Stm32Serial.println(result);
    
    // 串口打印显示带摄氏度的符号
    Serial.println("Sent: " + result);
    Serial.println("Weather: " + weatherText + ", " + temperature + "℃");
}
