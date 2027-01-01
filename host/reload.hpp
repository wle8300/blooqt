#pragma once

#include "app.h"
#include <QtCore/QCryptographicHash>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QMap>
#include <QtCore/QProcess>
#include <QtCore/QTimer>
#include <QtCore/QUuid>
#include <cstdio>
#include <dlfcn.h>
#include <functional>
#include <utility>

// One module per generation. Close its UI handles before destroying it on
// the same thread that loaded it. No Blood pointers cross generations.
class ReloadModule final {
    void* image = nullptr;
    void (*leave)() = nullptr;

public:
    ReloadModule() = default;
    ReloadModule(const ReloadModule&) = delete;
    ReloadModule& operator=(const ReloadModule&) = delete;
    ~ReloadModule()
    {
        if (leave)
            leave();
        if (image)
            dlclose(image);
    }

    decltype(&::ui_incremental) ui_incremental = nullptr;
    decltype(&::ui_dial_patch) ui_dial_patch = nullptr;
    decltype(&::ui_patch_kind) ui_patch_kind = nullptr;
    decltype(&::ui_paint_only) ui_paint_only = nullptr;
    decltype(&::ui_toggle_patch) ui_toggle_patch = nullptr;
    decltype(&::ui_step_patch) ui_step_patch = nullptr;
    decltype(&::ui_layers) ui_layers = nullptr;
    decltype(&::ui_work) ui_work = nullptr;
    decltype(&::ui_scope) ui_scope = nullptr;
    decltype(&::ui_time) ui_time = nullptr;
    decltype(&::ui_animating) ui_animating = nullptr;
    decltype(&::ui_open) ui_open = nullptr;
    decltype(&::ui_close) ui_close = nullptr;
    decltype(&::ui_input) ui_input = nullptr;
    decltype(&::ui_frame) ui_frame = nullptr;
    decltype(&::ui_config) ui_config = nullptr;
    decltype(&::ui_title) ui_title = nullptr;
    decltype(&::ui_snapshot) ui_snapshot = nullptr;
    decltype(&::ui_restore) ui_restore = nullptr;
    decltype(&::ui_abi) ui_abi = nullptr;
    decltype(&::blood_last_trap_code) blood_last_trap_code = nullptr;
    decltype(&::blood_last_trap_msg) blood_last_trap_msg = nullptr;

    bool load(const QString& path)
    {
        if (image || !QDir::isAbsolutePath(path))
            return false;
        image = dlopen(QFile::encodeName(path).constData(), RTLD_LOCAL | RTLD_NOW | RTLD_FIRST);
        if (!image) {
            qWarning("Cannot load module: %s", dlerror());
            return false;
        }
#define BQT_LOOKUP(name) \
        name = reinterpret_cast<decltype(name)>(dlsym(image, #name)); \
        if (!name) { qWarning("Missing export " #name); return false; }
        BQT_LOOKUP(ui_incremental)
        BQT_LOOKUP(ui_work)
        BQT_LOOKUP(ui_scope)
        BQT_LOOKUP(ui_layers)
        BQT_LOOKUP(ui_step_patch)
        BQT_LOOKUP(ui_paint_only)
        BQT_LOOKUP(ui_toggle_patch)
        BQT_LOOKUP(ui_dial_patch)
        BQT_LOOKUP(ui_patch_kind)
        BQT_LOOKUP(ui_time)
        BQT_LOOKUP(ui_animating)
        BQT_LOOKUP(ui_open)
        BQT_LOOKUP(ui_close)
        BQT_LOOKUP(ui_input)
        BQT_LOOKUP(ui_frame)
        BQT_LOOKUP(ui_config)
        BQT_LOOKUP(ui_title)
        BQT_LOOKUP(ui_snapshot)
        BQT_LOOKUP(ui_restore)
        BQT_LOOKUP(ui_abi)
        BQT_LOOKUP(blood_last_trap_code)
        BQT_LOOKUP(blood_last_trap_msg)
#undef BQT_LOOKUP
        leave = reinterpret_cast<decltype(leave)>(dlsym(image, "blood_thread_leave"));
        const int version = ui_abi();
        if (blood_last_trap_code()) {
            const char* message = blood_last_trap_msg();
            qWarning("ABI check trapped: %s", message ? message : "unknown");
            return false;
        }
        if (version != 8)
            qWarning("Expected UI ABI 8, got %d", version);
        return version == 8;
    }
};

class ReloadWatcher final : public QObject {
    using Sources = QMap<QString, QByteArray>;
    QDir project, output;
    QString app, candidate;
    std::function<bool(const QString&)> apply;
    QTimer poll, settle;
    QProcess build;
    Sources known;
    quint64 revision = 0, building = 0;

    static void report(const char* status)
    {
        std::printf("BQT_RELOAD %s\n", status);
        std::fflush(stdout);
    }

    // Re-enumerate names so replacements, deletions and new files all count.
    Sources sources(const QDir& base) const
    {
        Sources result;
        auto add = [&](const QString& path) {
            QFile file(path);
            if (file.open(QIODevice::ReadOnly))
                result.insert(base.relativeFilePath(path), QCryptographicHash::hash(file.readAll(), QCryptographicHash::Sha256));
        };
        const QStringList dirs = {"framework", app == "cabin" ? app : "examples/" + app};
        for (const QString& dir : dirs) {
            QDir folder(base.filePath(dir));
            for (const auto& name : folder.entryList({"*.blood"}, QDir::Files))
                add(folder.filePath(name));
        }
        add(base.filePath("host/entry.blood"));
        add(base.filePath("host/state.blood"));
        return result;
    }

    void scan()
    {
        auto current = sources(project);
        if (current != known) {
            known.swap(current);
            ++revision;
            settle.start(180);
        }
    }

    void start()
    {
        scan();
        if (!candidate.isEmpty() || settle.isActive() || building == revision)
            return;
        building = revision;
        if (!output.mkpath(".")) {
            report("failed");
            return;
        }
        const QString uuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
        candidate = output.absoluteFilePath("reload-" + uuid + ".dylib");
        build.start("/bin/bash", {"./build.sh", app, "--module", candidate});
    }

    void finish(bool ok)
    {
        // An edit can arrive between the last poll and the compiler exiting.
        scan();
        const QByteArray log = build.readAllStandardOutput();
        if (building == revision) {
            if (!ok && !log.isEmpty())
                std::fprintf(stderr, "%s\n", log.right(8192).constData());
            const bool installed = ok && QFileInfo(candidate).isFile() && apply(candidate);
            report(installed ? "installed" : "failed");
        }
        // dlopen retains the mapped image after its unique path is unlinked.
        QFile::remove(candidate);
        candidate.clear();
        if (building != revision && !settle.isActive())
            settle.start(0);
    }

public:
    ReloadWatcher(QString root, QString target, QString cache,
                  std::function<bool(const QString&)> install, QObject* parent)
        : QObject(parent), project(root), output(cache), app(std::move(target)),
          apply(std::move(install))
    {
        build.setWorkingDirectory(project.absolutePath());
        build.setProcessChannelMode(QProcess::MergedChannels);
        connect(&build, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            finish(code == 0 && status == QProcess::NormalExit);
        });
        connect(&build, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                qWarning("Cannot run build: %s", qPrintable(build.errorString()));
                finish(false);
            }
        });
        settle.setSingleShot(true);
        connect(&settle, &QTimer::timeout, this, &ReloadWatcher::start);
        connect(&poll, &QTimer::timeout, this, &ReloadWatcher::scan);
        known = sources(QDir(output.filePath("original")));
        scan();
        poll.start(150);
        report("ready");
    }

    ~ReloadWatcher() override
    {
        build.disconnect(this);
        if (build.state() != QProcess::NotRunning) {
            build.kill();
            build.waitForFinished(1000);
        }
        if (!candidate.isEmpty())
            QFile::remove(candidate);
    }
};
