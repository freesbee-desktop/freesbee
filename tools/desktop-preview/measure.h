#pragma once

#include <QElapsedTimer>
#include <QString>

class QQmlApplicationEngine;

// freesbee-desktop-preview --measure <file>: times startup by phase, then, once the
// first frame is on screen and the desktop has settled, writes memory use and
// object counts to <file> as JSON and quits. One run is one sample;
// tools/perf/perf.py runs it several times and keeps the median.
namespace Measure {

// Starts the clock. Call it first thing in main().
void start();

// Marks the end of a startup phase, in milliseconds since start().
void mark(const char *phase);

// Waits for the first frame, then writes the report to `file` and quits.
void finish(QQmlApplicationEngine &engine, const QString &file);

} // namespace Measure
