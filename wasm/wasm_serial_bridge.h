#ifndef WASM_SERIAL_BRIDGE_H
#define WASM_SERIAL_BRIDGE_H

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#define WASM_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define WASM_EXPORT
#endif

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Called from the page (e.g. the Connect USB button of the HUD) after the
 *        user has granted access to a port with navigator.serial.requestPort().
 *        Connects VESC Tool to the first granted port, or disconnects.
 * @param connected 1 to connect, 0 to disconnect.
 */
WASM_EXPORT void wasm_serial_set_connected(int connected);

#ifdef __cplusplus
}

class VescInterface;
// Sets the VescInterface that the page connects with wasm_serial_set_connected
void wasmSerialBridgeSetVesc(VescInterface *vesc);
#endif

#endif // WASM_SERIAL_BRIDGE_H
