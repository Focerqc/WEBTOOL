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

#include "wasmplatform.h"

#include <emscripten.h>
#include <emscripten/em_js.h>

EM_ASYNC_JS(void, js_mount_idbfs, (), {
    var home = '/home/web_user';
    try {
        FS.mkdirTree(home);
        FS.mount(IDBFS, {}, home);
    } catch (e) {
        console.warn('[IDBFS] Mount failed:', e);
        return;
    }

    await new Promise(function(resolve) {
        FS.syncfs(true, function(err) {
            if (err) {
                console.warn('[IDBFS] Load failed:', err);
            }
            resolve();
        });
    });

    var busy = false;
    var persist = function() {
        if (busy) {
            return;
        }
        busy = true;
        FS.syncfs(false, function(err) {
            busy = false;
            if (err) {
                console.warn('[IDBFS] Save failed:', err);
            }
        });
    };

    setInterval(persist, 5000);
    document.addEventListener('visibilitychange', function() {
        if (document.visibilityState === 'hidden') {
            persist();
        }
    });
    window.addEventListener('pagehide', persist);
});

EM_JS(int, js_start_ui, (), {
    try {
        var params = new URLSearchParams(window.location.search);
        var ui = params.get('ui');
        if (ui === 'desktop' || params.get('desktop') === '1') {
            return 1;
        } else if (ui === 'board') {
            return 2;
        }
    } catch (e) {
    }
    return 0;
});

EM_JS(void, js_restart_with_ui, (const char *ui), {
    var url = new URL(window.location.href);
    url.searchParams.delete('desktop');
    url.searchParams.set('ui', UTF8ToString(ui));
    window.location.href = url.toString();
});

void wasmPlatformInit()
{
    js_mount_idbfs();
}

QString wasmStartUi()
{
    switch (js_start_ui()) {
    case 1: return "desktop";
    case 2: return "board";
    default: return "mobile";
    }
}

void wasmRestartWithUi(const QString &ui)
{
    js_restart_with_ui(ui.toUtf8().constData());
}
