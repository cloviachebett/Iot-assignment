#include <WebServer.h>
#include <WiFi.h>
#include "secrets.h"
WebServer Iot(80); 

int led = 2;


String currentWifiList = "<p style='color:#64748b; font-size:14px;'>Click scan to locate nearby networks.</p>";

String page() {
  return "<!DOCTYPE html>"
  "<html lang='en'>"
  "<head>"
      "<meta charset='UTF-8'>"
      "<meta name='viewport' content='width=device-width, initial-scale=1.0'>"
      "<title>ESP32 IoT Dashboard</title>"
      "<style>"
          "* { box-sizing: border-box; margin: 0; padding: 0; font-family: Arial, sans-serif; }"
          "body { background-color: #f0f2f5; color: #333; padding: 20px; display: flex; flex-direction: column; align-items: center; min-height: 100vh; }"
          "h1 { margin-bottom: 20px; color: #1e293b; text-align: center; }"
          ".dashboard { display: flex; width: 100%; max-width: 1000px; gap: 20px; flex-wrap: wrap; }"
          ".container { background: #ffffff; flex: 1; min-width: 300px; padding: 25px; border-radius: 12px; box-shadow: 0 4px 6px rgba(0,0,0,0.05); border: 1px solid #e2e8f0; }"
          "h2 { margin-bottom: 15px; color: #334155; border-bottom: 2px solid #f1f5f9; padding-bottom: 8px; }"
          "button, input[type='submit'] { background-color: #3b82f6; color: white; border: none; padding: 12px 20px; font-size: 16px; border-radius: 6px; cursor: pointer; width: 100%; font-weight: bold; transition: background 0.2s; }"
          "button:hover, input[type='submit']:hover { background-color: #2563eb; }"
          "button:disabled { background-color: #94a3b8; cursor: not-allowed; }"
          ".wifi-list { margin-top: 15px; max-height: 300px; overflow-y: auto; }"
          ".wifi-item { display: flex; justify-content: space-between; padding: 10px; border-bottom: 1px solid #f1f5f9; font-size: 14px; }"
          ".wifi-item:last-child { border-bottom: none; }"
          ".wifi-name { font-weight: bold; }"
          ".wifi-rssi { color: #059669; font-weight: bold; }"
          "form { display: flex; flex-direction: column; gap: 15px; }"
          ".form-group { display: flex; flex-direction: column; gap: 5px; }"
          "label { font-size: 14px; color: #64748b; font-weight: bold; }"
          "input[type='number'] { padding: 10px; border: 1px solid #cbd5e1; border-radius: 6px; font-size: 16px; }"
          "input[type='number']:focus { outline: 2px solid #3b82f6; }"
          ".status-msg { font-size: 14px; color: #059669; text-align: center; margin-top: 5px; font-weight: bold; }"
      "</style>"
  "</head>"
  "<body>"
      "<h1>ESP32 Control Center</h1>"
      "<div class='dashboard'>"
          "<div class='container'>"
              "<h2>Wi-Fi Networks</h2>"
              "<button id='scanBtn' onclick='startScan()'>SCAN NOW</button>"
              "<div class='wifi-list' id='wifiContainer'>" + currentWifiList + "</div>"
          "</div>"
          "<div class='container'>"
              "<h2>LED Delay Configuration</h2>"
              "<form action='/set-delay' method='GET' target='hidden-frame'>"
                  "<div class='form-group'>"
                      "<label for='delayInput'>Blink Delay (milliseconds):</label>"
                      "<input type='number' id='delayInput' name='delay' min='10' max='10000' placeholder='e.g. 500' required>"
                  "</div>"
                  "<input type='submit' value='Update Delay' onclick='showStatus()'>"
              "</form>"
              "<div id='statusMsg' class='status-msg'></div>"
              "<iframe name='hidden-frame' style='display:none;'></iframe>"
          "</div>"
      "</div>"
      "<script>"
          "function startScan() {"
              "const btn = document.getElementById('scanBtn');"
              "const container = document.getElementById('wifiContainer');"
              "btn.disabled = true;"
              "btn.innerText = 'Scanning...';"
              "container.innerHTML = '<p>Scanning...</p>';"
              "fetch('/scan').then(response => response.text()).then(() => {"
                  "setTimeout(getScanResults, 3500);"
              "});"
          "}"
          "function getScanResults() {"
              "fetch('/get-networks').then(response => response.text()).then(html => {"
                  "document.getElementById('wifiContainer').innerHTML = html;"
                  "const btn = document.getElementById('scanBtn');"
                  "btn.disabled = false;"
                  "btn.innerText = 'SCAN NOW';"
              "});"
          "}"
          "function showStatus() {"
              "const val = document.getElementById('delayInput').value;"
              "if(val) {"
                  "const msg = document.getElementById('statusMsg');"
                  "msg.innerText = 'Delay updated to ' + val + 'ms successfully!';"
                  "setTimeout(() => { msg.innerText = ''; }, 3000);"
              "}"
          "}"
      "</script>"
  "</body>"
  "</html>";
}


void handleMe() {
  digitalWrite(led, HIGH);
  Iot.sendHeader("Location", "/");
  Iot.send(303);
}

void handleRoot() {
  Iot.send(200, "text/html", page());
}


void handleScan() {
  WiFi.scanNetworks(true); 
  Iot.send(200, "text/plain", "Scan Started");
}

void handleGetNetworks() {
  int n = WiFi.scanComplete();
  String html = "";
  
  
  if (n > 0) {
    for (int i = 0; i < n; ++i) {
      html += "<div class='wifi-item'>";
      html += "  <span class='wifi-name'>" + WiFi.SSID(i) + "</span>";
      html += "  <span class='wifi-rssi'>" + String(WiFi.RSSI(i)) + " dBm</span>";
      html += "</div>";
    }
    currentWifiList = html;
    WiFi.scanDelete();
  }
  
  Iot.send(200, "text/html", html);
}



void handleSetDelay() {
  if (Iot.hasArg("delay")) {
    String val = Iot.arg("delay");
    
    Serial.println("New delay requested: " + val);
  }
  Iot.send(200, "text/plain", "OK");
}

void setup() {
  pinMode(led, OUTPUT);
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, Pass);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.println("connecting");
    delay(1000);
  }
  Serial.println("connected");
  Serial.println(WiFi.localIP());

  
  Iot.on("/", handleRoot);
  Iot.on("/me", handleMe);
  Iot.on("/scan", handleScan);
  Iot.on("/get-networks", handleGetNetworks);
  Iot.on("/set-delay", handleSetDelay);
  
  Iot.begin();
}

void loop() {
  Iot.handleClient();
}
