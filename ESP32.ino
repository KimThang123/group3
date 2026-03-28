#include <WiFi.h>
#include <WebServer.h>

HardwareSerial mySerial(2);

#define RXD2 16
#define TXD2 17
int totalSlots = 8;


const char* ssid = "LAPTOP-QIAG7EU6 1874";
const char* password = "12345678";

WebServer server(80);

String latestData = "{\"available\":8,\"occupied\":0,\"gate\":\"Closed\",\"occupied_slots\":[]}";

// nhận dữ liệu từ Arduino
void readArduino() {
  if (mySerial.available()) {
    String temp = mySerial.readStringUntil('\n');
    temp.trim();
    if (temp.startsWith("{") && temp.endsWith("}")) { // Kiểm tra sơ bộ định dạng JSON
      latestData = temp;
      Serial.println("Data updated: " + latestData);
    }
  }
}

// API
void handleData() {
  server.send(200, "application/json", latestData);
}

// HTML
String getHTML() {
    String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>IoT Smart Parking System</title>
  <script src="https://cdn.tailwindcss.com"></script>
  <style>
    @import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;500;700&display=swap');
    body { font-family: 'Inter', sans-serif; }
    .glow-green { text-shadow: 0 0 5px #4ade80, 0 0 10px #4ade80; }
    .glow-red { text-shadow: 0 0 5px #f87171, 0 0 10px #f87171; }
    .glow-lime { text-shadow: 0 0 5px #a3e635, 0 0 10px #a3e635; }
    .border-glow-green { box-shadow: 0 0 10px #a3e635, 0 0 20px rgba(163,230,53,0.5); border-color: #a3e635; }
    .border-glow-red { box-shadow: 0 0 10px #f87171, 0 0 20px rgba(248,113,113,0.5); border-color: #f87171; }
    .card-bg { background-color: #161b22; }
    .body-bg { background-color: #0d1117; }
  </style>
</head>
<body class="body-bg text-white min-h-screen flex flex-col items-center justify-center p-4">

  <div class="text-center mb-8">
    <h1 class="text-4xl md:text-5xl font-extrabold text-teal-400 mb-2">IoT Smart Parking System</h1>
    <p class="text-gray-400 text-lg">Real-time parking management with ESP32</p>
  </div>

  <div class="w-full max-w-5xl mb-8">
    <div class="grid grid-cols-1 md:grid-cols-3 gap-4">

      <div class="card-bg border border-gray-700 rounded-3xl p-6 md:p-8 shadow-2xl flex flex-col items-start">
        <div class="flex items-center mb-2">
          <h2 class="text-xl font-semibold text-gray-200">Available Slots</h2>
        </div>
        <p id="available" class="text-5xl md:text-6xl font-bold text-green-400 glow-green">0</p>
        <p class="text-gray-400 text-sm mt-1">out of )rawliteral";
  html += String(totalSlots);
  html += R"rawliteral( total slots</p>
      </div>

      <div class="card-bg border border-gray-700 rounded-3xl p-6 md:p-8 shadow-2xl flex flex-col items-start">
        <div class="flex items-center mb-2">
          <h2 class="text-xl font-semibold text-gray-200">Occupied Slots</h2>
        </div>
        <p id="occupied" class="text-5xl md:text-6xl font-bold text-red-400 glow-red">0</p>
        <p class="text-gray-400 text-sm mt-1">currently parked</p>
      </div>

      <div class="card-bg border border-gray-700 rounded-3xl p-6 md:p-8 shadow-2xl flex flex-col items-start">
        <div class="flex items-center mb-2">
          <h2 class="text-xl font-semibold text-gray-200">Gate Status</h2>
        </div>
        <p id="gate" class="text-4xl md:text-5xl font-bold text-red-400 glow-red transition-colors duration-300">Closed</p>
        <p class="text-gray-400 text-sm mt-1">entry gate status</p>
      </div>

    </div>
  </div>

  <div class="w-full max-w-5xl card-bg border border-gray-700 rounded-3xl p-6 md:p-8 shadow-2xl mb-8 flex flex-col items-start">
    <div class="flex items-center mb-6">
      <h2 class="text-2xl md:text-3xl font-bold text-gray-200">Parking Layout - Real-time Status</h2>
    </div>
    <div id="slots" class="grid grid-cols-2 lg:grid-cols-4 gap-4 md:gap-6 w-full">
    </div>
  </div>

  <script>
    const totalSlots = )rawliteral" + String(totalSlots) + R"rawliteral(;
    async function updateData() {
      try {
        const response = await fetch('/data');
        const data = await response.json();

        document.getElementById("available").innerText = data.available;
        document.getElementById("occupied").innerText = data.occupied;

        const gateElement = document.getElementById("gate");
        gateElement.innerText = data.gate;
        if (data.gate === "Open") {
          gateElement.classList.remove("glow-red","text-red-400");
          gateElement.classList.add("glow-lime","text-lime-400");
        } else {
          gateElement.classList.remove("glow-lime","text-lime-400");
          gateElement.classList.add("glow-red","text-red-400");
        }

        const slotsContainer = document.getElementById("slots");
        let layoutHtml = "";
        for (let i = 1; i <= totalSlots; i++) {
          const isOccupied = data.occupied_slots.includes(i);
          const slotStatus = isOccupied ? "Occupied" : "Available";
          const slotClass = isOccupied ? "bg-red-900 border-glow-red" : "bg-green-900 border-glow-green";
          const statusSubtextClass = isOccupied ? "text-red-200" : "text-green-200";

          layoutHtml += `
            <div class="p-4 rounded-xl border-2 ${slotClass} flex flex-col items-center justify-center text-center slot">
              <div class="text-xl md:text-2xl font-bold text-gray-200">Slot ${i}</div>
              <div class="text-sm md:text-base font-semibold mt-1 ${statusSubtextClass}">${slotStatus}</div>
            </div>`;
        }
        slotsContainer.innerHTML = layoutHtml;
      } catch (e) {
        console.error("Fetch failed", e);
      }
    }
    setInterval(updateData, 2000);
    window.onload = updateData;
  </script>
</body>
</html>
)rawliteral";
  return html;
}

void setup() {
  Serial.begin(115200);
  mySerial.begin(9600, SERIAL_8N1, RXD2, TXD2);
  mySerial.setTimeout(50);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { 
    delay(500);
    Serial.print(".");
    }
   Serial.println("\nConnected! ");
   Serial.println(WiFi.localIP());


  server.on("/", []() {
    server.send(200, "text/html", getHTML());
  });

  server.on("/data", handleData);

  server.begin();
}

void loop() {
  server.handleClient();
  readArduino();
}