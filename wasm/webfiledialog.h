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

#ifndef WEBFILEDIALOG_H
#define WEBFILEDIALOG_H

#include <qpa/qplatformdialoghelper.h>
#include <qpa/qplatformtheme.h>

/*
 * File dialogs for the browser. In the browser the Qt file dialogs only see the
 * virtual file system of the page, so the files saved there are lost and files
 * on the device cannot be opened. This is the native file dialog of the page,
 * used by QFileDialog and by FileDialog in QML:
 *
 * - Open: the file picker of the browser. The chosen files are copied to /tmp
 *   and the dialog returns their paths.
 * - Save: the dialog returns a path in a new folder in /tmp. The file that is
 *   written there is then downloaded, or on touch devices offered to share or
 *   download.
 *
 * Folder dialogs keep the Qt dialogs.
 */
class WebFileDialogHelper : public QPlatformFileDialogHelper
{
    Q_OBJECT

public:
    WebFileDialogHelper();
    ~WebFileDialogHelper();

    void exec() override;
    bool show(Qt::WindowFlags windowFlags, Qt::WindowModality windowModality, QWindow *parent) override;
    void hide() override;

    bool defaultNameFilterDisables() const override;
    void setDirectory(const QUrl &directory) override;
    QUrl directory() const override;
    void selectFile(const QUrl &filename) override;
    QList<QUrl> selectedFiles() const override;
    void setFilter() override;
    void selectNameFilter(const QString &filter) override;
    QString selectedNameFilter() const override;

    // Called from the page when the picker is done. Paths empty when cancelled.
    void filesPicked(const QStringList &paths);

private:
    QString saveFileName() const;
    QString acceptAttribute() const;

    int mId;
    bool mOpen;
    QUrl mDirectory;
    QList<QUrl> mSelected;
    QString mNameFilter;
};

void webFileDialogInstall();

#endif // WEBFILEDIALOG_H
