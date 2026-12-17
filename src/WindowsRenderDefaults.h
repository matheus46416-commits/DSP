#pragma once
#include <QtGlobal>
#include <QByteArray>

namespace dsp {
// Only the production Windows daemon applies these defaults. Explicit
// environment settings (including 0) remain available for diagnostics.
inline void applyWindowsRenderDefaults() {
#ifdef Q_OS_WIN
    for (const char *name : {
            "DSP_SHARED_DESKTOP",
            "DSP_WINDOWS_LAYERED_INDEPENDENT", "DSP_WINDOWS_INDEPENDENT_PBO",
            "DSP_RASTER_HUD", "DSP_CENTRAL_RENDER_TICK", "DSP_PERF_KEEP_OPEN"}) {
        if (!qEnvironmentVariableIsSet(name))
            qputenv(name, QByteArrayLiteral("1"));
    }
#endif
}
} // namespace dsp
