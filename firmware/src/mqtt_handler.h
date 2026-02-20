#ifndef MQTT_HANDLER_H
#define MQTT_HANDLER_H

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include "config.h"

// Callback type for incoming commands
typedef void (*CommandCallback)(const char* topic, const char* payload);

class MQTTHandler {
private:
    PubSubClient* _client;
    WiFiClient _wifiClient;
    unsigned long _lastReconnect = 0;
    unsigned long _lastPublish = 0;
    CommandCallback _cmdCallback = nullptr;
    bool _connected = false;

    static MQTTHandler* _instance;

    static void staticCallback(char* topic, byte* payload, unsigned int length) {
        if (_instance && _instance->_cmdCallback) {
            char msg[256];
            int len = min((unsigned int)255, length);
            memcpy(msg, payload, len);
            msg[len] = '\0';
            _instance->_cmdCallback(topic, msg);
        }
    }

public:
    void begin(CommandCallback cb) {
        _instance = this;
        _cmdCallback = cb;
        _client = new PubSubClient(_wifiClient);
        _client->setServer(MQTT_BROKER, MQTT_PORT);
        _client->setCallback(staticCallback);
        _client->setBufferSize(512);
    }

    bool isConnected() { return _client && _client->connected(); }

    void update() {
        if (!_client) return;

        if (!_client->connected()) {
            unsigned long now = millis();
            if (now - _lastReconnect > 5000) {
                _lastReconnect = now;
                reconnect();
            }
        } else {
            _client->loop();
        }
    }

    void publish(const char* topic, const char* payload, bool retained = false) {
        if (_client && _client->connected()) {
            _client->publish(topic, payload, retained);
        }
    }

    void publishStatus(const char* mode, const char* pomoState,
                       uint16_t remainSec, uint8_t sessions,
                       uint32_t focusSec, const char* task, uint8_t streak) {
        unsigned long now = millis();
        if (now - _lastPublish < MQTT_PUBLISH_MS) return;
        _lastPublish = now;

        char buf[256];
        snprintf(buf, sizeof(buf),
            "{\"mode\":\"%s\",\"pomo\":\"%s\",\"remain\":%u,"
            "\"sessions\":%u,\"focus\":%lu,\"task\":\"%s\",\"streak\":%u}",
            mode, pomoState, remainSec, sessions,
            (unsigned long)focusSec, task, streak);
        publish(TOPIC_STATUS, buf);
    }

    void publishPomoEvent(const char* event) {
        char buf[64];
        snprintf(buf, sizeof(buf), "{\"event\":\"%s\"}", event);
        publish(TOPIC_POMO, buf);
    }

    void publishTaskComplete(const char* taskName) {
        char buf[200];
        snprintf(buf, sizeof(buf), "{\"completed\":\"%s\"}", taskName);
        publish(TOPIC_TASK, buf);
    }

private:
    void reconnect() {
        Serial.print("MQTT connecting...");
        String clientId = String(MQTT_CLIENT_ID) + "_" + String(random(0xffff), HEX);

        if (_client->connect(clientId.c_str())) {
            Serial.println(" connected!");
            _connected = true;
            _client->subscribe(TOPIC_COMMAND);
            // Announce online
            publish(TOPIC_STATUS, "{\"online\":true}");
        } else {
            Serial.print(" failed, rc=");
            Serial.println(_client->state());
        }
    }
};

MQTTHandler* MQTTHandler::_instance = nullptr;

#endif
