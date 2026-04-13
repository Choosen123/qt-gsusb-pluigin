#include "gsusbCanBusDevice.h"
#include <QVariant>
#include <QStringList>
#include "gs_usb.hpp"

// 将LCAN设备的CAN帧转换为Qt的CAN帧，并根据LCAN帧的属性设置Qt帧的类型
static QCanBusFrame::FrameType determineFrameType(const CANFrame &frame) {
    if(frame.is_error) {
        return QCanBusFrame::ErrorFrame;
    } else if(frame.is_fd()) {
        return QCanBusFrame::DataFrame; // Qt的CAN总线框架没有专门的CAN FD帧类型，可以通过数据长度和标志位来区分
    } else {
        return QCanBusFrame::DataFrame;
    }
}

// 扫描系统中的LCAN设备并返回它们的信息列表，供Qt的CAN总线框架使用
QList<QCanBusDeviceInfo> GsUsbCanBusDevice::interfaces() {
    QList<QCanBusDeviceInfo> result;
    std::vector<USBDeviceInfo> devices = GsUsb::ScanDevices();
    for (const auto &device : devices) {
        if(!(device.is_candlelight)) continue; // 只列出LCAN设备

        auto info = createDeviceInfo( QString::number(device.vid)+":"+QString::number(device.pid), QString(device.serial.c_str()),
                                        "LCAN", 0, false, true);
        result.append(info);
    }
    return result;
}

GsUsbCanBusDevice::GsUsbCanBusDevice(const QString &interfaceName, QObject *parent)
    : QCanBusDevice(parent), minterfaceName(interfaceName), mRunning(false),
        mBitrate(1000000), mCanFd(false)
{
}

bool GsUsbCanBusDevice::open() {
    if(minterfaceName.trimmed().isEmpty()) {
        setError("Interface name cannot be empty.", QCanBusDevice::ConfigurationError);
        return false;
    }

    const QStringList parts = minterfaceName.split(':');
    if(parts.size() != 2) {
        setError("Invalid interface name format, expected VID:PID.", QCanBusDevice::ConfigurationError);
        return false;
    }

    // 从接口名称中提取VID和PID
    uint16_t vid = 0, pid = 0;
    bool vidOk = false;
    bool pidOk = false;
    vid = parts.at(0).toUShort(&vidOk, 0);
    pid = parts.at(1).toUShort(&pidOk, 0);
    if(!vidOk || !pidOk) {
        setError("Invalid VID or PID in interface name.", QCanBusDevice::ConfigurationError);
        return false;
    }

    QVariant br = configurationParameter(QCanBusDevice::BitRateKey);
    QVariant canFdCfg = configurationParameter(QCanBusDevice::CanFdKey);
    mCanFd = canFdCfg.toBool();

    if(br.isValid()) {
        bool ok = false;
        int bitrate = br.toInt(&ok);
        if(!ok || bitrate <= 0) {
            setError("Invalid bitrate configuration", QCanBusDevice::ConfigurationError);
            return false;
        }
        mBitrate = br.toUInt();
    }

    setState(ConnectingState);

    try{
        mGsUsb = std::make_unique<GsUsb>(vid, pid);
        if(!mGsUsb) {
            setError("Failed to initialize device", QCanBusDevice::ConnectionError);
            return false;
        }

        mGsUsb->Setup(mBitrate);
        mGsUsb->Start(mCanFd);
    }catch(const std::runtime_error& e){
        setState(UnconnectedState);
        setError(QString("Failed to open device: ") + e.what(), QCanBusDevice::ConnectionError);
        return false;
    }catch(const std::exception &e){
        setState(UnconnectedState);
        setError(QString("Failed to open device: ") + e.what(), QCanBusDevice::ConnectionError);
        return false;
    }

    // 开启接收线程
    mRunning.store(true);
    mRxThread = std::thread(&GsUsbCanBusDevice::rxLoop, this);

    setState(ConnectedState);

    return true;
}

void GsUsbCanBusDevice::close() {
    // 停止接收线程
    if(mRunning) {
        mRunning.store(false);
        if(mRxThread.joinable()) {
            mRxThread.join();
        }
    }

    if(mGsUsb) {
        try{
            mGsUsb->Stop();
            mGsUsb.reset();
        } catch(const std::exception &e) {
            setError(QString("Failed to close device: ") + e.what(), QCanBusDevice::ConnectionError);
        }
    }
    setState(QCanBusDevice::UnconnectedState);
}

bool GsUsbCanBusDevice::writeFrame(const QCanBusFrame &frame) {
    if(!mGsUsb) {
        setError("Device is not open", QCanBusDevice::WriteError);
        return false;
    }

    // 发送CAN帧到设备
    const auto data = frame.payload();
    std::vector<uint8_t> can_data(data.constBegin(), data.constEnd());
    bool use_fd = frame.hasFlexibleDataRateFormat();
    bool use_brs = frame.hasBitrateSwitch();
    bool extended = frame.hasExtendedFrameFormat();

    try{
        if(mGsUsb->SendFrame(frame.frameId(), can_data, false, false, extended)) {
            emit framesWritten(1);
            return true;
        }
    }catch (const std::exception& e){
        setError(QString("Failed to send frame: ") + e.what(), QCanBusDevice::WriteError);
        return false;
    }
    return false;
}

QString GsUsbCanBusDevice::interpretErrorFrame(const QCanBusFrame &frame) {
    Q_UNUSED(frame);
    return QString();
}

void GsUsbCanBusDevice::rxLoop(){
    while(mRunning) {
            if(!mGsUsb) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                setError("device is not open", QCanBusDevice::ConnectionError);
                continue;
            }

            auto frames = mGsUsb->GetReceivedFrames();
            if(frames.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }

            QVector<QCanBusFrame> qframes;

            // 将LCAN设备的CAN帧转换为Qt的CAN帧，并根据LCAN帧的属性设置Qt帧的类型
            for(const auto &frame : frames){
                QCanBusFrame qframe;
                qframe.setFrameId(frame.can_id);
                qframe.setFrameType(determineFrameType(frame));
                qframe.setFlexibleDataRateFormat(frame.is_fd());
                qframe.setBitrateSwitch(frame.is_brs());
                qframe.setPayload(QByteArray(reinterpret_cast<const char *>(frame.data.data()), frame.data.size()));
                qframe.setExtendedFrameFormat(true);    // vesc 默认使用扩展帧格式

                qframes.append(qframe);
            }
            enqueueReceivedFrames(qframes);
    }
}
