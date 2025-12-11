#ifndef CONFIG_H
    #define CONFIG_H
    #include <Arduino.h>
    #include <Preferences.h>
    #define debugSerial Serial
    #define modbusSerial Serial2
    #define DEBUG

    enum BridgeMode {
        MODE_TCP_TO_RTU = 0,  // TCP clients access RTU devices (default)
        MODE_RTU_TO_TCP = 1   // RTU master accesses TCP devices
    };

    class Config{
        private:
            Preferences *_prefs;
            int16_t _tcpPort;
            uint32_t _tcpTimeout;
            unsigned long _modbusBaudRate;
            uint32_t _modbusConfig;
            int8_t _modbusRtsPin;
            unsigned long _serialBaudRate;
            uint32_t _serialConfig;
            String _webPassword;
            uint8_t _bridgeMode;
            String _tcpTargetHost;
            uint16_t _tcpTargetPort;
            uint8_t _tcpTargetSlaveId;
            bool _useStaticIP;
            String _staticIP;
            String _staticGateway;
            String _staticSubnet;
            String _staticDNS;
        public:
            Config();
            void begin(Preferences *prefs);
            uint16_t getTcpPort();
            void setTcpPort(uint16_t value);
            uint32_t getTcpTimeout();
            void setTcpTimeout(uint32_t value);
            uint32_t getModbusConfig();
            unsigned long getModbusBaudRate();
            void setModbusBaudRate(unsigned long value);
            uint8_t getModbusDataBits();
            void setModbusDataBits(uint8_t value);
            uint8_t getModbusParity();
            void setModbusParity(uint8_t value);
            uint8_t getModbusStopBits();
            void setModbusStopBits(uint8_t value);
            int8_t getModbusRtsPin();
            void setModbusRtsPin(int8_t value);
            uint32_t getSerialConfig();
            unsigned long getSerialBaudRate();
            void setSerialBaudRate(unsigned long value);
            uint8_t getSerialDataBits();
            void setSerialDataBits(uint8_t value);
            uint8_t getSerialParity();
            void setSerialParity(uint8_t value);
            uint8_t getSerialStopBits();
            void setSerialStopBits(uint8_t value);
            String getWebPassword();
            void setWebPassword(String value);
            BridgeMode getBridgeMode();
            void setBridgeMode(BridgeMode value);
            String getTcpTargetHost();
            void setTcpTargetHost(String value);
            uint16_t getTcpTargetPort();
            void setTcpTargetPort(uint16_t value);
            uint8_t getTcpTargetSlaveId();
            void setTcpTargetSlaveId(uint8_t value);
            bool getUseStaticIP();
            void setUseStaticIP(bool value);
            String getStaticIP();
            void setStaticIP(String value);
            String getStaticGateway();
            void setStaticGateway(String value);
            String getStaticSubnet();
            void setStaticSubnet(String value);
            String getStaticDNS();
            void setStaticDNS(String value);
    };
    #ifdef DEBUG
    #define dbg(x...) debugSerial.print(x);
    #define dbgln(x...) debugSerial.println(x);
    #else /* DEBUG */
    #define dbg(x...) ;
    #define dbgln(x...) ;
    #endif /* DEBUG */
#endif /* CONFIG_H */