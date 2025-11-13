#include <WiFi.h>
#include <PubSubClient.h>
#include <NimBLEDevice.h>

// ===== WiFi / MQTT Settings =====
const char* WIFI_SSID = "APname";
const char* WIFI_PASS = "password";
const char* MQTT_SERVER = "192.168.1.1";
const int   MQTT_PORT = 1883;
const char* MQTT_TOPIC_CMD = "train/v200/cmd";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// ===== BLE Settings =====
NimBLEClient* pClient = nullptr;
NimBLERemoteCharacteristic* pRemoteCharacteristic = nullptr;
std::string deviceMac = "07:10:2C:56:2D:4F";
uint8_t addrType = BLE_ADDR_PUBLIC;

static NimBLEUUID SERVICE_UUID("0000fff0-0000-1000-8000-00805f9b34fb");
static NimBLEUUID CHARACTERISTIC_UUID("0000fff2-0000-1000-8000-00805f9b34fb");

// ===== Helper function: checksum =====
uint8_t calcChecksum(uint8_t* buf, size_t len) {
  uint16_t sum = 0;
  for (size_t i = 0; i < len; i++) sum += buf[i];
  return sum & 0xFF;
}

// ===== ส่งคำสั่งแบบใหม่ (AB/CD พร้อมกัน) =====
void sendCombinedCommand(uint8_t abMode, uint8_t abSpeed, uint8_t cdMode, uint8_t cdSpeed) {
  if (!pRemoteCharacteristic) return;

  uint8_t packet[11] = {0x5A, 0x6B, 0x02, 0x00, 0x05,
                        abMode, abSpeed, cdMode, cdSpeed,
                        0x01, 0x00};
  packet[10] = calcChecksum(packet, 10);

  Serial.print("[BLE] Sending packet: ");
  for (int i = 0; i < 11; i++) Serial.printf("%02X ", packet[i]);
  Serial.println();

  pRemoteCharacteristic->writeValue(packet, 11, true);
}

// ===== MQTT Callback =====
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  payload[length] = '\0';
  String msg = String((char*)payload);
  Serial.println("[MQTT] Message received:");
  Serial.println(msg);

  int abMode = 0, abSpeed = 0, cdMode = 0, cdSpeed = 0;

  // อ่านค่าแบบง่าย (ไม่ใช้ JSON library)
  if (msg.indexOf("AB_mode") != -1)
    abMode = msg.substring(msg.indexOf("AB_mode") + 9).toInt();
  if (msg.indexOf("AB_speed") != -1)
    abSpeed = msg.substring(msg.indexOf("AB_speed") + 10).toInt();
  if (msg.indexOf("CD_mode") != -1)
    cdMode = msg.substring(msg.indexOf("CD_mode") + 9).toInt();
  if (msg.indexOf("CD_speed") != -1)
    cdSpeed = msg.substring(msg.indexOf("CD_speed") + 10).toInt();

  // ตรวจสอบ mode ให้ถูกต้อง
  int validModes[] = {0, 1, 2, 3, 4, 5, 6, 8, 9, 10};
  bool validAB = false, validCD = false;
  for (int i = 0; i < 9; i++) {
    if (abMode == validModes[i]) validAB = true;
    if (cdMode == validModes[i]) validCD = true;
  }
  if (!validAB) abMode = 0;
  if (!validCD) cdMode = 0;

  // ตรวจสอบ speed
  if (abSpeed < 0 || abSpeed > 255) abSpeed = 0;
  if (cdSpeed < 0 || cdSpeed > 255) cdSpeed = 0;

  // ถ้าทุกค่าเป็น 0 → ส่ง stop packet
  if (abMode == 0 && abSpeed == 0 && cdMode == 0 && cdSpeed == 0) {
    uint8_t stopPacket[11] = {0x5A, 0x6B, 0x02, 0x00, 0x05,
                              0x00, 0x00, 0x00, 0x00,
                              0x01, 0x00};
    stopPacket[10] = calcChecksum(stopPacket, 10);

    Serial.print("[BLE] Sending STOP packet: ");
    for (int i = 0; i < 11; i++) Serial.printf("%02X ", stopPacket[i]);
    Serial.println();

    pRemoteCharacteristic->writeValue(stopPacket, 11, true);
    return;
  }

  sendCombinedCommand(abMode, abSpeed, cdMode, cdSpeed);
}

// ===== WiFi =====
void setupWiFi() {
  Serial.print("Connecting to WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected");
  Serial.print("IP: "); Serial.println(WiFi.localIP());
}

// ===== MQTT Reconnect =====
void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("[MQTT] Connecting...");
    if (mqttClient.connect("esp32_jg_client")) {
      Serial.println("connected!");
      mqttClient.subscribe(MQTT_TOPIC_CMD);
    } else {
      Serial.print("failed rc="); Serial.print(mqttClient.state());
      Serial.println(", retry in 3s");
      delay(3000);
    }
  }
}

// ===== BLE Connect =====
bool connectBLE() {
  Serial.println("[BLE] Init...");
  NimBLEDevice::init("ESP32_JG_Controller");

  NimBLEAddress addr(deviceMac, addrType);
  pClient = NimBLEDevice::createClient();

  Serial.println("[BLE] Connecting...");
  if (!pClient->connect(addr)) {
    Serial.println("[BLE] ❌ Failed to connect");
    return false;
  }

  NimBLERemoteService* svc = pClient->getService(SERVICE_UUID);
  if (!svc) {
    Serial.println("[BLE] ❌ Service not found");
    return false;
  }

  pRemoteCharacteristic = svc->getCharacteristic(CHARACTERISTIC_UUID);
  if (!pRemoteCharacteristic) {
    Serial.println("[BLE] ❌ Characteristic not found");
    return false;
  }

  Serial.println("[BLE] ✅ Connected and ready");

  delay(1000); // รอ 1 วินาที
  // ส่ง Stop Packet ก่อน
  uint8_t stopPacket[11] = {0x5A, 0x6B, 0x02, 0x00, 0x05,
                            0x00, 0x00, 0x00, 0x00,
                            0x01, 0x00};
  stopPacket[10] = calcChecksum(stopPacket, 10);

  Serial.print("[BLE] Sending initial STOP packet: ");
  for (int i = 0; i < 11; i++) Serial.printf("%02X ", stopPacket[i]);
  Serial.println();

  pRemoteCharacteristic->writeValue(stopPacket, 11, true);
  return true;
}

// ===== Setup =====
void setup() {
  Serial.begin(115200);
  setupWiFi();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);

  if (!connectBLE()) {
    Serial.println("[BLE] Retry in 5s...");
    delay(5000);
    ESP.restart();
  }
}

// ===== Loop =====
void loop() {
  if (!mqttClient.connected()) reconnectMQTT();
  mqttClient.loop();

  // BLE reconnect
  if (pClient && !pClient->isConnected()) {
    Serial.println("[BLE] Disconnected. Reconnecting...");
    connectBLE();
  }

  delay(10);
}
