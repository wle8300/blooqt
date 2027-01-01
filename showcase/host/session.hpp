#pragma once
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QSaveFile>
#include <QtCore/QStandardPaths>

// Save only the application models. No rendering state, input buffers or code.
// Use a bounded, self-contained local data file and atomically replace it on quit.
namespace ShowcaseSession {
constexpr int limit=2*1024*1024;
inline QString fileName() {
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)+"/bloodqt-workspace-07.json";
}
inline bool save(uint64_t id,const QString& path=fileName()) {
    QSaveFile f(path);
    if(!QDir().mkpath(QFileInfo(path).absolutePath()) || !f.open(QIODevice::WriteOnly)) {
        qWarning()<<"Unable to open workspace"; return false;
    }
    QByteArray bytes(limit,Qt::Uninitialized);
    int n=ui_snapshot(id,reinterpret_cast<uint8_t*>(bytes.data()),bytes.size());
    if(n<=0 || n>limit || blood_last_trap_code() || f.write(bytes.constData(),n)!=n || !f.commit()) {
        qWarning()<<"Workspace not saved"; return false;
    }
    return true;
}
inline bool load(uint64_t id,const QString& path=fileName()) {
    QFile f(path);
    if(!f.open(QIODevice::ReadOnly) || f.size()<=0 || f.size()>limit)return false;
    const auto bytes=f.read(limit+1);
    auto data=reinterpret_cast<const uint8_t*>(bytes.constData());
    if(bytes.size()>limit || ui_restore(id,data,bytes.size())!=1 || blood_last_trap_code()) {
        qWarning()<<"Skipped an incompatible workspace"; return false;
    }
    // The launchpad is the default on every launch, even when quitting in solo view.
    return ui_navigate(id,0)==0;
}
}
