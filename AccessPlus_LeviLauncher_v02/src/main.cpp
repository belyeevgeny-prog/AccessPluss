#include "Config.hpp"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <pl/Mod.hpp>
#include <pl/ModMenu.hpp>

namespace {

using accessplus::Config;

constexpr std::string_view kModuleId = "accessplus.main";
constexpr std::string_view kOpenButtonId = "accessplus.open_menu";

bool parseBool(std::string_view value, bool fallback) {
    if (value == "true" || value == "1" || value == "on" || value == "enabled") {
        return true;
    }
    if (value == "false" || value == "0" || value == "off" || value == "disabled") {
        return false;
    }
    return fallback;
}

int parseInt(std::string_view value, int fallback) {
    std::string text(value);
    char* end = nullptr;
    errno = 0;
    const long parsed = std::strtol(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE ||
        parsed < -2147483647L || parsed > 2147483647L) {
        return fallback;
    }
    return static_cast<int>(parsed);
}

double parseDouble(std::string_view value, double fallback) {
    std::string text(value);
    char* end = nullptr;
    errno = 0;
    const double parsed = std::strtod(text.c_str(), &end);
    if (end == text.c_str() || *end != '\0' || errno == ERANGE ||
        !std::isfinite(parsed)) {
        return fallback;
    }
    return parsed;
}

void normalize(Config& config) {
    const Config defaults{};
    config.version = defaults.version;
    config.radarRange = std::clamp(
        config.radarRange, accessplus::kMinRadarRange, accessplus::kMaxRadarRange);
    config.targetHintRange = std::clamp(
        config.targetHintRange, accessplus::kMinTargetRange, accessplus::kMaxTargetRange);
    config.uiScale = std::clamp(
        config.uiScale, accessplus::kMinUiScale, accessplus::kMaxUiScale);
    config.hudOpacity = std::clamp(
        config.hudOpacity, accessplus::kMinHudOpacity, accessplus::kMaxHudOpacity);
    config.themePreset = std::clamp(
        config.themePreset, accessplus::kMinThemePreset, accessplus::kMaxThemePreset);
}

std::string boolValue(bool value) {
    return value ? "true" : "false";
}

class AccessPlusMod {
public:
    static AccessPlusMod& instance() {
        static AccessPlusMod mod;
        return mod;
    }

    AccessPlusMod() : mSelf(*ll::mod::NativeMod::current()) {}

    ll::mod::NativeMod& getSelf() const { return mSelf; }

    bool load() {
        std::lock_guard<std::mutex> lock(mMutex);
        mConfig.emplace();

        if (!mConfig->load()) {
            getSelf().getLogger().error("AccessPlus: config load failed");
            mConfig.reset();
            return false;
        }

        normalize(mConfig->value());

        if (!mConfig->save()) {
            getSelf().getLogger().error("AccessPlus: normalized config save failed");
            mConfig.reset();
            return false;
        }

        getSelf().getLogger().info(
            "AccessPlus config loaded: {}", mConfig->configPath().string());
        return true;
    }

    bool enable() {
        const Config snapshot = configSnapshot();

        const bool moduleOk =
            pl::modmenu::ModuleBuilder(std::string(kModuleId), "AccessPlus — Accessibility")
                .modId(getSelf().getId())
                .description(
                    "Крупный HUD, высокая контрастность и настройки доступности. "
                    "Игровые сканеры и наведение не включены.")
                .defaultEnabled(true)
                .onToggle(onModuleToggle)
                .config("showHudCard", "HUD • Показывать карточку",
                        pl::modmenu::ConfigType::Toggle, boolValue(snapshot.showHudCard))
                .config("highContrast", "HUD • Высокая контрастность",
                        pl::modmenu::ConfigType::Toggle, boolValue(snapshot.highContrast))
                .config("uiScale", "HUD • Масштаб интерфейса",
                        pl::modmenu::ConfigType::SliderFloat,
                        std::to_string(snapshot.uiScale),
                        std::to_string(accessplus::kMinUiScale),
                        std::to_string(accessplus::kMaxUiScale))
                .config("hudOpacity", "HUD • Прозрачность панели (%)",
                        pl::modmenu::ConfigType::SliderInt,
                        std::to_string(snapshot.hudOpacity),
                        std::to_string(accessplus::kMinHudOpacity),
                        std::to_string(accessplus::kMaxHudOpacity))
                .config("themePreset", "HUD • Тема (0 фиолетовая, 1 голубая, 2 зелёная, 3 янтарная)",
                        pl::modmenu::ConfigType::SliderInt,
                        std::to_string(snapshot.themePreset),
                        std::to_string(accessplus::kMinThemePreset),
                        std::to_string(accessplus::kMaxThemePreset))
                .config("radarEnabled", "TEAM • Компас команды (зарезервировано)",
                        pl::modmenu::ConfigType::Toggle, boolValue(snapshot.radarEnabled))
                .config("radarRange", "TEAM • Дальность компаса",
                        pl::modmenu::ConfigType::SliderInt,
                        std::to_string(snapshot.radarRange),
                        std::to_string(accessplus::kMinRadarRange),
                        std::to_string(accessplus::kMaxRadarRange))
                .config("radarShowDistance", "TEAM • Показывать расстояние",
                        pl::modmenu::ConfigType::Toggle,
                        boolValue(snapshot.radarShowDistance))
                .config("targetHintEnabled", "VISIBLE TARGET • Подсказка (зарезервировано)",
                        pl::modmenu::ConfigType::Toggle,
                        boolValue(snapshot.targetHintEnabled))
                .config("targetHintRange", "VISIBLE TARGET • Дальность подсказки",
                        pl::modmenu::ConfigType::SliderInt,
                        std::to_string(snapshot.targetHintRange),
                        std::to_string(accessplus::kMinTargetRange),
                        std::to_string(accessplus::kMaxTargetRange))
                .config("discoveredOreLabels", "DISCOVERED ORES • Метки найденных руд (зарезервировано)",
                        pl::modmenu::ConfigType::Toggle,
                        boolValue(snapshot.discoveredOreLabels))
                .onConfigChanged(onConfigChanged)
                .registerModule();

        if (!moduleOk) {
            getSelf().getLogger().error("AccessPlus: Mod Menu registration failed");
            return false;
        }

        const bool buttonOk =
            pl::modmenu::ButtonBuilder(std::string(kOpenButtonId), "AccessPlus menu")
                .moduleId(std::string(kModuleId))
                .modId(getSelf().getId())
                .label("AP")
                .behavior(pl::modmenu::ButtonBehavior::Click)
                .stylePreset(pl::modmenu::ButtonStylePreset::Accent)
                .onEvent(onButtonEvent)
                .registerButton();

        if (!buttonOk) {
            pl::modmenu::unregisterModule(kModuleId);
            getSelf().getLogger().error("AccessPlus: HUD button registration failed");
            return false;
        }

        refreshHud(snapshot);
        getSelf().getLogger().info("AccessPlus enabled; HUD menu button registered");
        return true;
    }

    bool disable() {
        pl::modmenu::unregisterButton(kOpenButtonId);
        pl::modmenu::submitDrawCommands(kModuleId, {});
        pl::modmenu::unregisterModule(kModuleId);
        getSelf().getLogger().info("AccessPlus disabled");
        return true;
    }

    bool unload() {
        pl::modmenu::unregisterButton(kOpenButtonId);
        pl::modmenu::submitDrawCommands(kModuleId, {});
        std::lock_guard<std::mutex> lock(mMutex);
        mConfig.reset();
        getSelf().getLogger().info("AccessPlus unloaded");
        return true;
    }

private:
    Config configSnapshot() {
        std::lock_guard<std::mutex> lock(mMutex);
        if (!mConfig) return Config{};
        Config copy = mConfig->value();
        normalize(copy);
        return copy;
    }

    static void onModuleToggle(std::string_view moduleId, bool enabled) {
        instance().handleModuleToggle(moduleId, enabled);
    }

    static void onConfigChanged(std::string_view moduleId,
                                std::string_view key,
                                std::string_view value) {
        instance().handleConfigChanged(moduleId, key, value);
    }

    static void onButtonEvent(std::string_view buttonId,
                              pl::modmenu::ButtonEvent event,
                              float /*value*/) {
        if (buttonId == kOpenButtonId && event == pl::modmenu::ButtonEvent::Click) {
            pl::modmenu::requestOpenMenu();
        }
    }

    void handleModuleToggle(std::string_view moduleId, bool enabled) {
        if (moduleId != kModuleId) return;
        if (!enabled) {
            pl::modmenu::submitDrawCommands(kModuleId, {});
            return;
        }
        refreshHud(configSnapshot());
    }

    void handleConfigChanged(std::string_view moduleId,
                             std::string_view key,
                             std::string_view value) {
        if (moduleId != kModuleId || key.empty()) return;

        Config snapshot;
        {
            std::lock_guard<std::mutex> lock(mMutex);
            if (!mConfig) return;

            Config& config = mConfig->value();

            if (key == "showHudCard") {
                config.showHudCard = parseBool(value, config.showHudCard);
            } else if (key == "highContrast") {
                config.highContrast = parseBool(value, config.highContrast);
            } else if (key == "uiScale") {
                config.uiScale = parseDouble(value, config.uiScale);
            } else if (key == "hudOpacity") {
                config.hudOpacity = parseInt(value, config.hudOpacity);
            } else if (key == "themePreset") {
                config.themePreset = parseInt(value, config.themePreset);
            } else if (key == "radarEnabled") {
                config.radarEnabled = parseBool(value, config.radarEnabled);
            } else if (key == "radarRange") {
                config.radarRange = parseInt(value, config.radarRange);
            } else if (key == "radarShowDistance") {
                config.radarShowDistance = parseBool(value, config.radarShowDistance);
            } else if (key == "targetHintEnabled") {
                config.targetHintEnabled = parseBool(value, config.targetHintEnabled);
            } else if (key == "targetHintRange") {
                config.targetHintRange = parseInt(value, config.targetHintRange);
            } else if (key == "discoveredOreLabels") {
                config.discoveredOreLabels = parseBool(value, config.discoveredOreLabels);
            } else {
                return;
            }

            normalize(config);

            if (!mConfig->save()) {
                getSelf().getLogger().warn("AccessPlus: failed to save config key {}", key);
            }

            snapshot = config;
        }

        refreshHud(snapshot);
    }

    void refreshHud(const Config& config) {
        if (!config.showHudCard) {
            pl::modmenu::submitDrawCommands(kModuleId, {});
            return;
        }

        const auto surface = pl::modmenu::getHudSurfaceSize();
        if (surface.width <= 0.0f || surface.height <= 0.0f) {
            return;
        }

        const float scale = static_cast<float>(config.uiScale);
        const float margin = 18.0f * scale;
        const float width = 270.0f * scale;
        const float height = 58.0f * scale;
        const float x = std::max(margin, surface.width - width - margin);
        const float y = margin;

        const auto alphaFromPercent = [](int percent) -> std::uint32_t {
            return static_cast<std::uint32_t>(
                std::clamp(percent, 0, 100) * 255 / 100) << 24;
        };
        const std::uint32_t panelAlpha = alphaFromPercent(config.hudOpacity);
        const std::uint32_t panelRgb =
            config.highContrast ? 0x00100B1CU : 0x00181420U;
        const std::uint32_t panelColor = panelAlpha | panelRgb;

        static constexpr std::uint32_t kAccents[] = {
            0xFFB78CFFU, // purple
            0xFF70D8FFU, // cyan
            0xFF75E6A5U, // green
            0xFFFFC36EU  // amber
        };
        const std::uint32_t accentColor =
            kAccents[static_cast<std::size_t>(config.themePreset)];
        const std::uint32_t textColor = 0xFFFFFFFFU;

        std::vector<pl::modmenu::DrawCommand> commands;
        commands.push_back({
            .type = pl::modmenu::DrawCommandType::RectFilled,
            .x = x, .y = y, .w = width, .h = height,
            .color = panelColor
        });
        commands.push_back({
            .type = pl::modmenu::DrawCommandType::Rect,
            .x = x, .y = y, .w = width, .h = height,
            .color = accentColor, .size = 2.0f * scale
        });
        commands.push_back({
            .type = pl::modmenu::DrawCommandType::Text,
            .x = x + 12.0f * scale,
            .y = y + 9.0f * scale,
            .color = accentColor,
            .size = 17.0f * scale,
            .text = "ACCESSPLUS  •  ACCESSIBILITY"
        });
        commands.push_back({
            .type = pl::modmenu::DrawCommandType::Text,
            .x = x + 12.0f * scale,
            .y = y + 32.0f * scale,
            .color = textColor,
            .size = 12.0f * scale,
            .text = "HUD READY  |  MENU: AP"
        });

        pl::modmenu::submitDrawCommands(kModuleId, commands);
    }

    ll::mod::NativeMod& mSelf;
    std::mutex mMutex;
    std::optional<pl::config::ConfigFile<Config>> mConfig;
};

} // namespace

PL_REGISTER_MOD(AccessPlusMod, AccessPlusMod::instance())
