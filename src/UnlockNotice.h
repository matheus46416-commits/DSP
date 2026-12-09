#pragma once
#include <QtGlobal>
namespace dsp {
inline constexpr qint64 UnlockNoticeDurationMs = 5000;
inline bool unlockNoticeVisible(qint64 elapsed) {
    return elapsed >= 0 && elapsed < UnlockNoticeDurationMs;
}
}
