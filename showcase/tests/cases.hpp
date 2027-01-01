#pragma once
#include <QtCore/QPoint>
struct Demo { const char *name; QPoint tap; };
static const Demo demos[] = {
    {"Cabin climate", {603,585}},
    {"Signal Studio", {1024,264}},
    {"Lap telemetry", {1000,136}},
    {"Mixing desk", {944,662}},
    {"Easing explorer", {915,663}},
    {"Color mixer", {1030,142}},
    {"Pixel editor", {546,154}},
    {"Type specimen", {795,134}},
    {"Pattern press", {952,214}},
    {"Print proof", {1030,249}},
    {"Solar home", {910,644}},
    {"Room lighting", {295,668}},
    {"Greenhouse", {620,666}},
    {"Parcel dispatch", {196,648}},
    {"Sprint Board", {970,657}},
    {"Daybreak Coffee", {137,401}},
    {"Coast Rail", {298,647}},
    {"After Dark Cinema", {240,262}},
    {"Courtside", {290,542}},
    {"Pantry", {422,640}},
};
static_assert(sizeof demos/sizeof *demos==20);

static QPoint tile(int i) { return {161+266*(i/5),qRound(225+107.8*(i%5))}; }

// Subsequent actions are measured in the app's own logical coordinate space.
static const QList<QPoint> workflows[] = {
    {{558,40},{950,290},{710,40},{904,327}}, // Cabin
    {{536,42},{412,42},{286,305}},            // Scope
    {{813,392},{720,510}},                    // Lap
    {{950,456},{944,578}},                    // Mixer
    {{378,51},{408,242}},                     // Easing
    {{928,50},{735,135}},                     // Color mixer
    {{582,29},{670,29}},                      // Pixels
    {{1018,425}},                             // Type
    {{944,224},{161,164}},                    // Print
    {{450,35},{153,34}},                      // Frame
    {{1010,121},{620,51}},                    // Energy
    {{558,220},{1000,431}},                   // Lighting
    {{315,566},{620,582}},                    // Plants
    {{560,576},{922,575}},                    // Sorting
    {{1050,275},{940,344}},                   // Kanban
    {{480,385},{464,583},{885,587},{347,315},{325,582}},
    {{959,295},{854,577},{947,438},{937,578}},
    {{880,586},{610,248},{930,588}},
    {{993,379},{874,39},{1039,44}},
    {{807,581},{864,581},{364,50}}
};
static_assert(sizeof workflows/sizeof *workflows==20);
