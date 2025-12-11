#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <WiFiManager.h>
#include <ESPAsyncWebServer.h>
#include <Preferences.h>
#include <Logging.h>
#include <ModbusBridgeWiFi.h>
#include <ModbusClientRTU.h>
#include <ModbusServerRTU.h>
#include <ModbusClientTCP.h>
#include "config.h"
#include "pages.h"

AsyncWebServer webServer(80);
Config config;
Preferences prefs;
// TCP-to-RTU direction (original)
ModbusClientRTU *MBclient;
ModbusBridgeWiFi MBbridge;
// RTU-to-TCP direction (new)
ModbusServerRTU *MBserver;
WiFiClient wifiClient;
ModbusClientTCP *MBtcpClient;
WiFiManager wm;

// Response buffer for TCP requests
ModbusMessage tcpResponse;
bool responseReady = false;

// TCP Response handler
void handleTCPResponse(ModbusMessage response, uint32_t token) {
    tcpResponse = response;
    responseReady = true;
}

void setup() {
  debugSerial.begin(115200);
  dbgln();
  
  // Reduce eModbus logging to avoid noise from partial/invalid packets
  MBUlogLvl = LOG_LEVEL_WARNING;
  
  dbgln("[config] load")
  prefs.begin("modbusRtuGw");
  config.begin(&prefs);
#ifdef FIXED_DEBUG_BAUD
  // Use fixed debug baud rate defined in platformio.ini to match monitor_speed
  dbgln("[debug] Using fixed debug baud rate: " + String(FIXED_DEBUG_BAUD));
#else
  // Use dynamic baud rate from config (original behavior)
  debugSerial.end();
  debugSerial.begin(config.getSerialBaudRate(), config.getSerialConfig());
  dbgln("[debug] Using config debug baud rate: " + String(config.getSerialBaudRate()));
#endif
  dbgln("[wifi] start");
  WiFi.mode(WIFI_STA);
  
  // Apply static IP if configured
  if (config.getUseStaticIP()) {
    IPAddress ip, gateway, subnet, dns;
    if (ip.fromString(config.getStaticIP()) && 
        gateway.fromString(config.getStaticGateway()) && 
        subnet.fromString(config.getStaticSubnet())) {
      
      if (config.getStaticDNS().length() > 0 && dns.fromString(config.getStaticDNS())) {
        WiFi.config(ip, gateway, subnet, dns);
      } else {
        WiFi.config(ip, gateway, subnet);
      }
      dbgln("[wifi] Using static IP: " + config.getStaticIP());
    } else {
      dbgln("[wifi] ERROR: Invalid static IP configuration, using DHCP");
    }
  }
  
#if defined(DEFAULT_WIFI_SSID) && defined(DEFAULT_WIFI_PASS)
  // Try to connect to default WiFi credentials first
  dbgln("[wifi] Trying default credentials...");
  WiFi.begin(DEFAULT_WIFI_SSID, DEFAULT_WIFI_PASS);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    dbgln(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    dbgln("[wifi] Connected using default credentials!");
    dbgln("[wifi] IP: " + WiFi.localIP().toString());
  } else {
    dbgln("[wifi] Default credentials failed, starting WiFiManager...");
    wm.setClass("invert");
    auto reboot = false;
    wm.setAPCallback([&reboot](WiFiManager *wifiManager){reboot = true;});
    wm.autoConnect();
    if (reboot){
      ESP.restart();
    }
  }
#else
  // No default credentials, use WiFiManager directly
  wm.setClass("invert");
  auto reboot = false;
  wm.setAPCallback([&reboot](WiFiManager *wifiManager){reboot = true;});
  wm.autoConnect();
  if (reboot){
    ESP.restart();
  }
#endif
  dbgln("[wifi] finished");
  dbgln("[modbus] start");

  MBUlogLvl = LOG_LEVEL_WARNING;
  RTUutils::prepareHardwareSerial(modbusSerial);
#if defined(RX_PIN) && defined(TX_PIN)
  // use rx and tx-pins if defined in platformio.ini
  modbusSerial.begin(config.getModbusBaudRate(), config.getModbusConfig(), RX_PIN, TX_PIN );
  dbgln("[modbus] RTU Serial: RX=" + String(RX_PIN) + " TX=" + String(TX_PIN) + " Baud=" + String(config.getModbusBaudRate()));
#else
  // otherwise use default pins for hardware-serial2
  modbusSerial.begin(config.getModbusBaudRate(), config.getModbusConfig());
  dbgln("[modbus] RTU Serial: Default pins (RX=16, TX=17) Baud=" + String(config.getModbusBaudRate()));
#endif
  dbgln("[modbus] RTU Config: " + String(config.getModbusConfig(), HEX) + " RTS Pin=" + String(config.getModbusRtsPin()));

  // Initialize Modbus based on configured bridge mode
  BridgeMode mode = config.getBridgeMode();
  
  if (mode == MODE_TCP_TO_RTU) {
    // TCP-to-RTU mode: TCP clients can access RTU slave devices
    dbgln("[modbus] Starting TCP-to-RTU bridge mode");
    MBUlogLvl = LOG_LEVEL_DEBUG;  // Enable verbose logging for bridge
    MBclient = new ModbusClientRTU(config.getModbusRtsPin());
    MBclient->setTimeout(1000);
    MBclient->begin(modbusSerial, 1);
    for (uint8_t i = 1; i < 248; i++)
    {
      MBbridge.attachServer(i, i, ANY_FUNCTION_CODE, MBclient);
    }  
    MBbridge.start(config.getTcpPort(), 10, config.getTcpTimeout());
    dbgln("[modbus] TCP-to-RTU bridge active on port " + String(config.getTcpPort()));
    dbgln("[modbus] TCP clients can access RTU slaves (IDs 1-247)");
    dbgln("[modbus] Listening for TCP connections...");
  }
  else if (mode == MODE_RTU_TO_TCP) {
    // RTU-to-TCP mode: RTU master can access TCP Modbus devices
    dbgln("[modbus] Starting RTU-to-TCP bridge mode");
    MBUlogLvl = LOG_LEVEL_DEBUG;  // Enable verbose logging for RTU server
    
    String host = config.getTcpTargetHost();
    uint16_t port = config.getTcpTargetPort();
    uint8_t targetSlaveId = config.getTcpTargetSlaveId();
    
    if (host.length() == 0) {
      dbgln("[modbus] ERROR: No TCP target configured! Please configure via web interface.");
      dbgln("[modbus] Using placeholder - gateway will return errors until configured.");
      host = "192.168.1.1";  // Placeholder
    } else {
      IPAddress targetIP;
      if (targetIP.fromString(host)) {
        dbgln("[modbus] TCP Target: " + host + ":" + String(port) + " (Slave ID: " + String(targetSlaveId) + ")");
      } else {
        dbgln("[modbus] ERROR: Invalid TCP target IP: " + host);
      }
    }
    
    // Parse IP address for ModbusClientTCP constructor
    IPAddress modbusServerIP;
    int parts[4];
    sscanf(host.c_str(), "%d.%d.%d.%d", &parts[0], &parts[1], &parts[2], &parts[3]);
    modbusServerIP = IPAddress(parts[0], parts[1], parts[2], parts[3]);
    
    MBserver = new ModbusServerRTU(config.getTcpTimeout(), config.getModbusRtsPin());
    MBtcpClient = new ModbusClientTCP(wifiClient, modbusServerIP, port);
    MBtcpClient->setTimeout(config.getTcpTimeout());
    MBtcpClient->onResponseHandler(handleTCPResponse);
    MBtcpClient->begin();
    
    // Request handler lambda - captures by reference to use updated config
    auto handleRTURequest = [](ModbusMessage request) -> ModbusMessage {
      uint8_t functionCode = request.getFunctionCode();
      uint16_t address = 0;
      uint16_t count = 0;
      ModbusMessage response;
      
      uint8_t targetSlaveId = config.getTcpTargetSlaveId();
      
      // Extract parameters based on function code
      if (functionCode == READ_HOLD_REGISTER || functionCode == READ_INPUT_REGISTER || 
          functionCode == READ_COIL || functionCode == READ_DISCR_INPUT) {
        request.get(2, address);
        request.get(4, count);
      } else if (functionCode == WRITE_HOLD_REGISTER || functionCode == WRITE_COIL) {
        request.get(2, address);
      } else if (functionCode == WRITE_MULT_REGISTERS || functionCode == WRITE_MULT_COILS) {
        request.get(2, address);
        request.get(4, count);
      }
      
      // Send request to TCP server using eModbus client
      responseReady = false;
      uint32_t token = millis();
      Modbus::Error err = Modbus::Error::SUCCESS;
      
      if (functionCode == READ_HOLD_REGISTER) {
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count);
      } else if (functionCode == READ_INPUT_REGISTER) {
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count);
      } else if (functionCode == READ_COIL) {
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count);
      } else if (functionCode == READ_DISCR_INPUT) {
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count);
      } else if (functionCode == WRITE_HOLD_REGISTER) {
        uint16_t value;
        request.get(4, value);
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, value);
      } else if (functionCode == WRITE_COIL) {
        uint16_t value;
        request.get(4, value);
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, value);
      } else if (functionCode == WRITE_MULT_REGISTERS) {
        uint8_t byteCount;
        request.get(6, byteCount);
        uint16_t* data = new uint16_t[count];
        for (uint16_t i = 0; i < count; i++) {
          request.get(7 + i * 2, data[i]);
        }
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count, count, data);
        delete[] data;
      } else if (functionCode == WRITE_MULT_COILS) {
        uint8_t byteCount;
        request.get(6, byteCount);
        uint8_t* data = new uint8_t[byteCount];
        for (uint8_t i = 0; i < byteCount; i++) {
          request.get(7 + i, data[i]);
        }
        err = MBtcpClient->addRequest(token, targetSlaveId, functionCode, address, count, byteCount, data);
        delete[] data;
      } else {
        response.setError(request.getServerID(), functionCode, ILLEGAL_FUNCTION);
        return response;
      }
      
      if (err != Modbus::Error::SUCCESS) {
        response.setError(request.getServerID(), functionCode, SERVER_DEVICE_FAILURE);
        return response;
      }
      
      // Wait for response (with timeout)
      unsigned long timeout = millis() + config.getTcpTimeout();
      while (!responseReady && millis() < timeout) {
        delay(10);
      }
      
      if (!responseReady) {
        response.setError(request.getServerID(), functionCode, TIMEOUT);
        return response;
      }
      
      // Return the TCP response back to RTU client
      return tcpResponse;
    };
    
    // Register worker for all function codes separately (like working code)
    MBserver->registerWorker(200, READ_HOLD_REGISTER, handleRTURequest);
    MBserver->registerWorker(200, READ_INPUT_REGISTER, handleRTURequest);
    MBserver->registerWorker(200, READ_COIL, handleRTURequest);
    MBserver->registerWorker(200, READ_DISCR_INPUT, handleRTURequest);
    MBserver->registerWorker(200, WRITE_HOLD_REGISTER, handleRTURequest);
    MBserver->registerWorker(200, WRITE_COIL, handleRTURequest);
    MBserver->registerWorker(200, WRITE_MULT_REGISTERS, handleRTURequest);
    MBserver->registerWorker(200, WRITE_MULT_COILS, handleRTURequest);
    
    MBserver->begin(modbusSerial);
    dbgln("[modbus] RTU-to-TCP bridge active on slave ID 200");
    dbgln("[modbus] RTU master can access TCP device at " + host + ":" + String(port));
  }
  
  dbgln("[modbus] finished");
  setupPages(&webServer, MBclient, &MBbridge, &config, &wm);
  webServer.begin();
  dbgln("[setup] finished");
}

void loop() {
  // put your main code here, to run repeatedly:
}