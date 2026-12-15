#pragma once
#include <QElapsedTimer>
#include <QDebug>
#include <QByteArray>
#include <QFile>
#include <QString>
#ifdef Q_OS_WIN
#include <QDir>
#endif
#include <array>
#include <algorithm>

// Opt-in, bounded storage; no per-frame logging or allocations.
class PerformanceProbe {
    QElapsedTimer clock;
    std::array<qint64, 120> durations{}, intervals{};
    int count = 0;
    bool sparse = false;
    qint64 previous = -1;
public:
    class Sample {
        PerformanceProbe &probe;
        const char *kind;
        qint64 start = -1;
    public:
        Sample(PerformanceProbe &p, const char *k, bool sparse = false) : probe(p), kind(k) {
            static const bool enabled = qEnvironmentVariableIntValue("DSP_PERF") == 1;
            if (!enabled) return;
            p.sparse = sparse;
            if (!p.clock.isValid()) p.clock.start();
            start = p.clock.nsecsElapsed();
        }
        void cancel() { start = -1; }
        ~Sample() {
            if (start < 0) return;
            auto &p = probe;
            if (p.previous < 0) { p.previous = start; return; }
            p.durations[p.count] = p.clock.nsecsElapsed() - start;
            p.intervals[p.count++] = start - p.previous;
            p.previous = start;
            if (p.count != (p.sparse ? 16 : int(p.durations.size()))) return;
            auto d = p.durations, i = p.intervals;
            const int n = p.count;
            std::sort(d.begin(), d.begin()+n); std::sort(i.begin(), i.begin()+n);
            double sum = 0; for (int j=0; j<n; ++j) sum += i[j];
            QString line;
            {
            QDebug stream(&line);
            stream.nospace().noquote() << "DSP_PERF " << kind << " instance=" << static_cast<const void*>(&p)
                << " samples=" << n << " hz=" << (sum > 0 ? n*1e9 / sum : 0)
                << " work_p50_ms=" << d[(n-1)/2]/1e6 << " work_p99_ms=" << d[(99*n+99)/100-1]/1e6
                << " interval_p99_ms=" << i[(99*n+99)/100-1]/1e6 << " interval_max_ms=" << i[n-1]/1e6;
            }
            const auto path = qEnvironmentVariable("DSP_PERF_FILE");
            if (path.isEmpty()) {
                qInfo().noquote() << line;
            } else {
                const QByteArray bytes = line.trimmed().toUtf8() + '\n';
#ifdef Q_OS_WIN
                // QFile returns forward slashes even for native Windows paths.
                // Compare like for like or every sample block reopens the file.
                if (qEnvironmentVariableIntValue("DSP_PERF_KEEP_OPEN") == 1) {
                    static thread_local QFile persistent;
                    const auto normalized=QDir::fromNativeSeparators(path);
                    if (persistent.fileName() != normalized) {
                        persistent.close();
                        persistent.setFileName(normalized);
                    }
                    if (persistent.isOpen() || persistent.open(QIODevice::WriteOnly | QIODevice::Append)) {
                        if (persistent.write(bytes) != bytes.size() || !persistent.flush()) {
                            qWarning().noquote() << "DSP_PERF_FILE:" << persistent.errorString();
                            persistent.close();
                        }
                        p.count = 0;
                        return;
                    }
                    qWarning().noquote() << "DSP_PERF_FILE persistent open:" << persistent.errorString();
                    // Preserve the old writer if the persistent handle fails.
                }
#endif
                QFile file(path);
                if (file.open(QIODevice::WriteOnly | QIODevice::Append)) {
                    if (file.write(bytes) != bytes.size())
                        qWarning().noquote() << "DSP_PERF_FILE:" << file.errorString();
                } else {
                    qWarning().noquote() << "DSP_PERF_FILE:" << file.errorString();
                }
            }
            p.count = 0;
        }
    };
};
