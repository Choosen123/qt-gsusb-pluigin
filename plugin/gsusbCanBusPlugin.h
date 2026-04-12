#pragma once

#include <QtGlobal>
#include <QCanBusFactoryV2>

class GsUsbCanBusPlugin : public QObject, public QCanBusFactoryV2 {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.qt-project.Qt.QCanBusFactoryV2" FILE "gsusb-plugin.json")
    Q_INTERFACES(QCanBusFactoryV2)

public:
    QList<QCanBusDeviceInfo> availableDevices(QString *errorMessage) const override;

    QCanBusDevice *createDevice(const QString &interfaceName, QString *errorMessage) const override;
};
