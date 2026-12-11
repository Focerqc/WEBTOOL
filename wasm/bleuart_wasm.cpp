#include "bleuart_wasm.h"
#include "webblebridge.h"
#include <QDebug>
#include <QMetaObject>
#include <emscripten.h>

// The device picker of the browser opens only from a tap or a click
EM_JS(int, js_ble_has_activation, (), {
    return (navigator.userActivation && !navigator.userActivation.isActive) ? 0 : 1;
});

BleUart::BleUart(QObject *parent)
    : QObject(parent)
    , mIsConnected(false)
    , mIsConnecting(false)
{
    webble_init();
    webble_set_callbacks(&BleUart::onRxStatic,
                         &BleUart::onStateStatic,
                         &BleUart::onScanStatic,
                         this);
}

BleUart::~BleUart()
{
    disconnectBle();
    webble_set_callbacks(nullptr, nullptr, nullptr, nullptr);
}

void BleUart::startScan()
{
    if (!webble_is_supported()) {
        emit bleError(tr("Web Bluetooth is not supported in this browser. Please use Chrome or Edge."));
        emit scanDone(mDevs, true);
        return;
    }

    mDevs.clear();

    // As the scan when the connect screen opens. The scan button opens the picker.
    if (!js_ble_has_activation()) {
        qDebug() << "[BLE WASM] Not started by a tap, the device picker needs one";
        QMetaObject::invokeMethod(this, [this]() { emit scanDone(mDevs, true); }, Qt::QueuedConnection);
        return;
    }

    qDebug() << "[BLE WASM] Requesting Bluetooth device via Web Bluetooth picker...";
    webble_request_device();
}

void BleUart::startConnect(QString addr, int timeoutMs)
{
    (void)timeoutMs;
    qDebug() << "[BLE WASM] Connecting to BLE device:" << addr;
    mIsConnecting = true;
    mIsConnected = false;
    webble_connect(addr.isEmpty() ? nullptr : addr.toUtf8().constData());
}

void BleUart::disconnectBle()
{
    qDebug() << "[BLE WASM] Disconnecting BLE...";
    mIsConnecting = false;
    mIsConnected = false;
    webble_disconnect();
}

bool BleUart::isConnected()
{
    return webble_is_connected() || mIsConnected;
}

bool BleUart::isConnecting()
{
    return webble_is_connecting() || mIsConnecting;
}

void BleUart::emitScanDone()
{
    emit scanDone(mDevs, true);
}

void BleUart::writeData(QByteArray data)
{
    if (data.isEmpty()) return;
    webble_write(reinterpret_cast<const uint8_t*>(data.constData()), data.size());
}

// ---------------------------------------------------------------------------
// Static Callbacks from JavaScript
// ---------------------------------------------------------------------------

void BleUart::onRxStatic(const uint8_t *data, int len, void *userData)
{
    if (!userData || !data || len <= 0) return;
    BleUart *self = static_cast<BleUart*>(userData);
    QByteArray chunk(reinterpret_cast<const char*>(data), len);

    QMetaObject::invokeMethod(self, [self, chunk]() {
        emit self->dataRx(chunk);
    }, Qt::QueuedConnection);
}

void BleUart::onStateStatic(int state, const char *name, const char *addr, void *userData)
{
    if (!userData) return;
    BleUart *self = static_cast<BleUart*>(userData);
    QString nameStr = QString::fromUtf8(name ? name : "");
    (void)addr;

    QMetaObject::invokeMethod(self, [self, state, nameStr]() {
        self->handleState(state, nameStr);
    }, Qt::QueuedConnection);
}

void BleUart::onScanStatic(const char *name, const char *addr, void *userData)
{
    if (!userData) return;
    BleUart *self = static_cast<BleUart*>(userData);
    QString nameStr = QString::fromUtf8(name ? name : "VESC BLE");
    QString addrStr = QString::fromUtf8(addr ? addr : "");

    QMetaObject::invokeMethod(self, [self, nameStr, addrStr]() {
        self->handleScan(nameStr, addrStr);
    }, Qt::QueuedConnection);
}

// ---------------------------------------------------------------------------
// Internal Event Handlers (Executed on Qt Event Thread)
// ---------------------------------------------------------------------------

void BleUart::handleState(int state, const QString &name)
{
    if (state == WEBBLE_CONNECTED) {
        mIsConnected = true;
        mIsConnecting = false;
        qDebug() << "[BLE WASM] Device connected successfully!";
        emit connected();
    } else if (state == WEBBLE_CONNECTING) {
        mIsConnecting = true;
        mIsConnected = false;
    } else if (state == WEBBLE_DISCONNECTED) {
        bool wasConnected = mIsConnected;
        mIsConnected = false;
        mIsConnecting = false;
        qDebug() << "[BLE WASM] Device disconnected.";
        if (wasConnected) {
            emit unintentionalDisconnect();
        }
    } else if (state == WEBBLE_ERROR) {
        mIsConnected = false;
        mIsConnecting = false;
        qWarning() << "[BLE WASM] Device error:" << name;
        emit bleError(name.isEmpty() ? tr("Bluetooth connection error") : name);
    }
}

void BleUart::handleScan(const QString &name, const QString &addr)
{
    if (!addr.isEmpty()) {
        mDevs.insert(addr, name);
    } else {
        mDevs.insert("webble_default", name);
    }
    emit scanDone(mDevs, false);
}
