#pragma once

#include <Arduino.h>

namespace config
{
constexpr const char* SERVICE_UUID = "FFF0";
constexpr const char* CHAR_NOTIFY = "FFF1";
constexpr const char* CHAR_WRITE = "FFF2";

constexpr int SCAN_TIME_SEC = 5;
}

namespace obd
{
enum class SystemState
{
    BOOT,
    BLE_SCANNING,
    BLE_CONNECTING,
    ELM_INITIALISING,
    DATA_LOGGING,
    ERROR,
};

enum class BLEState
{
    DISCONNECTED,
    SCANNING,
    FOUND_DEVICE,
    CONNECTING,
    CONNECTED_WAITING,
    CONNECTED_READY,
    CONNECTION_LOST,
};

struct VehicleData
{
    int rpm = 0;
    int speed_kph = 0;
    float coolant_temp = 0.0f;

    // Same type as Arduino's millis().
    unsigned long last_update_time = 0;
};
}
