#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "USB.h"
#include "USBHIDKeyboard.h"

const char* ssid = "Do Anh Bat Duoc Em";
const char* password = "huong_1996";

USBHIDKeyboard Keyboard;
WebServer server(80);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<style>
  body{font-family:sans-serif;text-align:center;background:#111;color:#fff;padding:12px}
  button{width:30%;height:54px;margin:4px;font-size:15px;border-radius:8px;border:none;background:#2b2b2b;color:#fff}
  button:active{background:#0a84ff}
  .voice{width:94%;height:56px;background:#d93025;font-size:17px;font-weight:bold;margin-bottom:10px}
  input{width:66%;padding:12px;font-size:15px;border-radius:8px;border:none;margin-top:10px}
  .send{width:26%;background:#0a84ff;height:44px}
  .assist{background:#34a853}
</style></head><body>
  <h3>ESP32-S3 Keyboard & Voice</h3>
  <button class="voice" onclick="k('voice')">🎤 Gọi Voice / Assistant</button>
  <div>
    <button onclick="k('esc')">Back / ESC</button>
    <button onclick="k('up')">▲ Lên</button>
    <button onclick="k('home')">Home</button><br>
    <button onclick="k('left')">◀ Trái</button>
    <button onclick="k('enter')">OK / Enter</button>
    <button onclick="k('right')">▶ Phải</button><br>
    <button onclick="k('tab')">Tab</button>
    <button onclick="k('down')">▼ Xuống</button>
    <button onclick="k('space')">Space</button>
  </div>
  <form onsubmit="t('/t');return false;">
    <input id="txt" placeholder="Gõ chữ bình thường..." autocomplete="off">
    <button class="send" type="submit">Gửi</button>
  </form>
  <form onsubmit="t('/a');return false;">
    <input id="cmd" placeholder="Lệnh Assistant (vd: bat wifi)..." autocomplete="off">
    <button class="send assist" type="submit">Ra lệnh</button>
  </form>
  <script>
    function k(c){fetch('/k?c='+c);}
    function t(p){
      let id = (p=='/t') ? 'txt' : 'cmd';
      let i = document.getElementById(id);
      if(!i.value) return;
      fetch(p+'?s='+encodeURIComponent(i.value));
      i.value='';
    }
  </script>
</body></html>
)rawliteral";

void openAssistant() {
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('a');
  delay(80);
  Keyboard.releaseAll();
}

void setup() {
  USB.begin();
  Keyboard.begin();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  MDNS.begin("banphim");

  server.on("/", []() { server.send_P(200, "text/html", index_html); });
  server.on("/k", []() {
    String c = server.arg("c");
    if (c == "up") Keyboard.write(KEY_UP_ARROW);
    else if (c == "down") Keyboard.write(KEY_DOWN_ARROW);
    else if (c == "left") Keyboard.write(KEY_LEFT_ARROW);
    else if (c == "right") Keyboard.write(KEY_RIGHT_ARROW);
    else if (c == "enter") Keyboard.write(KEY_RETURN);
    else if (c == "esc") Keyboard.write(KEY_ESC);
    else if (c == "tab") Keyboard.write(KEY_TAB);
    else if (c == "space") Keyboard.write(' ');
    else if (c == "voice") openAssistant();
    else if (c == "home") {
      Keyboard.press(KEY_LEFT_GUI);
      Keyboard.press(KEY_RETURN);
      delay(50);
      Keyboard.releaseAll();
    }
    server.send(200, "text/plain", "OK");
  });
  server.on("/t", []() {
    Keyboard.print(server.arg("s"));
    server.send(200, "text/plain", "OK");
  });
  server.on("/a", []() {
    openAssistant();
    delay(1200);
    Keyboard.print(server.arg("s"));
    delay(150);
    Keyboard.write(KEY_RETURN);
    server.send(200, "text/plain", "OK");
  });
  server.begin();
}

void loop() {
  server.handleClient();
}
