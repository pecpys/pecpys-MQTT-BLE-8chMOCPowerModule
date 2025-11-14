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

I write this code by use ChatGPT  

Payload for control Power Module  
"AB_mode": <ab_mode>, "AB_speed": <ab_speed>, "CD_mode": <CD_mode>, "CD_speed": <CD_speed>  
it has 4 parameter for payload that you need to set  
AB_mode and DC_mode is use for control A and B channel of Power module. It use bit (0-1) LSB for control A Ch. and bit (2-3) LSB for control B 
0 = 0b0000 0000 = A stop, B stop  
1 = 0b0000 0001 = A forward, B stop  
2 = 0b0000 0010 = A Backward, B stop  
4 = 0b0000 0100 = A stop, B forward  
8 = 0b0000 1000 = A stop, B backword  
and you can control both A and B in the same time (In this case maybe you use for 2 motor driver for locomotor 
5 = 0b0000 0101 = A forward, B forward
6 = 0b0000 0110 = A backward, B forward  
9 = 0b0000 1001 = A forward, B backward  
10 = 0b0000 1010 = A Backwared, B Backward   

AB_speed and CD_speed  is use for control speed. you can set between 0 - 255 (0x00 - 0xff)

Code will change MQTT payload to be BLE write message to GATT UUID 0000fff2-0000-1000-8000-00805f9b34fb
message is total 11 byte

0x5A,0x6B,0x02,0x00,0x05,<AB_mode>,<AB_speed,<CD_mode>,<CD_speed>,0x01,\<check sum\>  

