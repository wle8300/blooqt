#pragma once
#include <QtCore/QAbstractAnimation>
#include <QtCore/QElapsedTimer>
#include <functional>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#endif

// Drive Blood's timeline from Qt's animation clock only while it has work.
// A monotonic clock also covers interruptions between display ticks.
class MotionClock final : public QAbstractAnimation {
    QElapsedTimer uptime;
    std::function<void()> tick;
    void updateCurrentTime(int time) override {
        if(time>0) tick();
    }
public:
    explicit MotionClock(std::function<void()> callback):tick(std::move(callback)) { uptime.start(); }
    int duration() const override { return -1; }
    double milliseconds() const { return uptime.nsecsElapsed()/1.e6; }
    void request(bool needed) {
        if(needed && state()!=Running) start();
        if(!needed && state()==Running) stop();
    }
};

inline bool motionEnabled() {
    if(qEnvironmentVariableIsSet("BQT_REDUCED_MOTION"))
        return qEnvironmentVariableIntValue("BQT_REDUCED_MOTION")==0;
#ifdef __APPLE__
    return !CFPreferencesGetAppBooleanValue(CFSTR("reduceMotion"),CFSTR("com.apple.universalaccess"),nullptr);
#else
    return true;
#endif
}
