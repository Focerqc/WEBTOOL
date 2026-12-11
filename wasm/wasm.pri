# WebAssembly (browser) build of VESC Tool.
#
# Build with the Qt for WebAssembly kit (multithreaded), for example:
#   <Qt>/6.11.0/wasm_multithread/bin/qmake -config release "CONFIG += build_original exclude_fw"
#   make -j8
#
# The browser has no serial port or Bluetooth stack that Qt can use, so the
# Web Serial and Web Bluetooth APIs are used instead, through the shims in
# this folder. QSerialPort and BleUart keep the same interface, so the rest
# of the code does not need to know that it runs in a browser.

# Qt modules that are not available in the wasm kit
QT -= serialport bluetooth positioning serialbus
DEFINES -= HAS_POS HAS_CANBUS
QTPLUGIN -= composeplatforminputcontextplugin

# Runs programs with QProcess, which the browser does not have
HEADERS -= systemcommandexecutor.h

# <QSerialPort> and <QSerialPortInfo> resolve to the Web Serial shim
INCLUDEPATH += $$PWD/compat $$PWD/..

SOURCES += \
    $$PWD/wasmplatform.cpp \
    $$PWD/qserialport_wasm.cpp \
    $$PWD/webserialbridge.cpp \
    $$PWD/wasm_serial_bridge.cpp \
    $$PWD/webblebridge.cpp

HEADERS += \
    $$PWD/wasmplatform.h \
    $$PWD/qserialport_wasm.h \
    $$PWD/webserialbridge.h \
    $$PWD/wasm_serial_bridge.h \
    $$PWD/webblebridge.h

contains(DEFINES, HAS_BLUETOOTH) {
    SOURCES -= bleuart.cpp
    HEADERS -= bleuart.h
    SOURCES += $$PWD/bleuart_wasm.cpp
    HEADERS += $$PWD/bleuart_wasm.h
}

# Asyncify lets the nested event loops that VESC Tool uses to wait for
# replies from the hardware (Utility::waitSignal, QEventLoop::exec, dialogs)
# yield to the browser instead of blocking it. Qt detects it at runtime.
QMAKE_LFLAGS += -sASYNCIFY -Os
QMAKE_LFLAGS += -sASYNCIFY_STACK_SIZE=1048576
QMAKE_LFLAGS += -sSTACK_SIZE=5MB

# Settings, the config cache and downloaded archives are kept in IndexedDB
QMAKE_LFLAGS += -lidbfs.js

# Function names in stack traces
QMAKE_LFLAGS += --profiling-funcs

# Stand-ins for QtLocation and QtPositioning, which have no wasm build
RESOURCES += $$PWD/qml/wasm_qml.qrc

# File dialogs that open and save files on the device, see webfiledialog.h
QT += gui-private
SOURCES += $$PWD/webfiledialog.cpp
HEADERS += $$PWD/webfiledialog.h
