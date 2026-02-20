#ifndef BLE_HANDLER_H
#define BLE_HANDLER_H

#include <NimBLEDevice.h>

// Custom UUIDs for Rabbit service (must be valid hex UUIDs)
#define SERVICE_UUID        "0000ab10-1234-5678-abcd-0123456789ab"
#define STATUS_CHAR_UUID    "0000ab11-1234-5678-abcd-0123456789ab"
#define COMMAND_CHAR_UUID   "0000ab12-1234-5678-abcd-0123456789ab"

class BLEHandler {
public:
    typedef void (*CommandCallback)(const char* cmd);

private:
    NimBLEServer* _server = nullptr;
    NimBLECharacteristic* _statusChar = nullptr;
    NimBLECharacteristic* _commandChar = nullptr;
    CommandCallback _onCommand = nullptr;
    bool _clientConnected = false;
    unsigned long _lastPublish = 0;
    static const unsigned long PUBLISH_INTERVAL = 1000; // 1 second

    // Server callbacks
    class ServerCB : public NimBLEServerCallbacks {
        BLEHandler* _parent;
    public:
        ServerCB(BLEHandler* parent) : _parent(parent) {}
        void onConnect(NimBLEServer* server) override {
            _parent->_clientConnected = true;
            Serial.println("BLE: Client connected!");
        }
        void onDisconnect(NimBLEServer* server) override {
            _parent->_clientConnected = false;
            Serial.println("BLE: Client disconnected");
            // Restart advertising
            NimBLEDevice::startAdvertising();
        }
    };

    // Command characteristic callback
    class CommandCB : public NimBLECharacteristicCallbacks {
        BLEHandler* _parent;
    public:
        CommandCB(BLEHandler* parent) : _parent(parent) {}
        void onWrite(NimBLECharacteristic* pChar) override {
            std::string val = pChar->getValue();
            if (val.length() > 0 && _parent->_onCommand) {
                Serial.printf("BLE cmd: %s\n", val.c_str());
                _parent->_onCommand(val.c_str());
            }
        }
    };

public:
    void begin(CommandCallback cb) {
        _onCommand = cb;

        // Init BLE
        NimBLEDevice::init("Rabbit");
        NimBLEDevice::setPower(ESP_PWR_LVL_P9);  // Max power

        // Create server
        _server = NimBLEDevice::createServer();
        _server->setCallbacks(new ServerCB(this));

        // Create service
        NimBLEService* service = _server->createService(SERVICE_UUID);

        // Status characteristic (read + notify)
        _statusChar = service->createCharacteristic(
            STATUS_CHAR_UUID,
            NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY
        );
        _statusChar->setValue("{}");

        // Command characteristic (write)
        _commandChar = service->createCharacteristic(
            COMMAND_CHAR_UUID,
            NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
        );
        _commandChar->setCallbacks(new CommandCB(this));

        // Start service
        service->start();

        // Start advertising
        NimBLEAdvertising* adv = NimBLEDevice::getAdvertising();
        adv->addServiceUUID(SERVICE_UUID);
        adv->setScanResponse(true);
        adv->setName("Rabbit");
        adv->start();

        Serial.println("BLE: Advertising as 'Rabbit'");
    }

    bool isConnected() { return _clientConnected; }

    void sendStatus(const char* mode, const char* pomoState,
                    uint16_t remain, uint8_t sessions,
                    uint32_t focusSec, const char* task,
                    uint8_t streak, uint8_t tasksDone) {
        if (!_clientConnected) return;

        unsigned long now = millis();
        if (now - _lastPublish < PUBLISH_INTERVAL) return;
        _lastPublish = now;

        char buf[200];
        snprintf(buf, sizeof(buf),
            "{\"m\":\"%s\",\"p\":\"%s\",\"r\":%u,"
            "\"s\":%u,\"f\":%lu,\"t\":\"%s\","
            "\"k\":%u,\"d\":%u}",
            mode, pomoState, remain,
            sessions, (unsigned long)focusSec, task,
            streak, tasksDone);

        _statusChar->setValue((uint8_t*)buf, strlen(buf));
        _statusChar->notify();
    }

    void sendEvent(const char* event) {
        if (!_clientConnected) return;
        char buf[64];
        snprintf(buf, sizeof(buf), "{\"event\":\"%s\"}", event);
        _statusChar->setValue((uint8_t*)buf, strlen(buf));
        _statusChar->notify();
    }
};

#endif
