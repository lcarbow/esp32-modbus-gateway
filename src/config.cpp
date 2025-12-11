#include "config.h"

Config::Config()
    :_prefs(NULL)
    ,_tcpPort(502)
    ,_tcpTimeout(10000)
    ,_modbusBaudRate(9600)
    ,_modbusConfig(SERIAL_8N1)
    ,_modbusRtsPin(-1)
    ,_serialBaudRate(115200)
    ,_serialConfig(SERIAL_8N1)
    ,_webPassword("")
    ,_bridgeMode(MODE_TCP_TO_RTU)
    ,_tcpTargetHost("")
    ,_tcpTargetPort(502)
    ,_tcpTargetSlaveId(1)
    ,_useStaticIP(false)
    ,_staticIP("")
    ,_staticGateway("")
    ,_staticSubnet("255.255.255.0")
    ,_staticDNS("")
{}

void Config::begin(Preferences *prefs)
{
    _prefs = prefs;
    _tcpPort = _prefs->getUShort("tcpPort", _tcpPort);
    _tcpTimeout = _prefs->getULong("tcpTimeout", _tcpTimeout);
    _modbusBaudRate = _prefs->getULong("modbusBaudRate", _modbusBaudRate);
    _modbusConfig = _prefs->getULong("modbusConfig", _modbusConfig);
    _modbusRtsPin = _prefs->getChar("modbusRtsPin", _modbusRtsPin);
    _serialBaudRate = _prefs->getULong("serialBaudRate", _serialBaudRate);
    _serialConfig = _prefs->getULong("serialConfig", _serialConfig);
    _webPassword = _prefs->getString("webPassword", _webPassword);
    _bridgeMode = _prefs->getUChar("bridgeMode", _bridgeMode);
    _tcpTargetHost = _prefs->getString("tcpTargetHost", _tcpTargetHost);
    _tcpTargetPort = _prefs->getUShort("tcpTargetPort", _tcpTargetPort);
    _tcpTargetSlaveId = _prefs->getUChar("tcpTargetSlaveId", _tcpTargetSlaveId);
    _useStaticIP = _prefs->getBool("useStaticIP", _useStaticIP);
    _staticIP = _prefs->getString("staticIP", _staticIP);
    _staticGateway = _prefs->getString("staticGateway", _staticGateway);
    _staticSubnet = _prefs->getString("staticSubnet", _staticSubnet);
    _staticDNS = _prefs->getString("staticDNS", _staticDNS);
}

uint16_t Config::getTcpPort(){
    return _tcpPort;
}

void Config::setTcpPort(uint16_t value){
    if (_tcpPort == value) return;
    _tcpPort = value;
    _prefs->putUShort("tcpPort", _tcpPort);
}

uint32_t Config::getTcpTimeout(){
    return _tcpTimeout;
}

void Config::setTcpTimeout(uint32_t value){
    if (_tcpTimeout == value) return;
    _tcpTimeout = value;
    _prefs->putULong("tcpTimeout", _tcpTimeout);
}

uint32_t Config::getModbusConfig(){
    return _modbusConfig;
}

unsigned long Config::getModbusBaudRate(){
    return _modbusBaudRate;
}

void Config::setModbusBaudRate(unsigned long value){
    if (_modbusBaudRate == value) return;
    _modbusBaudRate = value;
    _prefs->putULong("modbusBaudRate", _modbusBaudRate);
}

uint8_t Config::getModbusDataBits(){
    return ((_modbusConfig & 0xc) >> 2) + 5;
}

void Config::setModbusDataBits(uint8_t value){
    auto dataBits = getModbusDataBits();
    value -= 5;
    value = (value << 2) & 0xc;
    if (value == dataBits) return;
    _modbusConfig = (_modbusConfig & 0xfffffff3) | value;
    _prefs->putULong("modbusConfig", _modbusConfig);
}

uint8_t Config::getModbusParity(){
    return _modbusConfig & 0x3;
}

void Config::setModbusParity(uint8_t value){
    auto parity = getModbusParity();
    value = value & 0x3;
    if (parity == value) return;
    _modbusConfig = (_modbusConfig & 0xfffffffc) | value;
    _prefs->putULong("modbusConfig", _modbusConfig);
}

uint8_t Config::getModbusStopBits(){
    return (_modbusConfig & 0x30) >> 4;
}

void Config::setModbusStopBits(uint8_t value){
    auto stopbits = getModbusStopBits();
    value = (value << 4) & 0x30;
    if (stopbits == value) return;
    _modbusConfig = (_modbusConfig & 0xffffffcf) | value;
    _prefs->putULong("modbusConfig", _modbusConfig);
}

int8_t Config::getModbusRtsPin(){
    return _modbusRtsPin;
}

void Config::setModbusRtsPin(int8_t value){
    if (_modbusRtsPin == value) return;
    _modbusRtsPin = value;
    _prefs->putChar("modbusRtsPin", _modbusRtsPin);
}

uint32_t Config::getSerialConfig(){
    return _serialConfig;
}

unsigned long Config::getSerialBaudRate(){
    return _serialBaudRate;
}

void Config::setSerialBaudRate(unsigned long value){
    if (_serialBaudRate == value) return;
    _serialBaudRate = value;
    _prefs->putULong("serialBaudRate", _serialBaudRate);
}

uint8_t Config::getSerialDataBits(){
    return ((_serialConfig & 0xc) >> 2) + 5;
}

void Config::setSerialDataBits(uint8_t value){
    auto dataBits = getSerialDataBits();
    value -= 5;
    value = (value << 2) & 0xc;
    if (value == dataBits) return;
    _serialConfig = (_serialConfig & 0xfffffff3) | value;
    _prefs->putULong("serialConfig", _serialConfig);
}

uint8_t Config::getSerialParity(){
    return _serialConfig & 0x3;
}

void Config::setSerialParity(uint8_t value){
    auto parity = getSerialParity();
    value = value & 0x3;
    if (parity == value) return;
    _serialConfig = (_serialConfig & 0xfffffffc) | value;
    _prefs->putULong("serialConfig", _serialConfig);
}

uint8_t Config::getSerialStopBits(){
    return (_serialConfig & 0x30) >> 4;
}

void Config::setSerialStopBits(uint8_t value){
    auto stopbits = getSerialStopBits();
    value = (value << 4) & 0x30;
    if (stopbits == value) return;
    _serialConfig = (_serialConfig & 0xffffffcf) | value;
    _prefs->putULong("serialConfig", _serialConfig);
}


String Config::getWebPassword(){
    return _webPassword;
}

void Config::setWebPassword(String value){
    auto webpass = getWebPassword();
    if (webpass == value) return;
    _webPassword = value;
    _prefs->putString("webPassword", _webPassword);
}

BridgeMode Config::getBridgeMode(){
    return (BridgeMode)_bridgeMode;
}

void Config::setBridgeMode(BridgeMode value){
    if (_bridgeMode == (uint8_t)value) return;
    _bridgeMode = (uint8_t)value;
    _prefs->putUChar("bridgeMode", _bridgeMode);
}

String Config::getTcpTargetHost(){
    return _tcpTargetHost;
}

void Config::setTcpTargetHost(String value){
    if (_tcpTargetHost == value) return;
    _tcpTargetHost = value;
    _prefs->putString("tcpTargetHost", _tcpTargetHost);
}

uint16_t Config::getTcpTargetPort(){
    return _tcpTargetPort;
}

void Config::setTcpTargetPort(uint16_t value){
    if (_tcpTargetPort == value) return;
    _tcpTargetPort = value;
    _prefs->putUShort("tcpTargetPort", _tcpTargetPort);
}

uint8_t Config::getTcpTargetSlaveId(){
    return _tcpTargetSlaveId;
}

void Config::setTcpTargetSlaveId(uint8_t value){
    if (_tcpTargetSlaveId == value) return;
    _tcpTargetSlaveId = value;
    _prefs->putUChar("tcpTargetSlaveId", _tcpTargetSlaveId);
}

bool Config::getUseStaticIP(){
    return _useStaticIP;
}

void Config::setUseStaticIP(bool value){
    if (_useStaticIP == value) return;
    _useStaticIP = value;
    _prefs->putBool("useStaticIP", _useStaticIP);
}

String Config::getStaticIP(){
    return _staticIP;
}

void Config::setStaticIP(String value){
    if (_staticIP == value) return;
    _staticIP = value;
    _prefs->putString("staticIP", _staticIP);
}

String Config::getStaticGateway(){
    return _staticGateway;
}

void Config::setStaticGateway(String value){
    if (_staticGateway == value) return;
    _staticGateway = value;
    _prefs->putString("staticGateway", _staticGateway);
}

String Config::getStaticSubnet(){
    return _staticSubnet;
}

void Config::setStaticSubnet(String value){
    if (_staticSubnet == value) return;
    _staticSubnet = value;
    _prefs->putString("staticSubnet", _staticSubnet);
}

String Config::getStaticDNS(){
    return _staticDNS;
}

void Config::setStaticDNS(String value){
    if (_staticDNS == value) return;
    _staticDNS = value;
    _prefs->putString("staticDNS", _staticDNS);
}
