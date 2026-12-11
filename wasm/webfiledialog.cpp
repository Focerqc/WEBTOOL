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

#include "webfiledialog.h"

#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPointer>
#include <QTimer>
#include <QtGui/private/qguiapplication_p.h>

#include <emscripten.h>

// The page side: the pickers, the dialogs on touch devices and the downloads
EM_JS(void, js_webfd_init, (), {
    if (window.__webfd) return;

    var css = "position:fixed;inset:0;z-index:9999999;background:rgba(0,0,0,0.6);display:flex;" +
            "align-items:center;justify-content:center;padding:16px;box-sizing:border-box;" +
            "font-family:-apple-system,BlinkMacSystemFont,Segoe UI,Roboto,sans-serif;";
    var cardCss = "background:#1f2125;color:#eee;border:1px solid #444;border-radius:12px;max-width:420px;" +
            "width:100%;padding:18px;box-sizing:border-box;display:flex;flex-direction:column;gap:10px;" +
            "box-shadow:0 12px 36px rgba(0,0,0,0.7);";
    var btnCss = "border:none;border-radius:8px;padding:12px 14px;font-size:15px;cursor:pointer;" +
            "text-align:center;display:block;width:100%;box-sizing:border-box;";
    var mainBtn = btnCss + "background:#2f80ed;color:#fff;font-weight:600;";
    var otherBtn = btnCss + "background:#33373d;color:#eee;";

    function isIos() {
        return /iPad|iPhone|iPod/.test(navigator.userAgent) ||
                (navigator.platform === "MacIntel" && navigator.maxTouchPoints > 1);
    }

    function isTouch() {
        return window.matchMedia && window.matchMedia("(pointer: coarse)").matches;
    }

    function hasActivation() {
        return navigator.userActivation ? navigator.userActivation.isActive : false;
    }

    function modal(title, text) {
        var old = document.getElementById("webfd-modal");
        if (old) old.remove();
        var m = document.createElement("div");
        m.id = "webfd-modal";
        m.style.cssText = css;
        var card = document.createElement("div");
        card.style.cssText = cardCss;
        var h = document.createElement("div");
        h.style.cssText = "font-weight:600;font-size:16px;overflow-wrap:anywhere;";
        h.textContent = title;
        card.appendChild(h);
        if (text) {
            var t = document.createElement("div");
            t.style.cssText = "font-size:13px;color:#bbb;overflow-wrap:anywhere;";
            t.textContent = text;
            card.appendChild(t);
        }
        m.appendChild(card);
        document.body.appendChild(m);
        return { root: m, card: card };
    }

    function button(parent, text, style, onClick) {
        var b = document.createElement("button");
        b.type = "button";
        b.textContent = text;
        b.style.cssText = style;
        b.addEventListener("click", onClick);
        parent.appendChild(b);
        return b;
    }

    function mimeOf(name) {
        var ext = (name.split(".").pop() || "").toLowerCase();
        return { xml: "application/xml", csv: "text/csv", json: "application/json",
                 txt: "text/plain", lisp: "text/plain", lbm: "text/plain", qml: "text/plain",
                 log: "text/plain" }[ext] || "application/octet-stream";
    }

    function download(name, data) {
        var url = URL.createObjectURL(new Blob([data], { type: mimeOf(name) }));
        var a = document.createElement("a");
        a.href = url;
        a.download = name;
        a.style.display = "none";
        document.body.appendChild(a);
        a.click();
        setTimeout(function() { a.remove(); URL.revokeObjectURL(url); }, 10000);
    }

    window.__webfd = {
        results: {},

        // Shows the file picker, the files go to /tmp and their paths to the app
        open: function(id, accept, multiple, title) {
            var done = false;
            var self = this;
            var dlg = null;

            function finish(paths) {
                if (done) return;
                done = true;
                if (dlg) dlg.root.remove();
                self.results[id] = JSON.stringify(paths);
                _webfd_picked(id);
            }

            function makeInput() {
                var input = document.createElement("input");
                input.type = "file";
                if (accept && !isIos()) input.accept = accept;
                if (multiple) input.multiple = true;
                input.style.display = "none";
                input.addEventListener("change", function() {
                    var files = Array.prototype.slice.call(input.files || []);
                    input.remove();
                    if (files.length === 0) {
                        finish([]);
                        return;
                    }
                    var dir = "/tmp/open-" + id;
                    FS.mkdirTree(dir);
                    Promise.all(files.map(function(f) {
                        return f.arrayBuffer().then(function(buf) {
                            var path = dir + "/" + (f.name.split("/").join("_").split(String.fromCharCode(92)).join("_") || "file");
                            FS.writeFile(path, new Uint8Array(buf));
                            return path;
                        });
                    })).then(finish, function(e) {
                        console.warn("Could not read the file", e);
                        finish([]);
                    });
                });
                input.addEventListener("cancel", function() {
                    input.remove();
                    finish([]);
                });
                return input;
            }

            // The picker needs a tap or click. When this was not started by one, as
            // on touch devices, a dialog asks for it.
            if (hasActivation() && !isTouch()) {
                var input = makeInput();
                document.body.appendChild(input);
                input.click();
                return;
            }

            dlg = modal(title || "Open File", "Choose a file on this device.");
            var label = document.createElement("label");
            label.style.cssText = mainBtn;
            label.textContent = multiple ? "Choose Files" : "Choose File";
            label.appendChild(makeInput());
            dlg.card.appendChild(label);
            button(dlg.card, "Cancel", otherBtn, function() { finish([]); });
        },

        take: function(id) {
            var r = this.results[id] || "[]";
            delete this.results[id];
            return r;
        },

        // Waits for the app to write the file to dir, then gives it to the user
        watchSave: function(dir) {
            var last = "";
            var polls = 0;
            var timer = setInterval(function() {
                // Five minutes
                if (++polls > 1000) {
                    clearInterval(timer);
                    return;
                }
                var names;
                try {
                    names = FS.readdir(dir).filter(function(n) { return n !== "." && n !== ".."; });
                } catch (e) {
                    clearInterval(timer);
                    return;
                }
                if (names.length === 0) return;

                // Done when nothing changed since the last poll
                var state = names.map(function(n) {
                    var st = FS.stat(dir + "/" + n);
                    return n + ":" + st.size + ":" + (+st.mtime);
                }).join("|");
                if (state !== last) {
                    last = state;
                    return;
                }

                clearInterval(timer);
                names.forEach(function(n) {
                    var path = dir + "/" + n;
                    var data = FS.readFile(path);
                    FS.unlink(path);
                    window.__webfd.offer(n, data);
                });
                try { FS.rmdir(dir); } catch (e) {}
            }, 300);
        },

        // Downloads the file. Touch devices get a dialog, as sharing and saving
        // to files there need a tap.
        offer: function(name, data) {
            if (!isTouch()) {
                download(name, data);
                return;
            }

            var dlg = modal("Save " + name, (data.length / 1024).toFixed(1) + " KB");
            var file = null;
            try {
                file = new File([data], name, { type: mimeOf(name) });
            } catch (e) {}

            if (file && navigator.canShare && navigator.canShare({ files: [file] })) {
                button(dlg.card, "Save to Files / Share", mainBtn, function() {
                    navigator.share({ files: [file], title: name }).then(function() {
                        dlg.root.remove();
                    }, function(e) { console.log("Share:", e); });
                });
            }

            button(dlg.card, "Download", file ? otherBtn : mainBtn, function() {
                download(name, data);
            });

            var mime = mimeOf(name);
            if (navigator.clipboard && data.length < 2000000 &&
                    (mime.indexOf("text") === 0 || mime.indexOf("xml") >= 0 || mime.indexOf("json") >= 0)) {
                var copy = button(dlg.card, "Copy as Text", otherBtn, function() {
                    navigator.clipboard.writeText(new TextDecoder().decode(data)).then(function() {
                        copy.textContent = "Copied";
                    }, function(e) { copy.textContent = "Could not copy"; });
                });
            }

            button(dlg.card, "Close", otherBtn, function() { dlg.root.remove(); });
        }
    };
});

EM_JS(void, js_webfd_open, (int id, const char *accept, int multiple, const char *title), {
    window.__webfd.open(id, UTF8ToString(accept), multiple !== 0, UTF8ToString(title));
});

EM_JS(int, js_webfd_result_len, (int id), {
    return lengthBytesUTF8(window.__webfd.results[id] || "[]");
});

EM_JS(void, js_webfd_result_take, (int id, char *buf, int size), {
    stringToUTF8(window.__webfd.take(id), buf, size);
});

EM_JS(void, js_webfd_watch_save, (const char *dir), {
    window.__webfd.watchSave(UTF8ToString(dir));
});

EM_JS(void, js_webfd_close, (), {
    var m = document.getElementById("webfd-modal");
    if (m) m.remove();
});

namespace {

QHash<int, QPointer<WebFileDialogHelper>> sPending;
int sNextId = 1;

// The theme of the platform, with the file dialogs of the page
class WebTheme : public QPlatformTheme
{
public:
    explicit WebTheme(QPlatformTheme *base) : mBase(base) {}
    ~WebTheme() override { delete mBase; }

    bool usePlatformNativeDialog(DialogType type) const override
    {
        return type == FileDialog || (mBase && mBase->usePlatformNativeDialog(type));
    }

    QPlatformDialogHelper *createPlatformDialogHelper(DialogType type) const override
    {
        if (type == FileDialog) {
            return new WebFileDialogHelper;
        }
        return mBase ? mBase->createPlatformDialogHelper(type) : nullptr;
    }

#define WEBTHEME_FORWARD(ret, name, args, call) \
    ret name args const override { return mBase ? mBase->name call : QPlatformTheme::name call; }

    WEBTHEME_FORWARD(QPlatformMenuItem *, createPlatformMenuItem, (), ())
    WEBTHEME_FORWARD(QPlatformMenu *, createPlatformMenu, (), ())
    WEBTHEME_FORWARD(QPlatformMenuBar *, createPlatformMenuBar, (), ())
    WEBTHEME_FORWARD(QPlatformSystemTrayIcon *, createPlatformSystemTrayIcon, (), ())
    WEBTHEME_FORWARD(Qt::ColorScheme, colorScheme, (), ())
    WEBTHEME_FORWARD(const QPalette *, palette, (Palette type), (type))
    WEBTHEME_FORWARD(const QFont *, font, (Font type), (type))
    WEBTHEME_FORWARD(QVariant, themeHint, (ThemeHint hint), (hint))
    WEBTHEME_FORWARD(QPixmap, standardPixmap, (StandardPixmap sp, const QSizeF &size), (sp, size))
    WEBTHEME_FORWARD(QIcon, fileIcon, (const QFileInfo &fileInfo, QPlatformTheme::IconOptions iconOptions), (fileInfo, iconOptions))
    WEBTHEME_FORWARD(QIconEngine *, createIconEngine, (const QString &iconName), (iconName))
    WEBTHEME_FORWARD(QList<QKeySequence>, keyBindings, (QKeySequence::StandardKey key), (key))
    WEBTHEME_FORWARD(QString, standardButtonText, (int button), (button))
    WEBTHEME_FORWARD(QKeySequence, standardButtonShortcut, (int button), (button))
    WEBTHEME_FORWARD(Qt::ContrastPreference, contrastPreference, (), ())

#undef WEBTHEME_FORWARD

    void showPlatformMenuBar() override
    {
        if (mBase) {
            mBase->showPlatformMenuBar();
        }
    }

    void requestColorScheme(Qt::ColorScheme scheme) override
    {
        if (mBase) {
            mBase->requestColorScheme(scheme);
        }
    }

private:
    QPlatformTheme *mBase;
};

void installTheme()
{
    QPlatformTheme *base = QGuiApplicationPrivate::platform_theme;
    if (!base) {
        // Not created yet
        QTimer::singleShot(0, installTheme);
        return;
    }

    if (!dynamic_cast<WebTheme*>(base)) {
        js_webfd_init();
        QGuiApplicationPrivate::platform_theme = new WebTheme(base);
    }
}

}

Q_COREAPP_STARTUP_FUNCTION(installTheme)

void webFileDialogInstall()
{
    installTheme();
}

extern "C" EMSCRIPTEN_KEEPALIVE void webfd_picked(int id)
{
    QByteArray json(js_webfd_result_len(id) + 1, 0);
    js_webfd_result_take(id, json.data(), json.size());

    QStringList paths;
    for (const auto &p: QJsonDocument::fromJson(json.constData()).array()) {
        paths.append(p.toString());
    }

    QPointer<WebFileDialogHelper> helper = sPending.take(id);
    // Can be called while the app waits in a nested event loop
    QMetaObject::invokeMethod(qApp, [helper, paths]() {
        if (helper) {
            helper->filesPicked(paths);
        }
    }, Qt::QueuedConnection);
}

WebFileDialogHelper::WebFileDialogHelper() : mId(0), mOpen(true)
{
}

WebFileDialogHelper::~WebFileDialogHelper()
{
    sPending.remove(mId);
}

void WebFileDialogHelper::exec()
{
    QEventLoop loop;
    connect(this, &QPlatformDialogHelper::accept, &loop, &QEventLoop::quit);
    connect(this, &QPlatformDialogHelper::reject, &loop, &QEventLoop::quit);
    if (show(Qt::Dialog, Qt::ApplicationModal, nullptr)) {
        loop.exec(QEventLoop::DialogExec);
    }
}

bool WebFileDialogHelper::show(Qt::WindowFlags windowFlags, Qt::WindowModality windowModality, QWindow *parent)
{
    Q_UNUSED(windowFlags)
    Q_UNUSED(windowModality)
    Q_UNUSED(parent)

    auto opt = options();
    if (!opt) {
        return false;
    }

    // The browser cannot give a folder to the virtual file system, so the Qt dialog is used for them
    auto mode = opt->fileMode();
    if (mode == QFileDialogOptions::Directory || mode == QFileDialogOptions::DirectoryOnly ||
            opt->testOption(QFileDialogOptions::ShowDirsOnly)) {
        return false;
    }

    sPending.remove(mId);
    mId = sNextId++;
    mOpen = opt->acceptMode() == QFileDialogOptions::AcceptOpen;

    if (mOpen) {
        sPending.insert(mId, this);
        js_webfd_open(mId, acceptAttribute().toUtf8().constData(),
                      mode == QFileDialogOptions::ExistingFiles ? 1 : 0,
                      opt->windowTitle().toUtf8().constData());
    } else {
        QString dir = QString("/tmp/save-%1").arg(mId);
        QDir().mkpath(dir);
        mSelected = {QUrl::fromLocalFile(dir + "/" + saveFileName())};
        js_webfd_watch_save(dir.toUtf8().constData());

        QMetaObject::invokeMethod(this, [this]() {
            emit fileSelected(mSelected.first());
            emit filesSelected(mSelected);
            emit accept();
        }, Qt::QueuedConnection);
    }

    return true;
}

void WebFileDialogHelper::hide()
{
    sPending.remove(mId);
    js_webfd_close();
}

void WebFileDialogHelper::filesPicked(const QStringList &paths)
{
    if (paths.isEmpty()) {
        emit reject();
        return;
    }

    mSelected.clear();
    for (const auto &p: paths) {
        mSelected.append(QUrl::fromLocalFile(p));
    }

    if (!mSelected.isEmpty()) {
        mDirectory = QUrl::fromLocalFile(QFileInfo(paths.first()).absolutePath());
    }

    if (mSelected.size() == 1) {
        emit fileSelected(mSelected.first());
    }
    emit filesSelected(mSelected);
    emit accept();
}

QString WebFileDialogHelper::saveFileName() const
{
    QString name;
    if (!mSelected.isEmpty()) {
        name = QFileInfo(mSelected.first().toLocalFile()).fileName();
    }
    if (name.isEmpty() && options() && !options()->initiallySelectedFiles().isEmpty()) {
        name = QFileInfo(options()->initiallySelectedFiles().first().toLocalFile()).fileName();
    }
    if (name.isEmpty()) {
        name = "file";
    }

    if (!name.contains('.')) {
        QString suffix = options() ? options()->defaultSuffix() : QString();
        if (suffix.isEmpty()) {
            // The first extension of the selected name filter, as *.xml
            QString filter = selectedNameFilter();
            for (const auto &p: QPlatformFileDialogHelper::cleanFilterList(filter)) {
                if (p.startsWith("*.") && p.indexOf('*', 1) < 0) {
                    suffix = p.mid(2);
                    break;
                }
            }
        }
        if (!suffix.isEmpty()) {
            name += "." + suffix;
        }
    }

    return name;
}

QString WebFileDialogHelper::acceptAttribute() const
{
    if (!options()) {
        return QString();
    }

    QStringList exts;
    for (const auto &filter: options()->nameFilters()) {
        for (const auto &p: QPlatformFileDialogHelper::cleanFilterList(filter)) {
            if (p == "*" || p == "*.*") {
                // Any file
                return QString();
            }
            if (p.startsWith("*.") && p.indexOf('*', 1) < 0) {
                exts.append(p.mid(1));
            }
        }
    }

    exts.removeDuplicates();
    return exts.join(",");
}

bool WebFileDialogHelper::defaultNameFilterDisables() const
{
    return false;
}

void WebFileDialogHelper::setDirectory(const QUrl &directory)
{
    mDirectory = directory;
}

QUrl WebFileDialogHelper::directory() const
{
    return mDirectory;
}

void WebFileDialogHelper::selectFile(const QUrl &filename)
{
    mSelected = {filename};
}

QList<QUrl> WebFileDialogHelper::selectedFiles() const
{
    return mSelected;
}

void WebFileDialogHelper::setFilter()
{
}

void WebFileDialogHelper::selectNameFilter(const QString &filter)
{
    mNameFilter = filter;
}

QString WebFileDialogHelper::selectedNameFilter() const
{
    if (!mNameFilter.isEmpty()) {
        return mNameFilter;
    }
    if (options()) {
        if (!options()->initiallySelectedNameFilter().isEmpty()) {
            return options()->initiallySelectedNameFilter();
        }
        if (!options()->nameFilters().isEmpty()) {
            return options()->nameFilters().first();
        }
    }
    return QString();
}
