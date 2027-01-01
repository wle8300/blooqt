#pragma once
#include <array>
#include <cstring>
#include <random>

// Drive two independent Cabin instances at identical logical times, without
// involving render-loop scheduling. Compare the exact records consumed by Qt.
static void testRetained() {
    const auto cached = checked(ui_open());
    const auto full = checked(ui_open());
    require(cached && full && cached != full, "two independent Cabin layouts");
    require(checked(ui_incremental(full, false)) == 1, "force reference layout");

    struct Output {
        std::array<Op, 256> ops{};
        std::array<uint8_t, 4096> text{};
        QStringList labels;
        int count = 0;
        int active = 0;
    } a, b;
    auto work = [&](int index) { return checked(ui_work(cached, index)); };
    auto send = [&](int kind, int x, int y) {
        const int status = checked(ui_input(cached, kind, x, y));
        require(status >= 0 && status == checked(ui_input(full, kind, x, y)), "input status parity");
    };
    auto click = [&](int x, int y) { send(1, x, y); send(3, x, y); };
    std::array<uint32_t, 256> deltas{};
    auto patch = [&](uint64_t id) {
        return checked(ui_step_patch(id, deltas.data(), deltas.size()));
    };
    std::array<uint32_t, 160> indices{};
    std::array<Op, 160> records{};
    auto dialPatch = [&](uint64_t id) {
        return checked(ui_dial_patch(id, indices.data(), indices.size(), records.data(), records.size()));
    };
    auto togglePatch = [&](uint64_t id) {
        return checked(ui_toggle_patch(id,indices.data(),3,records.data(),3));
    };
    enum class Update { Frame, Fan, Dial, Toggle };
    auto compare = [&](int ms, bool motion = true, int width = 1000, int height = 620,
                       Update update = Update::Frame) {
        auto read = [&](uint64_t id, Output& out) {
            require(checked(ui_time(id, ms, motion)) == 1, "set retained test time");
            if (update == Update::Toggle && id == cached) {
                require(checked(ui_patch_kind(id))==3,"sole toggle selects a patch");
                const int n=togglePatch(id);
                require(n>=0 && n<=3,"bounded toggle patch");
                for(int j=0;j<n;++j) {
                    const auto k=indices[j];
                    require(k<uint32_t(out.count) && (!j || k>indices[j-1]) &&
                            k>=checked(ui_scope(id,0,1)) && k<checked(ui_scope(id,0,2)),
                            "toggle changes stay in header");
                    require(out.ops[k].kind==records[j].kind,"toggle preserves record kind");
                    out.ops[k]=records[j];
                }
                require(work(0)==0 && work(1)==4 && work(5)==0,"toggle reuses layout");
            } else if (update == Update::Dial && id == cached) {
                require(checked(ui_patch_kind(id)) == 2, "single driver animation selects dial patch");
                const int n = dialPatch(id);
                require(n > 0 && size_t(n) <= records.size(), "dial patch fits both buffers");
                std::array<bool, 256> seen{};
                const auto begin = checked(ui_scope(id, 1, 1));
                const auto end = checked(ui_scope(id, 1, 2));
                for (int i = 0; i < n; ++i) {
                    const auto index = indices[i];
                    require(index < uint32_t(out.count) && index >= begin && index < end &&
                            !seen[index], "unique patch index inside driver scope");
                    seen[index] = true;
                    require(out.ops[index].kind == records[i].kind, "dial patch preserves topology");
                    out.ops[index] = records[i];
                }
                require(work(0) == 0 && work(1) == 4 && work(2) == 0 && work(5) == 0,
                        "patched dial skips view and layout");
            } else if (update == Update::Fan && id == cached) {
                // Keep the previous host frame. Only the independent reference
                // below is allowed to rebuild its records at this timestamp.
                require(checked(ui_patch_kind(id)) == 1, "single fan animation selects step patch");
                const int n = patch(id);
                require(n >= 0 && n <= 128, "fan patch fits the pair buffer");
                std::array<bool, 256> seen{};
                for (int i = 0; i < n; ++i) {
                    const auto index = deltas[2*i], ink = deltas[2*i+1];
                    require(index < uint32_t(out.count) && !seen[index], "unique fan patch index");
                    seen[index] = true;
                    auto& op = out.ops[index];
                    require(op.kind == 1 && op.ink != ink, "fan patch changes a fill color");
                    op.ink = ink;
                }
                require(work(0) == 0 && work(1) == 4 && work(2) == 0 && work(5) == 0,
                        "patched fan skips view and layout");
            } else {
                out.count = checked(ui_frame(id, width, height, out.ops.data(), out.ops.size(),
                                             out.text.data(), out.text.size()));
            }
            require(out.count > 0 && size_t(out.count) <= out.ops.size(), "Cabin frame capacity");
            out.active = checked(ui_animating(id));
            out.labels.clear();
            for (int i = 0; i < out.count; ++i) {
                const auto& op = out.ops[i];
                if (op.kind != 5) continue;
                require(op.offset >= 0 && op.length >= 0 &&
                        size_t(op.offset) + op.length <= out.text.size(), "Cabin text bounds");
                out.labels << QString::fromUtf8(reinterpret_cast<const char*>(out.text.data()+op.offset),
                                               op.length);
            }
        };
        read(cached, a);
        read(full, b);
        if (a.count != b.count || a.active != b.active || a.labels != b.labels ||
            std::memcmp(a.ops.data(), b.ops.data(), size_t(a.count)*sizeof(Op)) != 0) {
            qCritical() << "Retained layout mismatch at" << ms << "ms" << a.labels << b.labels;
            require(false, "display records, labels and animation parity");
        }
        require(checked(ui_work(full, 5)) == 1, "reference rebuilt the view");
        require(checked(ui_work(full, 1)) == 0 && checked(ui_work(full, 2)) == 4,
                "reference rebuilt all scopes");
        require(work(4) == 4 && work(1) + work(2) == 4, "four disjoint Cabin scopes");
        // The renderer plans both dense dials with a single host query.
        int32_t spans[4]={-1,-1,-1,-1};
        require(checked(ui_layers(cached,64,spans,4))==2,"two dense layers");
        for(int i=0;i<2;++i) {
            require(spans[i*2]==checked(ui_scope(cached,i+1,1)) &&
                    spans[i*2+1]==checked(ui_scope(cached,i+1,2)),"bulk layer bounds");
        }
        int reused = 0;
        for (int i = 0; i < 4; ++i) {
            for (int field = 0; field < 7; ++field)
                require(checked(ui_scope(cached, i, field)) == checked(ui_scope(full, i, field)),
                        "scope key, span and geometry parity");
            reused += checked(ui_scope(cached, i, 7)) == 1.0;
        }
        require(work(1) == reused, "reused scope count");
    };

    compare(0);
    int32_t shortBuf[3]={9,9,9};
    require(checked(ui_layers(cached,64,shortBuf,3))==-1 &&
            shortBuf[0]==9 && shortBuf[1]==9 && shortBuf[2]==9,"short layer buffer is untouched");
    require(checked(ui_layers(cached,1024,shortBuf,3))==0,"high threshold keeps direct geometry");
    require(work(5) == 1 && work(0) == 18 && work(1) == 0 && work(3) == 0, "cold Cabin layout");
    compare(1);
    require(work(5) == 0 && work(0) == 7 && work(1) == 4 && work(3) == 191, "warm Cabin layout");
    send(1, 320, 420);
    compare(2);
    require(work(5) == 0, "press keeps current view");
    send(3, 320, 420);
    compare(3);
    require(work(5) == 1, "action recomposes view");
    auto dialTick = [&](int ms, bool active) {
        compare(ms, true, 1000, 620, Update::Dial);
        require(a.active == int(active), "driver patch completion at the track deadline");
    };
    require(checked(ui_patch_kind(full)) == 0 && dialPatch(full) == -1,
            "full layout cannot issue dial patches");
    require(checked(ui_time(cached, 20, true)) == 1 &&
            checked(ui_dial_patch(cached, indices.data(), 159, records.data(), records.size())) == -1 &&
            checked(ui_dial_patch(cached, indices.data(), indices.size(), records.data(), 159)) == -1,
            "short dial buffers reject the tick before advancing it");
    dialTick(20, true);
    dialTick(57, true);
    compare(93);
    require(work(5) == 0, "animation reuses view");
    require(a.active == 1 && work(0) == 8 && work(1) == 3 && work(3) == 118,
            "driver transition retains the other three scopes");
    dialTick(134, true);
    dialTick(183, false);
    require(checked(ui_patch_kind(cached)) == 0 && dialPatch(cached) == -1,
            "settled driver retires its patch");
    compare(183);
    compare(189);
    require(!a.active && work(1) == 4, "settled driver can be reused");
    click(681, 564);
    compare(200);
    compare(275);
    require(work(1) == 3 && work(3) == 159, "steady fan transition");
    compare(360);
    click(910, 50);
    compare(380);
    require(checked(ui_patch_kind(cached))==0 && togglePatch(cached)==-1,
            "linking unequal temperatures animates both regions");
    compare(470);
    compare(560);
    click(780, 420);
    compare(570);
    compare(660);
    require(a.active == 1 && a.labels.value(3) == "21.5" && a.labels.value(6) == "21.5" &&
            work(1) == 2 && checked(ui_scope(cached, 1, 7)) == 0 &&
            checked(ui_scope(cached, 2, 7)) == 0, "both synced dials update together");
    compare(670, false);
    require(!a.active, "reduced motion settles both dials");
    compare(680, true, 680, 420);
    require(work(5) == 0 && work(1) == 0, "resize invalidates geometry only");
    compare(690, true, 680, 420);
    require(work(1) == 4, "resized layout becomes reusable");
    compare(700);

    auto fanTick = [&](int ms, bool active) {
        compare(ms, true, 1000, 620, Update::Fan);
        require(a.active == int(active), "fan patch completion at the track deadline");
    };
    click(836, 564);
    compare(710);
    require(patch(full) == -1, "full layout cannot issue fan patches");
    require(checked(ui_time(cached, 735, true)) == 1, "advance before short patch retry");
    uint32_t smallPatch[2] = {9, 9};
    require(checked(ui_step_patch(cached, smallPatch, 2)) == -1 &&
            smallPatch[0] == 9 && smallPatch[1] == 9, "short fan patch buffer is untouched");
    fanTick(735, true);
    fanTick(735, true); // Repeating a timestamp must leave all colors unchanged.
    click(451, 564);
    require(patch(cached) == -1, "retarget invalidates the preceding fan patch");
    compare(750);
    fanTick(790, true);
    click(681, 564);
    compare(805);
    fanTick(830, true);
    fanTick(954, true);
    fanTick(955, false);
    require(patch(cached) == -1, "completed fan track retires its patch");
    compare(970);
    compare(980);
    require(!a.active && work(1) == 4, "fresh redraw after fan patches can be reused");

    click(910, 50); // Unlink the dials and let the toggle settle.
    compare(990);
    require(checked(ui_time(cached,1030,true))==1 && !checked(ui_paint_only(cached)),
            "active transition needs immediate feedback");
    indices[0]=55;
    require(checked(ui_toggle_patch(cached,indices.data(),2,records.data(),3))==-1 &&
            checked(ui_toggle_patch(cached,indices.data(),3,records.data(),2))==-1 &&
            indices[0]==55 && togglePatch(full)==-1,"short and full-reference patches refused");
    for(int ms:{1030,1030,1080,1169,1170}) compare(ms,true,1000,620,Update::Toggle);
    require(!a.active && togglePatch(cached)==-1,"toggle retires on completion");
    compare(1170);
    click(320, 420);
    click(605, 564);
    compare(1190);
    require(a.active && checked(ui_scope(cached, 1, 7)) == 0 && checked(ui_scope(cached, 3, 7)) == 0 &&
            checked(ui_patch_kind(cached)) == 0 &&
            dialPatch(cached) == -1 && patch(cached) == -1,
            "concurrent fan and driver transitions require normal rendering");
    compare(1265);
    require(work(2) == 2 && checked(ui_patch_kind(cached)) == 0,
            "both controls continue animating without a partial patch");
    compare(1370);
    require(!a.active, "overlapping transitions finish on the ordinary frame path");

    click(130, 398); // Driver minimum. The accent arc disappears at the final tick.
    compare(1400);
    require(a.active && a.labels.value(3) == "16.0", "driver targets the start of the arc");
    dialTick(1490, true);
    const int beforeMinimum = a.count;
    require(checked(ui_time(cached, 1580, true)) == 1 && dialPatch(cached) == -1,
            "zero sweep needs a new display list");
    compare(1580);
    require(!a.active && a.count == beforeMinimum - 1, "redraw retires the zero-length arc");

    std::mt19937 rng(7);
    const QPoint taps[] = {{320,420}, {910,50}, {680,420}, {220,420},
                           {780,420}, {680,564}, {916,564}, {366,564}};
    int ms = 1580;
    for (int i = 0; i < 1500; ++i) {
        ms += 1 + int(rng()%102);
        if (i%3 == 0) {
            const auto p = taps[rng()%8];
            click(p.x(), p.y());
        } else {
            const int kind = 1 + int(rng()%11);
            const int x = int(rng()%1001);
            const int y = int(rng()%621);
            send(kind, x, y);
        }
        compare(ms, i%20 != 0);
    }
    require(checked(ui_close(cached)) && checked(ui_close(full)), "close both layout instances");
    qInfo() << "Retained Cabin matched full layout for 1500 randomized frames";
}
