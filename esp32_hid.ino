#include <WiFi.h>
#include <WiFiUdp.h>
#include "USB.h"
#include "USBHIDMouse.h"

const char* ssid = "Do Anh Bat Duoc Em";
const char* password = "huong_1996";
const unsigned int localPort = 8888;

// Cài đặt IP cố định cho ESP32-S3 (nếu dùng Hotspot 10.115.91.x thì đổi 3 số đầu cho khớp)
IPAddress local_IP(192, 168, 1, 200);
IPAddress gateway(192, 168, 1, 1);
IPAddress subnet(255, 255, 255, 0);

WiFiUDP udp;
USBHIDAbsoluteMouse Mouse;
char packetBuffer[64];

void setup() {
  USB.begin();
  Mouse.begin();
  
  // Nạp cấu hình IP cố định trước khi kết nối Wi-Fi
  WiFi.config(local_IP, gateway, subnet);
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) delay(500);
  udp.begin(localPort);
}

void loop() {
  int packetSize = udp.parsePacket();
  if (packetSize) {
    int len = udp.read(packetBuffer, 63);
    if (len > 0) packetBuffer[len] = 0;
    int action, x, y;
    if (sscanf(packetBuffer, "%d,%d,%d", &action, &x, &y) == 3) {
      Mouse.move(x, y);
      if (action == 1) Mouse.press(MOUSE_LEFT);
      else Mouse.release(MOUSE_LEFT);
    }
  }
}
