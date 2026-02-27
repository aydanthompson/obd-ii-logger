#include "ble_manager.h"
#include <Arduino.h>

namespace obd
{
/**
 * @brief Handles finding new devices during a scan.
 */
class ScanCallback : public BLEAdvertisedDeviceCallbacks
{
    BLEManager* manager_ = nullptr;

public:
    ScanCallback(BLEManager* mgr) : manager_(mgr) { }

    void onResult(BLEAdvertisedDevice advertisedDevice) override
    {
        Serial.printf("BLE: Found: %s \n", advertisedDevice.toString().c_str());

        if (advertisedDevice.haveServiceUUID()
            && advertisedDevice.isAdvertisingService(BLEUUID("FFF0")))
        {
            Serial.println("BLE: Found target device!");

            advertisedDevice.getScan()->stop();
        }
    }
};

/**
 * @brief Handles connection/disconnection events.
 */
class ClientCallback : public BLEClientCallbacks
{
    BLEManager* manager_;

public:
    ClientCallback(BLEManager* mgr) : manager_(mgr) { }

    void onConnect(BLEClient* pclient) override { Serial.println("BLE: Connected!"); }

    void onDisconnect(BLEClient* pclient) override { Serial.println("BLE: Disconnected."); }
};

BLEManager::BLEManager() { state_ = BLEState::DISCONNECTED; }

void BLEManager::init()
{
    BLEDevice::init("ESP32_OBD_II_Logger");

    client_ = BLEDevice::createClient();
    client_->setClientCallbacks(new ClientCallback(this));

    Serial.println("BLE: Initialised.");
}

void BLEManager::scan()
{
    state_ = BLEState::SCANNING;

    BLEScan* scan = BLEDevice::getScan();
    scan->setAdvertisedDeviceCallbacks(new ScanCallback(this));

    scan->setInterval(1349);
    scan->setWindow(449);
    scan->setActiveScan(true);

    Serial.println("BLE: Starting scan...");

    BLEScanResults found_devices = scan->start(config::SCAN_TIME_SEC, false);

    for (int i = 0; i < found_devices.getCount(); i++)
    {
        BLEAdvertisedDevice device = found_devices.getDevice(i);
        if (device.haveServiceUUID() && device.isAdvertisingService(BLEUUID(config::SERVICE_UUID)))
        {
            target_device = new BLEAdvertisedDevice(device);
            state_ = BLEState::FOUND_DEVICE;
            break;
        }

        scan->clearResults();

        if (state_ != BLEState::FOUND_DEVICE)
        {
            Serial.println("BLE: Target not found.");
            state_ = BLEState::DISCONNECTED;
        }
    }
}

bool BLEManager::connect()
{
    if (state_ != BLEState::FOUND_DEVICE || target_device == nullptr)
    {
        Serial.println("BLE: No device to connect to.");
        return false;
    }

    Serial.print("BLE: Connecting to ");
    Serial.println(target_device->getAddress().toString().c_str());

    state_ = BLEState::CONNECTING;

    if (!client_->connect(target_device))
    {
        Serial.println("BLE: Service discovery failed.");
        client_->disconnect();
        state_ = BLEState::DISCONNECTED;
        return false;
    }

    state_ = BLEState::CONNECTED_READY;
    Serial.println("BLE: Ready to communicate!");
    return true;
}

bool BLEManager::init_services()
{
    BLERemoteService* service = client_->getService(config::SERVICE_UUID);
    if (service == nullptr)
    {
        Serial.print("BLE: Failed to find service UUID: ");
        Serial.println(config::SERVICE_UUID);
        return false;
    }

    tx_characteristic_ = service->getCharacteristic(config::CHAR_WRITE);
    if (tx_characteristic_ == nullptr)
    {
        Serial.print("BLE: Failed to find write UUID: ");
        Serial.println(config::CHAR_WRITE);
        return false;
    }

    rx_characteristic_ = service->getCharacteristic(config::CHAR_NOTIFY);
    if (rx_characteristic_ == nullptr)
    {
        Serial.print("BLE: Failed to find notify UUID: ");
        Serial.println(config::CHAR_NOTIFY);
        return false;
    }

    if (rx_characteristic_->canNotify())
    {
        rx_characteristic_->registerForNotify(notify_callback);
        Serial.println("BLE: Registered for notifications.");
    }

    return true;
}

void BLEManager::send_command(const std::string& cmd)
{
    if (state_ != BLEState::CONNECTED_READY || tx_characteristic_ == nullptr)
    {
        return;
    }

    tx_characteristic_->writeValue(cmd.c_str(), cmd.length());
    Serial.print("TX: ");
    Serial.println(cmd.c_str());
}

void BLEManager::notify_callback(
    BLERemoteCharacteristic* p_char, uint8_t* p_data, size_t length, bool is_notify
)
{
    Serial.print("RX: ");
    for (size_t i = 0; i < length; i++)
    {
        Serial.print((char)p_data[i]);
    }
    Serial.println();
}
}
