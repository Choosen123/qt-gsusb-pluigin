#pragma once
#include <QCanBusDevice>
#include <memory>
#include <thread>
#include <atomic>

class GsUsbCanBusDevice : public QCanBusDevice {
    // QObject;
public:
    static QList<QCanBusDeviceInfo> interfaces();

    GsUsbCanBusDevice(const QString &interfaceName, QObject *parent = nullptr);
    bool open() override;
    void close() override;
    bool writeFrame(const QCanBusFrame &frame) override;
    QString interpretErrorFrame(const QCanBusFrame &frame) override;


private:
    QString minterfaceName;
    int mBitrate = 1000000;
    bool mCanFd = false;
    std::atomic<bool> mRunning{false};

    std::unique_ptr<class GsUsb> mGsUsb;

    // Rx线程相关
    std::thread mRxThread;
    void rxLoop();

};
