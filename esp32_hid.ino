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
  button{width:30%;height:52px;margin:4px;font-size:15px;border-radius:8px;border:none;background:#2b2b2b;color:#fff}
  button:active{background:#0a84ff}
  .macro1{width:94%;height:52px;background:#007aff;font-size:16px;font-weight:bold;margin-bottom:6px}
  .macro2{width:94%;height:56px;background:#ff9500;color:#000;font-size:16px;font-weight:bold;margin-bottom:8px}
  .voice{width:94%;height:48px;background:#d93025;font-size:15px;font-weight:bold;margin-bottom:8px}
  input{width:66%;padding:12px;font-size:15px;border-radius:8px;border:none;margin-top:8px}
  .send{width:26%;background:#0a84ff;height:44px}
  .assist{background:#34a853}
</style></head><body>
  <h3>ESP32-S3 Auto ADB</h3>
  <button class="macro1" onclick="k('dev')">⚡ 1. Kích hoạt Nhà phát triển</button>
  <button class="macro2" onclick="k('adb')">⚡ 2. Bật Gỡ lỗi USB (Chờ 15s)</button>
  <button class="voice" onclick="k('set')">⚙️ Mở Cài đặt (Qua Thanh thông báo)</button>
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
  <script>
    function k(c){fetch('/k?c='+c);}
    function t(p){
      let i = document.getElementById('txt');
      if(!i.value) return;
      fetch(p+'?s='+encodeURIComponent(i.value));
      i.value='';
    }
  </script>
</body></html>
)rawliteral";

// Mở thẳng Cài đặt bằng thanh thông báo (không phụ thuộc mạng hay Assistant)
void openSettings() {
  // 1. Thoát về màn hình chính
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press(KEY_RETURN);
  delay(80);
  Keyboard.releaseAll();
  delay(600);

  // 2. Kéo thanh thông báo xuống (Win + N)
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('n');
  delay(80);
  Keyboard.releaseAll();
  delay(700);

  // 3. Nhấn Tab để nhảy tới nút Cài đặt (bánh răng) rồi Enter
  Keyboard.write(KEY_TAB);
  delay(150);
  Keyboard.write(KEY_TAB);
  delay(150);
  Keyboard.write(KEY_RETURN);
  delay(1500);
}

// Macro 1: Kích hoạt Tùy chọn nhà phát triển
void macroEnableDev() {
  openSettings();
  Keyboard.write(KEY_DOWN_ARROW);
  delay(200);
  Keyboard.write(KEY_RETURN);
  delay(600);
  Keyboard.print("MIUI");
  delay(800);
  Keyboard.write(KEY_DOWN_ARROW);
  delay(200);
  Keyboard.write(KEY_RETURN);
  delay(800);
  for (int i = 0; i < 8; i++) {
    Keyboard.write(KEY_RETURN);
    delay(180);
  }
}

// Macro 2: Tìm và bật Gỡ lỗi USB + tự xác nhận cảnh báo 10s của MIUI
void macroEnableADB() {
  openSettings();
  Keyboard.write(KEY_DOWN_ARROW);
  delay(200);
  Keyboard.write(KEY_RETURN);
  delay(600);
  Keyboard.print("usb");
  delay(900);
  Keyboard.write(KEY_DOWN_ARROW);
  delay(200);
  Keyboard.write(KEY_RETURN);
  delay(800);
  Keyboard.write(KEY_RETURN);
  delay(11500);
  Keyboard.write(KEY_RIGHT_ARROW);
  delay(200);
  Keyboard.write(KEY_RIGHT_ARROW);
  delay(200);
  Keyboard.write(KEY_RETURN);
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
    else if (c == "set") openSettings();
    else if (c == "dev") macroEnableDev();
    else if (c == "adb") macroEnableADB();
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
  server.begin();
}

void loop() {
  server.handleClient();
}
