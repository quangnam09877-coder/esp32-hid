#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "USB.h"
#include "USBHIDKeyboard.h"

const char* ssid = "Do Anh Bat Duoc Em";
const char* password = "huong_1996";

USBHIDKeyboard Keyboard;
WebServer server(80);

bool modCtrl = false, modAlt = false, modShift = false, modGui = false;

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<style>
  *{box-sizing:border-box;user-select:none}
  body{font-family:sans-serif;background:#121212;color:#fff;margin:0;padding:8px;text-align:center}
  .row{display:flex;justify-content:center;gap:4px;margin-bottom:5px}
  button{flex:1;height:44px;font-size:14px;border-radius:6px;border:none;background:#2c2c2e;color:#fff;padding:0 2px}
  button:active{background:#0a84ff}
  .sys{background:#1c3d5a;font-size:12px;height:38px}
  .nav{background:#3a3a3c;font-weight:bold}
  .ok{background:#0a84ff;font-weight:bold}
  .del{background:#5c2b29}
  .mod{background:#3a3a3c;font-size:13px}
  .mod.on{background:#ff9f0a;color:#000;font-weight:bold}
  .txtbox{display:flex;gap:4px;margin:6px 0}
  input{flex:1;padding:10px;font-size:15px;border-radius:6px;border:none;background:#2c2c2e;color:#fff}
  .send{width:70px;flex:none;background:#30d158;color:#000;font-weight:bold}
</style></head><body>

<div class="row">
  <button class="sys" onclick="k('home')">🏠 Home</button>
  <button class="sys" onclick="k('back')">↩ Back</button>
  <button class="sys" onclick="k('recents')">⧉ Đa nhiệm</button>
  <button class="sys" onclick="k('notif')">🔔 Thông báo</button>
</div>
<div class="row">
  <button class="sys" onclick="k('set')">⚙️ Cài đặt</button>
  <button class="sys" onclick="k('voldown')">🔉 Giảm âm</button>
  <button class="sys" onclick="k('volup')">🔊 Tăng âm</button>
  <button class="sys" onclick="k('lock')">🔒 Khóa</button>
</div>

<div class="txtbox">
  <input id="txt" placeholder="Gõ cả câu hoặc mật khẩu vào đây..." autocomplete="off">
  <button class="send" onclick="sendTxt()">Gửi</button>
</div>

<div class="row">
  <button class="nav" onclick="k('esc')">ESC</button>
  <button class="nav" onclick="k('up')">▲</button>
  <button class="nav" onclick="k('tab')">Tab</button>
  <button class="del" onclick="k('bsp')">⌫ Xóa</button>
</div>
<div class="row">
  <button class="nav" onclick="k('left')">◀</button>
  <button class="ok" onclick="k('enter')">OK / Enter</button>
  <button class="nav" onclick="k('right')">▶</button>
  <button class="del" onclick="k('del')">Del</button>
</div>
<div class="row">
  <button class="nav" onclick="k('stab')">⇧Tab</button>
  <button class="nav" onclick="k('down')">▼</button>
  <button class="nav" onclick="k('space')">Space</button>
  <button class="nav" onclick="k('enter')">↵</button>
</div>

<div class="row">
  <button id="m_ctrl" class="mod" onclick="tog('ctrl')">Ctrl</button>
  <button id="m_alt" class="mod" onclick="tog('alt')">Alt</button>
  <button id="m_shift" class="mod" onclick="tog('shift')">Shift</button>
  <button id="m_gui" class="mod" onclick="tog('gui')">Win</button>
</div>

<div id="kb"></div>

<script>
const rows = [
  ['1','2','3','4','5','6','7','8','9','0'],
  ['q','w','e','r','t','y','u','i','o','p'],
  ['a','s','d','f','g','h','j','k','l','-'],
  ['z','x','c','v','b','n','m',',','.','/','|']
];
const kb = document.getElementById('kb');
rows.forEach(r => {
  let d = document.createElement('div'); d.className = 'row';
  r.forEach(ch => {
    let b = document.createElement('button'); b.textContent = ch;
    b.onclick = () => c(ch);
    d.appendChild(b);
  });
  kb.appendChild(d);
});

function clearMods(){
  ['ctrl','alt','shift','gui'].forEach(m => document.getElementById('m_'+m).classList.remove('on'));
}
function tog(m){
  fetch('/m?k='+m).then(r=>r.text()).then(st=>{
    document.getElementById('m_'+m).classList.toggle('on', st==='1');
  });
}
function k(cmd){ fetch('/k?c='+cmd); clearMods(); }
function c(ch){ fetch('/c?v='+encodeURIComponent(ch)); clearMods(); }
function sendTxt(){
  let i = document.getElementById('txt');
  if(!i.value) return;
  fetch('/t?s='+encodeURIComponent(i.value));
  i.value='';
}
</script>
</body></html>
)rawliteral";

void applyMods() {
  if (modCtrl) Keyboard.press(KEY_LEFT_CTRL);
  if (modAlt) Keyboard.press(KEY_LEFT_ALT);
  if (modShift) Keyboard.press(KEY_LEFT_SHIFT);
  if (modGui) Keyboard.press(KEY_LEFT_GUI);
}

void resetMods() {
  Keyboard.releaseAll();
  modCtrl = modAlt = modShift = modGui = false;
}

void setup() {
  USB.begin();
  Keyboard.begin();
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) delay(300);

  MDNS.begin("banphim");

  server.on("/", []() { server.send_P(200, "text/html", index_html); });

  server.on("/m", []() {
    String k = server.arg("k");
    bool state = false;
    if (k == "ctrl") { modCtrl = !modCtrl; state = modCtrl; }
    else if (k == "alt") { modAlt = !modAlt; state = modAlt; }
    else if (k == "shift") { modShift = !modShift; state = modShift; }
    else if (k == "gui") { modGui = !modGui; state = modGui; }
    server.send(200, "text/plain", state ? "1" : "0");
  });

  server.on("/c", []() {
    String v = server.arg("v");
    if (v.length() > 0) {
      applyMods();
      Keyboard.write(v[0]);
      delay(30);
      resetMods();
    }
    server.send(200, "text/plain", "OK");
  });

  server.on("/k", []() {
    String c = server.arg("c");
    applyMods();
    if (c == "up") Keyboard.write(KEY_UP_ARROW);
    else if (c == "down") Keyboard.write(KEY_DOWN_ARROW);
    else if (c == "left") Keyboard.write(KEY_LEFT_ARROW);
    else if (c == "right") Keyboard.write(KEY_RIGHT_ARROW);
    else if (c == "enter") Keyboard.write(KEY_RETURN);
    else if (c == "esc" || c == "back") Keyboard.write(KEY_ESC);
    else if (c == "tab") Keyboard.write(KEY_TAB);
    else if (c == "stab") { Keyboard.press(KEY_LEFT_SHIFT); Keyboard.write(KEY_TAB); }
    else if (c == "space") Keyboard.write(' ');
    else if (c == "bsp") Keyboard.write(KEY_BACKSPACE);
    else if (c == "del") Keyboard.write(KEY_DELETE);
    else if (c == "home") { Keyboard.press(KEY_LEFT_GUI); Keyboard.write(KEY_RETURN); }
    else if (c == "recents") { Keyboard.press(KEY_LEFT_ALT); Keyboard.write(KEY_TAB); }
    else if (c == "notif") { Keyboard.press(KEY_LEFT_GUI); Keyboard.write('n'); }
    else if (c == "lock") { Keyboard.press(KEY_LEFT_GUI); Keyboard.write('l'); }
    else if (c == "set") {
      Keyboard.press(KEY_LEFT_GUI); Keyboard.write('n'); delay(600); Keyboard.releaseAll();
      Keyboard.write(KEY_TAB); delay(150); Keyboard.write(KEY_TAB); delay(150); Keyboard.write(KEY_RETURN);
    }
    else if (c == "volup") Keyboard.write(KEY_PAGE_UP);
    else if (c == "voldown") Keyboard.write(KEY_PAGE_DOWN);
    delay(30);
    resetMods();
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
