#pragma once

#include <optional>
#include <string_view>

#include <pl/Config.hpp>

namespace accessplus {

struct Config {
    int version = 2;

    // HUD
    bool showHudCard = true;
    bool highContrast = true;
    double uiScale = 1.10;
    int hudOpacity = 90;
    int themePreset = 0; // 0 purple, 1 cyan, 2 green, 3 amber

    // Reserved, consent-based / visible-only accessibility features.
    bool radarEnabled = false;
    int radarRange = 64;
    bool radarShowDistance = true;

    bool targetHintEnabled = true;
    int targetHintRange = 8;

    bool discoveredOreLabels = true;
};

inline constexpr int kMinRadarRange = 8;
inline constexpr int kMaxRadarRange = 256;
inline constexpr int kMinTargetRange = 2;
inline constexpr int kMaxTargetRange = 16;
inline constexpr double kMinUiScale = 0.75;
inline constexpr double kMaxUiScale = 1.50;
inline constexpr int kMinHudOpacity = 25;
inline constexpr int kMaxHudOpacity = 100;
inline constexpr int kMinThemePreset = 0;
inline constexpr int kMaxThemePreset = 3;

} // namespace accessplus

namespace pl::config {

template <>
struct Schema<accessplus::Config> {
    static constexpr std::string_view title = "AccessPlus";
    static constexpr std::string_view description =
        "Accessibility settings for LeviLauncher Android.";

    static constexpr FieldSchema field(std::string_view name) {
        using accessplus::kMinRadarRange;
        using accessplus::kMaxRadarRange;
        using accessplus::kMinTargetRange;
        using accessplus::kMaxTargetRange;
        using accessplus::kMinUiScale;
        using accessplus::kMaxUiScale;
        using accessplus::kMinHudOpacity;
        using accessplus::kMaxHudOpacity;
        using accessplus::kMinThemePreset;
        using accessplus::kMaxThemePreset;

        if (name == "version") {
            return {"Version", "Configuration format version.",
                    std::nullopt, std::nullopt, true};
        }
        if (name == "showHudCard") {
            return {"HUD • Show status card", "Show the AccessPlus status panel.",
                    std::nullopt, std::nullopt, false};
        }
        if (name == "highContrast") {
            return {"HUD • High contrast", "Use the high-contrast HUD palette.",
                    std::nullopt, std::nullopt, false};
        }
        if (name == "uiScale") {
            return {"HUD • Interface scale", "Scale multiplier for AccessPlus HUD elements.",
                    kMinUiScale, kMaxUiScale, false};
        }
        if (name == "hudOpacity") {
            return {"HUD • Panel opacity (%)", "Adjust the status panel transparency.",
                    kMinHudOpacity, kMaxHudOpacity, false};
        }
        if (name == "themePreset") {
            return {"HUD • Theme (0 purple, 1 cyan, 2 green, 3 amber)",
                    "Select the accent color preset.",
                    kMinThemePreset, kMaxThemePreset, false};
        }
        if (name == "radarEnabled") {
            return {"TEAM • Team compass (reserved)",
                    "Reserved for a future consent-based team locator.",
                    std::nullopt, std::nullopt, false};
        }
        if (name == "radarRange") {
            return {"TEAM • Compass range", "Reserved range setting in blocks.",
                    kMinRadarRange, kMaxRadarRange, false};
        }
        if (name == "radarShowDistance") {
            return {"TEAM • Show distance", "Show distance when a supported team locator is available.",
                    std::nullopt, std::nullopt, false};
        }
        if (name == "targetHintEnabled") {
            return {"VISIBLE TARGET • Visual hint (reserved)",
                    "Reserved for a visible-target accessibility hint only.",
                    std::nullopt, std::nullopt, false};
        }
        if (name == "targetHintRange") {
            return {"VISIBLE TARGET • Hint range",
                    "Reserved range for a future visible-target hint.",
                    kMinTargetRange, kMaxTargetRange, false};
        }
        if (name == "discoveredOreLabels") {
            return {"DISCOVERED ORES • Labels (reserved)",
                    "Reserved for labels on ores already discovered by the player.",
                    std::nullopt, std::nullopt, false};
        }
        return {};
    }
};

} // namespace pl::config
