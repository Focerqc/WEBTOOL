/*
    This file is part of VESC Tool.

    VESC Tool is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    VESC Tool is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with this program.  If not, see <http://www.gnu.org/licenses/>.
    */

#ifndef BLEUART_WASM_H
#define BLEUART_WASM_H

#include <QObject>
#include <QVariantMap>
#include <QByteArray>

// BleUart for the WebAssembly build, on the Web Bluetooth API. It has the
// interface of BleUart in bleuart.h, which uses QtBluetooth.
class BleUart : public QObject
{
    Q_OBJECT
public:
    explicit BleUart(QObject *parent = nullptr);
    ~BleUart();

    Q_INVOKABLE void startScan();
    Q_INVOKABLE void startConnect(QString addr, int timeoutMs = 10000);
    Q_INVOKABLE void disconnectBle();
    Q_INVOKABLE bool isConnected();
    Q_INVOKABLE bool isConnecting();
    Q_INVOKABLE void emitScanDone();
    Q_INVOKABLE int getRssi(QString addr) {(void)addr; return 0;}

    // The browser chooses the connection parameters
    void holdHighConnectionPriority() {}
    void releaseHighConnectionPriority() {}
    void setAlwaysHighConnectionPriority(bool always) {(void)always;}

signals:
    void dataRx(QByteArray data);
    void scanDone(QVariantMap devs, bool done);
    void bleError(QString info);
    void connected();
    void unintentionalDisconnect();

public slots:
    void writeData(QByteArray data);

private:
    static void onRxStatic(const uint8_t *data, int len, void *userData);
    static void onStateStatic(int state, const char *name, const char *addr, void *userData);
    static void onScanStatic(const char *name, const char *addr, void *userData);

    void handleState(int state, const QString &name);
    void handleScan(const QString &name, const QString &addr);

    QVariantMap mDevs;
    bool mIsConnected;
    bool mIsConnecting;
};

#endif // BLEUART_WASM_H
