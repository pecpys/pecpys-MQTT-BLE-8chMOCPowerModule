# pecpys-MQTT-BLE-8chMOCPowerModule
MQTT to BLE for control 8ch. of MOC Power Module

This code for complire on Arduino IDE Device: ESP32 Dev Module  
it use for control 8ch MOC Power Module that sale in Aliexpress  https://th.aliexpress.com/item/1005008341273146.html?spm=a2g0o.order_list.order_list_main.35.63ea1802HNCZEz&gatewayAdapt=glo2tha 
It use NimBLEDevice version 2.3.6 by h2hero  
and pubsubclient version 2.8 by Nick  
  
in the code you need to modify the following data  

const char* WIFI_SSID = "APname"; //wifi SSID  
const char* WIFI_PASS = "password"; //wifi password  
const char* MQTT_SERVER = "192.168.1.1"; //MQTT broker IP const  
int MQTT_PORT = 1883; //MQTT port  
const char* MQTT_TOPIC_CMD = "train/v200/cmd"; //Subscript topic  
std::string deviceMac = "07:10:2C:56:2D:4F"; //MAC address of power Module  
