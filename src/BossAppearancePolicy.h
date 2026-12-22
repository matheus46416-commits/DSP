#pragma once

#include <QString>
#include <optional>

namespace dsp::simulation {

struct BossAppearanceVitals {
    int hp = 0;
    int mp = 0;
};

// Guide-backed enemy encounter vitals. Appearance is zero-based and counts
// prior DSP victories for that species; unknown profiles keep catalog values.
inline std::optional<BossAppearanceVitals> bossAppearanceVitals(const QString &id, int appearance) {
    if (appearance < 0) return std::nullopt;
    if (id == QStringLiteral("Thor")) {
        if (appearance == 0) return BossAppearanceVitals{2000, 3000};
        if (appearance == 1) return BossAppearanceVitals{8000, 3000};
    }
    if (id == QStringLiteral("Dante")) {
        if (appearance == 0) return BossAppearanceVitals{2400, 3000};
        if (appearance == 1) return BossAppearanceVitals{5000, 3000};
    }
    return std::nullopt;
}

} // namespace dsp::simulation
