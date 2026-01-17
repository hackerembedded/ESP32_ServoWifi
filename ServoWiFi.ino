#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include "image_data.h"
// ----------------------
// 1. WiFi & Server Setup
// ----------------------
// IMPORTANT: Update with your network credentials
const char* ssid = "Montanari";
const char* password = "7815658654";

WebServer server(80);

// ----------------------
// 2. Servo Motor Setup
// ----------------------
#define SERVO_PIN 13 // GPIO pin connected to the SG90 signal wire (e.g., GPIO 13)
Servo servoMotor;
int currentAngle = 90; // Initial angle (center position)
// Handler for serving the raw PNG image data
void handleImage() {
  // Set the Content-Type header to tell the browser it's a PNG image
  server.sendHeader("Content-Encoding", "identity"); // Prevent compression issues
  
  // Send the raw binary data
  server.send_P(200, "image/png", (const char*)logo_hacker_png, logo_hacker_png_len);
}
// ----------------------
// 3. HTML Content Function
// ----------------------
// This function generates the HTML with embedded styles and JavaScript for AJAX control.
String getHtmlPage() {
  
  String html = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>SG90 Servo Angle Positioner (HTTP/AJAX)</title>
  <style>
    /* Custom Color Scheme */
    :root {
      --bg-dark: #2b2b2b;
      --text-light: #ffffff;
      --accent-green: #00f5a0;
      --button-blue: #007bff;
    }
    body {
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
      text-align: center;
      background-color: var(--bg-dark); /* #2b2b2b */
      color: var(--text-light); /* #ffffff */
      padding: 20px;
    }
    .container {
      max-width: 450px;
      margin: 0 auto;
      padding: 30px;
      border-radius: 10px;
      background-color: #3c3c3c; /* Slightly lighter inner background */
      box-shadow: 0 4px 12px rgba(0, 0, 0, 0.5);
    }
    h1 {
      color: var(--accent-green); /* #00f5a0 */
      margin-top: 0;
    }
    .logo img {
      width: 100px; 
      height: auto;
      margin-bottom: 20px;
      border-radius: 50%;
    }
    /* Slider Styling */
    .slider-container {
      margin: 20px 0;
      padding: 15px;
      border: 1px solid var(--accent-green);
      border-radius: 8px;
    }
    .slider {
      -webkit-appearance: none;
      width: 100%;
      height: 15px;
      border-radius: 5px;  
      background: #555;
      outline: none;
      opacity: 0.8;
      transition: opacity .2s;
    }
    .slider::-webkit-slider-thumb {
      -webkit-appearance: none;
      appearance: none;
      width: 25px;
      height: 25px;
      border-radius: 50%; 
      background: var(--accent-green);
      cursor: pointer;
    }
    .current-angle {
      font-size: 1.5em;
      margin-top: 15px;
      color: var(--accent-green);
      font-weight: bold;
    }
    .status-msg {
      margin-top: 10px;
      height: 20px;
      color: var(--text-light);
    }
  </style>
</head>
<body>
 <div class="container">
   <div class="logo">
     <img src="/logo.png" alt="Hacker Embedded Logo">
   </div>
        <h1>SG90 Servo Angle Positioner</h1>
        <p>Control the angle from 0 to 180 using HTTP/AJAX.</p>
        
        <div class="slider-container">
            <label for="servoSlider">Angle: <span id="displayAngle">90</span> </label>
            <input type="range" min="0" max="180" value="90" class="slider" id="servoSlider" onchange="sendAngle(this.value)">
        </div>

        <div id="statusMessage" class="status-msg"></div>
    </div>
    
    <script>
      var slider = document.getElementById("servoSlider");
      var displayAngle = document.getElementById("displayAngle");
      var statusMessage = document.getElementById("statusMessage");
      var lastSentAngle = slider.value;

      // Update the display immediately when the slider is moved
      slider.oninput = function() {
        displayAngle.innerHTML = this.value;
      }
      
      // Function to send the angle via AJAX
      function sendAngle(angle) {
        // Prevent sending request if the angle hasn't changed significantly (optional debounce)
        if (Math.abs(angle - lastSentAngle) < 1) return;
        lastSentAngle = angle;
        
        statusMessage.innerHTML = "Sending...";
        
        var xhr = new XMLHttpRequest();
        var url = "/setAngle?angle=" + angle;
        
        xhr.open("GET", url, true);
        xhr.send();

        xhr.onreadystatechange = function() {
          if (xhr.readyState == 4) {
            if (xhr.status == 200) {
              statusMessage.innerHTML = "Success! Angle set to " + angle;
              // Update the current angle display 
              pollAngle(); 
            } else {
              statusMessage.innerHTML = "Error: " + xhr.responseText;
            }
          }
        }
      }

      // Function to get the current angle from the server
      function pollAngle() {
          fetch("/getAngle")
              .then(response => response.text())
              .then(angle => {
                  displayAngle.innerHTML = angle;
                  slider.value = angle;
              })
              .catch(error => {
                  console.error('Error fetching angle:', error);
                  statusMessage.innerHTML = "Error fetching status.";
              });
      }

      // Poll the server periodically to keep the displayed angle in sync
      setInterval(pollAngle, 2000); // Poll every 2 seconds

      // Initial call to set the display to the current angle
      window.onload = pollAngle;
    </script>
</body>
</html>
)rawliteral";
  return html;
}

// ----------------------
// 4. Server Endpoint Handlers
// ----------------------

// Handler for the root page (serves the HTML)
void handleRoot() {
  server.send(200, "text/html", getHtmlPage());
}

// Handler for setting the servo angle via HTTP GET parameter
void handleSetAngle() {
  if (server.hasArg("angle")) {
    String angleStr = server.arg("angle");
    int angle = angleStr.toInt();
    
    // Validate angle range for SG90
    if (angle >= 0 && angle <= 180) {
      servoMotor.write(angle);
      currentAngle = angle;
      server.send(200, "text/plain", "Angle set successfully.");
      Serial.printf("Set servo to %d degrees\n", angle);
    } else {
      server.send(400, "text/plain", "ERROR: Angle must be between 0 and 180.");
    }
  } else {
    server.send(400, "text/plain", "ERROR: Missing 'angle' parameter.");
  }
}

// Handler to return the current angle
void handleGetAngle() {
  server.send(200, "text/plain", String(currentAngle));
}

// ----------------------
// 5. Setup and Loop
// ----------------------

void setup() {
  Serial.begin(115200);

  // 1. Servo Motor Initialization
  servoMotor.setPeriodHertz(50);      // Standard 50Hz for most servos
  // Attach the servo object to the pin
  servoMotor.attach(SERVO_PIN, 500, 2400); 
  servoMotor.write(currentAngle);     // Move to initial position (90°)

  // 2. WiFi Connection
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected.");
  Serial.print("Web Server IP: ");
  Serial.println(WiFi.localIP());

  // 3. Setup Web Server Handlers
  server.on("/", handleRoot);
  server.on("/setAngle", handleSetAngle);
  server.on("/getAngle", handleGetAngle);
    // Route for the image request
  server.on("/logo.png", HTTP_GET, handleImage); 
  server.begin();
}

void loop() {
  // Handle web client requests
  server.handleClient();
}