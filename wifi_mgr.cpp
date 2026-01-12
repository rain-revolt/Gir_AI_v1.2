#include "wifi_mgr.h"
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

Preferences prefs;
WebServer server(80);

String saved_ssid;
String saved_pass;
String saved_api;
String saved_name;

/* ---------- HTML PAGE ---------- */
const char* config_html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<title>Irken OS</title>
<style>
body {
  background:black;
  color:#00ff00;
  font-family: monospace;
  display:flex;
  justify-content:center;
  align-items:center;
  height:100vh;
}
.box {
  border:2px solid white;
  padding:20px;
  width:300px;
  text-align:center;
}
input {
  width:100%;
  margin:6px 0;
  background:black;
  color:#00ff00;
  border:1px solid #00ff00;
  padding:6px;
}
button {
  background:#00ff00;
  color:black;
  border:none;
  padding:8px;
  width:100%;
  cursor:pointer;
}
h2 { margin-bottom:5px; }
small { color:white; }
</style>
</head>
<body>
<div class="box">
<h2>Irken OS</h2>
<small>GIR Configuration Interface</small>
<form action="/save" method="POST">
<input name="ssid" placeholder="WiFi SSID">
<input name="pass" placeholder="WiFi Password" type="password">
<input name="api" placeholder="AI API Endpoint">
<input name="name" placeholder="Your Name">
<button type="submit">SAVE & REBOOT</button>
</form>
</div>
</body>
</html>
)rawliteral";

/* ---------- HANDLERS ---------- */

void handle_root() {
  server.send(200, "text/html", config_html);
}

void handle_save() {
  prefs.begin("gir", false);
  prefs.putString("ssid", server.arg("ssid"));
  prefs.putString("pass", server.arg("pass"));
  prefs.putString("api",  server.arg("api"));
  prefs.putString("name", server.arg("name"));
  prefs.end();

  server.send(200, "text/html",
    "<h2 style='color:lime;background:black;'>Saved. Rebooting...</h2>");
  delay(1500);
  ESP.restart();
}

/* ---------- WIFI ---------- */

void wifi_begin() {
  prefs.begin("gir", true);
  saved_ssid = prefs.getString("ssid", "");
  saved_pass = prefs.getString("pass", "");
  saved_api  = prefs.getString("api", "");
  saved_name = prefs.getString("name", "");
  prefs.end();

  if (saved_ssid.length() == 0) {
    Serial.println("🌐 No WiFi saved — starting Irken OS AP");

    WiFi.mode(WIFI_AP);
    WiFi.softAP("Irken-OS");

    server.on("/", handle_root);
    server.on("/save", HTTP_POST, handle_save);
    server.begin();

    Serial.println("📡 AP READY: Irken-OS @ 192.168.4.1");
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(saved_ssid.c_str(), saved_pass.c_str());
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n✅ WiFi connected!");
  Serial.println(WiFi.localIP());
}

void wifi_loop() {
  server.handleClient();
}

/* ---------- GETTERS ---------- */

String wifi_get_username() {
  return saved_name;
}

String wifi_get_api() {
  return saved_api;
}
