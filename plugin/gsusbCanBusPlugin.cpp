#include "gsusbCanBusPlugin.h"
#include "gsusbCanBusDevice.h"

QList<QCanBusDeviceInfo> GsUsbCanBusPlugin::availableDevices(QString *errorMessage) const {
    Q_UNUSED(errorMessage);
    return GsUsbCanBusDevice::interfaces();
}

QCanBusDevice *GsUsbCanBusPlugin::createDevice(const QString &interfaceName, QString *errorMessage) const {
    if(interfaceName.trimmed().isEmpty()) {
        if(errorMessage) *errorMessage = "Interface name cannot be empty.";
        return nullptr;
    }

    auto device = new GsUsbCanBusDevice(interfaceName);
    return device;
}
