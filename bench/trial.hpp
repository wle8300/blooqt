#pragma once
#include <QtCore/QByteArray>
#include <QtGui/QImage>
#include <cstdio>
class QQuickWindow;

// Only 7 and 8 are historical measurements. The third module is always an
// untimed build of the current checkout, including any local changes.
inline const char* sourceName(int slot) {
    return slot==7 ? "Phase 7" : slot==8 ? "Phase 8" : "Working tree";
}

// Two extra untimed sequences exercise texture invalidation and reactivation.
struct AuditStep { int deltaMS, x, y; };
inline constexpr AuditStep auditSteps[]={
    {350,320,420},{60,0,0},{35,220,420},{60,0,0},{200,0,0},{0,0,0},
    {350,780,420},{60,0,0},{30,681,564},{70,0,0},{200,0,0},{0,0,0}
};

// The session owns the only render target and reads it after GPU completion.
// The returned pixels remain valid until the next render.
struct Surface {
    double gpuUS=0;
    virtual const QImage& frame() = 0;
    virtual void verify(const QImage&,int phase,int index) = 0;
};

extern "C" __attribute__((visibility("default")))
int bqt_trial(QQuickWindow& win, Surface& surface, int run, int samples,
              FILE* rows, FILE* log, QByteArray& hashes);


// A rejected sample should never bring up a macOS crash dialog.
template<class... Args>
[[noreturn]] inline void reject(const char* msg, Args... args) {
    if constexpr(sizeof...(Args)) std::fprintf(stderr,msg,args...);
    else std::fputs(msg,stderr);
    std::fputc('\n',stderr);
    std::exit(2);
}
