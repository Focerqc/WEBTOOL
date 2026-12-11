#include "wasm_serial_bridge.h"
#include "vescinterface.h"
#include "qserialport_wasm.h"

#include <QMetaObject>
#include <QCoreApplication>
#include <QPointer>
#include <QDebug>

#if defined(__EMSCRIPTEN__)
#include <emscripten/em_js.h>

EM_JS(void, js_wasm_serial_on_state_change, (int connected), {
    if (typeof window !== 'undefined' && window.__wasm_serial_on_state_change) {
        window.__wasm_serial_on_state_change(!!connected);
    }
});

EM_JS(void, js_register_wasm_serial_bridge, (), {
    var target = (typeof window !== 'undefined') ? window : globalThis;
    target.__wasm_serial_set_connected_js = function(connected) {
        var m = (typeof Module !== 'undefined') ? Module : null;
        if (m && typeof m._wasm_serial_set_connected === 'function') {
            m._wasm_serial_set_connected(connected ? 1 : 0);
        } else if (typeof _wasm_serial_set_connected === 'function') {
            _wasm_serial_set_connected(connected ? 1 : 0);
        }
    };
});

static struct WasmSerialBridgeInit {
    WasmSerialBridgeInit() { js_register_wasm_serial_bridge(); }
} sWasmSerialBridgeInit;
#endif

// The VescInterface that was created last, which is the one of the UI
static QPointer<VescInterface> sVesc;

void wasmSerialBridgeSetVesc(VescInterface *vesc)
{
    sVesc = vesc;
}

extern "C" {

WASM_EXPORT void wasm_serial_set_connected(int connected)
{
    // Called from JavaScript: run it from the event loop
    QMetaObject::invokeMethod(QCoreApplication::instance(), [connected]() {
        VescInterface *vesc = sVesc.data();
        if (!vesc) {
            qWarning() << "Web Serial: no VescInterface to connect";
            return;
        }

        if (connected) {
            if (!vesc->isPortConnected()) {
                auto ports = QSerialPortInfo::availablePorts();
                if (ports.isEmpty()) {
                    qWarning() << "Web Serial: no granted port";
                    return;
                }
                vesc->connectSerial(ports.last().systemLocation(), 115200);
            }
        } else {
            vesc->disconnectPort();
        }

#if defined(__EMSCRIPTEN__)
        js_wasm_serial_on_state_change(connected);
#endif
    }, Qt::QueuedConnection);
}

}
