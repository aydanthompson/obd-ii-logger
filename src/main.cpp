#include "ble_manager.h"
#include "system_state.h"
#include <Arduino.h>

obd::BLEManager ble_manager;

obd::SystemState current_system_state = obd::SystemState::BOOT;

void setup()
{
    Serial.begin(115200);
    Serial.println("--- OBD-II Logger ---");

    ble_manager.init();

    current_system_state = obd::SystemState::BLE_SCANNING;
}

void loop()
{
    switch (current_system_state)
    {
    case obd::SystemState::BOOT:
        current_system_state = obd::SystemState::BLE_SCANNING;
        break;

    case obd::SystemState::BLE_SCANNING:
        ble_manager.scan();

        if (ble_manager.get_state() == obd::BLEState::FOUND_DEVICE)
        {
            Serial.println("System: Device found!");
            current_system_state = obd::SystemState::BLE_CONNECTING;
        }
        else
        {
            Serial.println("System: Scan finished with no devices. Retrying...");
        }
        break;

    case obd::SystemState::BLE_CONNECTING:
        if (ble_manager.connect())
        {
            Serial.println("System: Connected successfully.");
            current_system_state = obd::SystemState::ELM_INITIALISING;
        }
        else
        {
            Serial.println("System: Connection failed.");
            current_system_state = obd::SystemState::BLE_SCANNING;
        }
        break;

    case obd::SystemState::ELM_INITIALISING:
        // TODO: ...
        Serial.println("System: Skipping ELM initialisation...");
        current_system_state = obd::SystemState::DATA_LOGGING;
        break;

    case obd::SystemState::DATA_LOGGING:
        if (!ble_manager.is_connected())
        {
            Serial.println("System: Connection lost.");
            current_system_state = obd::SystemState::BLE_SCANNING;
            break;
        }

        ble_manager.send_command("010C\r");

        delay(1000);
        break;

    case obd::SystemState::ERROR:
        Serial.println("System: Critical error.");
        delay(5000);
        break;
    }
}
