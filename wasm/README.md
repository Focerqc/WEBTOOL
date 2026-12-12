# VESC Tool in the browser (WebAssembly)

This folder holds what VESC Tool needs to run in a browser, built with Qt for
WebAssembly (multithreaded). The rest of the code is the same as for the
desktop and mobile builds.

| File | What it does |
|---|---|
| `wasm.pri` | Included from `vesc_tool.pro` in the `wasm` scope: drops the Qt modules the browser does not have, adds the shims below, links with Asyncify and IDBFS |
| `qserialport_wasm.*`, `webserialbridge.*`, `compat/` | `QSerialPort`/`QSerialPortInfo` on the Web Serial API (`navigator.serial`) |
| `bleuart_wasm.*`, `webblebridge.*` | `BleUart` on the Web Bluetooth API (Nordic UART service) |
| `wasm_serial_bridge.*` | Lets the page's Connect USB button connect VESC Tool to the port the user granted |
| `wasmplatform.*` | Keeps the home directory in IndexedDB, and chooses the UI from the URL |
| `patch_wasm_html.py` | Adds the diagnostics bar, the Connect USB/BLE buttons and the download proxy hook to the page that qmake generates, and writes `index.html` |
| `server.py` | Local server with the cross-origin isolation headers and `/api/proxy` |

## Blocking waits

VESC Tool waits for replies from the hardware in nested event loops
(`Utility::waitSignal`, `QEventLoop::exec`, modal dialogs). A browser cannot
block, so the app is linked with `-sASYNCIFY`, which Qt detects at runtime.
The nested loops then hand control back to the browser while they wait.

## Build

With the Qt 6.11 `wasm_multithread` kit and the matching emsdk (4.0.7):

```sh
mkdir build-wasm && cd build-wasm
<Qt>/6.11.0/wasm_multithread/bin/qmake ../vesc_tool.pro -config release CONFIG+=build_original CONFIG+=exclude_fw
make -j8
python3 ../wasm/patch_wasm_html.py "$PWD"
python3 ../wasm/server.py -d "$PWD"
```

On Windows with an msys `make`, pass the emsdk Python to make, as it does not
see `EMSDK_PYTHON` from the environment:

```sh
make -j8 PYTHON=C:/emsdk/python/3.13.3_64bit/python.exe EMSDK_PYTHON=C:/emsdk/python/3.13.3_64bit/python.exe
```

## Using it

- Chrome or Edge (Web Serial and Web Bluetooth). The page must be served over
  HTTPS (or from localhost) with `Cross-Origin-Opener-Policy: same-origin` and
  `Cross-Origin-Embedder-Policy: require-corp`, as the threads need
  `SharedArrayBuffer`.
- `?ui=mobile` (default), `?ui=desktop` or `?ui=board` chooses the UI.
  `?desktop=1` still works.
- USB: press Connect USB in the bar at the bottom and pick the port.
- Bluetooth: scan from the connect screen of VESC Tool, the browser shows its
  device picker.
- Downloads from vesc-project.com and GitHub, which send no CORS headers, go
  through `/api/proxy` (`netlify/functions/proxy.js` when deployed, `server.py`
  locally). The proxy only fetches from those hosts.
