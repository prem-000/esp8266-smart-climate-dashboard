#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <DHT.h>

#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

const char* ssid = "salaar";
const char* password = "jagadeesh";

ESP8266WebServer server(80);

// Store last 10 readings
float tempHistory[10] = {0};
float humHistory[10] = {0};
int indexData = 0;
bool filled = false;

String generateIcon(float t, float h) {
  if (t > 35) return "☀️";      // Hot
  else if (t > 25) return "🌤️"; // Warm
  else if (h > 70) return "🌧️"; // Humid
  else return "☁️";             // Cool/normal
}

String webpage(float t, float h) {
  String icon = generateIcon(t, h);

  // Convert data arrays to JavaScript arrays
  String tempData = "[";
  String humData = "[";
  int len = filled ? 10 : indexData;
  for (int i = 0; i < len; i++) {
    tempData += String(tempHistory[i]);
    humData += String(humHistory[i]);
    if (i < len - 1) { tempData += ","; humData += ","; }
  }
  tempData += "]";
  humData += "]";

  String color;
  if (t <= 20) color = "#00bfff";     // cool blue
  else if (t <= 30) color = "#00ff7f"; // mild green
  else if (t <= 35) color = "#ffd700"; // warm yellow
  else color = "#ff4500";              // hot red

  String page = "<!DOCTYPE html><html><head><meta charset='UTF-8'>";
  page += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  page += "<title>Smart Climate Dashboard</title>";
  page += "<script src='https://cdn.jsdelivr.net/npm/chart.js'></script>";
  page += "<style>";
  page += "body {font-family:Poppins, sans-serif; background:linear-gradient(135deg,#74ebd5,#ACB6E5);color:#333;display:flex;flex-direction:column;align-items:center;justify-content:center;height:100vh;margin:0;}";
  page += ".card{background:rgba(255,255,255,0.9);border-radius:20px;padding:25px;text-align:center;width:90%;max-width:400px;box-shadow:0 8px 30px rgba(0,0,0,0.2);}";
  page += ".icon{font-size:60px;animation:spin 5s linear infinite;}";
  page += "@keyframes spin{0%{transform:rotate(0deg);}100%{transform:rotate(360deg);}}";
  page += ".gauge{width:100%;height:25px;background:#ddd;border-radius:15px;margin:15px 0;overflow:hidden;}";
  page += ".bar{height:100%;border-radius:15px;transition:width 1s ease, background 1s ease;}";
  page += "canvas{margin-top:20px;}";
  page += "</style></head><body>";
  
  page += "<div class='card'>";
  page += "<div class='icon'>" + icon + "</div>";
  page += "<h2>Smart Climate Monitor</h2>";
  page += "<h3>🌡 Temperature: " + String(t, 1) + "°C</h3>";
  page += "<div class='gauge'><div class='bar' style='width:" + String(map(t, 0, 50, 0, 100)) + "%;background:" + color + ";'></div></div>";
  page += "<h3>💧 Humidity: " + String(h, 1) + "%</h3>";
  page += "<div class='gauge'><div class='bar' style='width:" + String(map(h, 0, 100, 0, 100)) + "%;background:#00bcd4;'></div></div>";
  page += "<canvas id='chart' width='350' height='200'></canvas>";
  page += "</div>";

  // JS for bar chart
  page += "<script>";
  page += "const ctx=document.getElementById('chart').getContext('2d');";
  page += "new Chart(ctx,{type:'bar',data:{labels:[1,2,3,4,5,6,7,8,9,10],datasets:[{label:'Temperature (°C)',data:" + tempData + ",backgroundColor:'" + color + "'},{label:'Humidity (%)',data:" + humData + ",backgroundColor:'#00bcd4'}]},options:{scales:{y:{beginAtZero:true}}}});";
  page += "setTimeout(()=>{location.reload();},5000);";
  page += "</script>";

  page += "</body></html>";
  return page;
}

void handleRoot() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (!isnan(temperature) && !isnan(humidity)) {
    tempHistory[indexData] = temperature;
    humHistory[indexData] = humidity;
    indexData++;
    if (indexData >= 10) {
      indexData = 0;
      filled = true;
    }
  }

  server.send(200, "text/html", webpage(temperature, humidity));
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected! IP: " + WiFi.localIP().toString());
  server.on("/", handleRoot);
  server.begin();
  Serial.println("HTTP server started...");
}

void loop() {
  server.handleClient();
}
