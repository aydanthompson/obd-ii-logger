#pragma once

#include "system_state.h"
#include <Arduino.h>
#include <BLEDevice.h>

namespace obd
{
class BLEManager
{
public:
    BLEManager();

    void init();
    void scan();
    bool connect();
    void send_command(const std::string& cmd);

    BLEState get_state() const { return state_; }
    bool is_connected() const { return state_ == BLEState::CONNECTED_READY; };

private:
    BLEState state_ = BLEState::DISCONNECTED;

    BLEClient* client_ = nullptr;
    BLEAdvertisedDevice* target_device = nullptr;
    BLERemoteCharacteristic* rx_characteristic_ = nullptr;
    BLERemoteCharacteristic* tx_characteristic_ = nullptr;

    bool init_services();

    static void notify_callback(
        BLERemoteCharacteristic* p_char, uint8_t* p_data, size_t length, bool is_notify
    );
};
}
