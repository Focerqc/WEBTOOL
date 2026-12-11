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

#ifndef WASMPLATFORM_H
#define WASMPLATFORM_H

// Mounts the home directory on IndexedDB and waits until the files stored there
// have been read, so that the config cache, logs and downloads are kept between
// visits. Changes are written back periodically and when the page is hidden.
void wasmPlatformInit();

#include <QString>

// The UI that the page asks for with ?ui=mobile, ?ui=desktop or ?ui=board
// (or ?desktop=1). Returns "mobile" when it asks for none.
QString wasmStartUi();

// Reloads the page with the given UI, as starting VESC Tool again with
// --useMobileUi or --useBoardSetupWindow does on the desktop
void wasmRestartWithUi(const QString &ui);

#endif // WASMPLATFORM_H
