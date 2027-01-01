// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <fmt/format.h>
#include "common/fs/fs.h"
#include "common/fs/path_util.h"
#include "qt_common/abstract/frontend.h"
#include "qt_common/util/path.h"

namespace QtCommon::Path {

namespace {
// lupdate and the language files have this file's tr() calls under "QtCommon::Path":
// translate them there.
QString tr(const char* text) {
    return QCoreApplication::translate("QtCommon::Path", text);
}
} // namespace

// Qt's default xdg-open can launch *inside* a Toolbox/Podman container,
// where no graphical file manager is installed. Prefer the host desktop's
// already-running XDG portal when inside a container, then use Qt normally.
// On desktop platforms this is the same normal Qt folder opener.
bool OpenDirectory(const std::filesystem::path& path, QObject* parent) {
    (void)parent;
    const QString local_path =
        QString::fromStdString(Common::FS::PathToUTF8String(path));
    const QFileInfo folder(local_path);
    if (!folder.isDir()) {
        QtCommon::Frontend::Warning(
            tr("Error Opening Folder"),
            tr("Directory does not exist: %1").arg(local_path));
        return false;
    }
    const QUrl url = QUrl::fromLocalFile(folder.absoluteFilePath());
#if defined(Q_OS_LINUX)
    const bool containerized =
        QFileInfo::exists(QStringLiteral("/run/.containerenv")) ||
        QFileInfo::exists(QStringLiteral("/.dockerenv")) ||
        qEnvironmentVariableIsSet("container");
    if (containerized) {
        // The host KDE portal is reachable through the shared session bus.
        // No shell or file-name interpolation; spaces and Unicode are safe.
        const QString gdbus = QStandardPaths::findExecutable(QStringLiteral("gdbus"));
        if (!gdbus.isEmpty()) {
            QProcess portal;
            portal.start(gdbus,
                QStringList{QStringLiteral("call"),
                            QStringLiteral("--session"),
                            QStringLiteral("--dest"),
                            QStringLiteral("org.freedesktop.portal.Desktop"),
                            QStringLiteral("--object-path"),
                            QStringLiteral("/org/freedesktop/portal/desktop"),
                            QStringLiteral("--method"),
                            QStringLiteral("org.freedesktop.portal.OpenURI.OpenURI"),
                            QString(), url.toString(QUrl::FullyEncoded),
                            QStringLiteral("{}")});
            const bool started = portal.waitForStarted(1500);
            const bool finished = started && portal.waitForFinished(3000);
            if (finished && portal.exitStatus() == QProcess::NormalExit &&
                portal.exitCode() == 0) {
                return true;
            }
            if (portal.state() != QProcess::NotRunning) {
                portal.kill();
                portal.waitForFinished(500);
            }
        }
    }
#endif
    if (QDesktopServices::openUrl(url))
        return true;
    QtCommon::Frontend::Warning(
        tr("Unable to Open Folder"),
        tr("No desktop file manager could be launched. Open this folder in your "
           "file manager manually: %1").arg(local_path));
    return false;
}

bool OpenShaderCache(u64 program_id, QObject* parent) {
    const auto shader_cache_dir = Common::FS::GetEdenPath(Common::FS::EdenPath::ShaderDir);
    const auto shader_cache_folder_path{shader_cache_dir / fmt::format("{:016x}", program_id)};
    if (!Common::FS::CreateDirs(shader_cache_folder_path)) {
        QtCommon::Frontend::Warning(tr("Error Opening Shader Cache"),
                                    tr("Failed to create or open shader cache for this title, "
                                       "ensure your app data directory has write permissions."));
        return false;
    }
    return OpenDirectory(shader_cache_folder_path, parent);
}

} // namespace QtCommon::Path
