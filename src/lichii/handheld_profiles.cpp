// SPDX-FileCopyrightText: Copyright 2026 Lichii Odin contributors
// SPDX-License-Identifier: GPL-3.0-or-later
#include "handheld_profiles.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <limits>
#include <vector>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSaveFile>
#include <QSettings>
#include <QStringList>

#include "common/settings.h"
#include "common/fs/path_util.h"

namespace {
bool suppress_profiles_after_reset = false;

QString ReadSmall(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024)
        return {};
    QString content = QString::fromUtf8(file.readAll());
    content.replace(QChar::Null, QChar(u' '));
    return content.trimmed();
}

QJsonObject ReadJson(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 1024 * 1024)
        return {};
    QJsonParseError err;
    const auto doc = QJsonDocument::fromJson(file.readAll(), &err);
    return err.error == QJsonParseError::NoError && doc.isObject() ? doc.object() : QJsonObject{};
}

QSettings Preferences() {
    return QSettings(QDir::homePath() + QStringLiteral("/.config/lichii/handheld-profiles.ini"),
                     QSettings::IniFormat);
}

QString UserPresetFile(const QString& profile_id) {
    static const QRegularExpression safe(QStringLiteral(R"(^[a-z0-9-]+$)"));
    if (!safe.match(profile_id).hasMatch())
        return {};
    return QDir::homePath() + QStringLiteral("/.config/lichii/handheld-presets/") +
           profile_id + QStringLiteral(".json");
}

QStringList AllowedSettingNames() {
    // Never collect Steam credentials, user data, paths, keys, save-game state or
    // controller button maps. These are explicit emulator performance settings.
    return {QStringLiteral("use_multi_core"),
            QStringLiteral("use_speed_limit"),
            QStringLiteral("fps_limit"),
            QStringLiteral("backend"),
            QStringLiteral("vulkan_device"),
            QStringLiteral("resolution_setup"),
            QStringLiteral("scaling_filter"),
            QStringLiteral("gpu_accuracy"),
            QStringLiteral("nvdec_emulation"),
            QStringLiteral("use_asynchronous_gpu_emulation"),
            QStringLiteral("use_asynchronous_shaders"),
            QStringLiteral("async_presentation"),
            QStringLiteral("use_disk_shader_cache"),
            QStringLiteral("use_vulkan_driver_pipeline_cache")};
}

double RamGigabytes() {
#ifdef Q_OS_LINUX
    static const QRegularExpression re(QStringLiteral(R"((?m)^MemTotal:\s*(\d+)\s+kB)"));
    const auto match = re.match(ReadSmall(QStringLiteral("/proc/meminfo")));
    if (match.hasMatch()) {
        bool ok = false;
        const auto kib = match.captured(1).toDouble(&ok);
        if (ok)
            return kib / 1024.0 / 1024.0;
    }
#endif
    return 0.0;
}

QJsonObject FindModel() {
    const auto catalog = ReadJson(QStringLiteral(":/handheld/catalog.json"));
    if (catalog.value(QStringLiteral("schema_version")).toInt() != 1)
        return QJsonObject{{QStringLiteral("status"), QStringLiteral("catalog-unavailable")}};

    QString machine;
#ifdef Q_OS_LINUX
    machine = ReadSmall(QStringLiteral("/sys/devices/soc0/machine"));
    if (machine.isEmpty())
        machine = ReadSmall(QStringLiteral("/proc/device-tree/model"));
#endif
    QString probe = machine;
#ifdef Q_OS_LINUX
    const QDir input(QStringLiteral("/sys/class/input"));
    for (const QString& name : input.entryList(QStringList{QStringLiteral("event*")},
                                               QDir::AllDirs | QDir::System | QDir::NoDotAndDotDot)) {
        probe += QChar(u'\n') + ReadSmall(input.filePath(name + QStringLiteral("/device/name")));
    }
#endif
    const double ram = RamGigabytes();
    QJsonObject best_device, best_chipset;
    int best_match_length = 0;
    bool tied = false;
    for (const auto& chipset_value : catalog.value(QStringLiteral("chipsets")).toArray()) {
        const auto chipset = chipset_value.toObject();
        for (const auto& handheld_value : chipset.value(QStringLiteral("handhelds")).toArray()) {
            const auto handheld = handheld_value.toObject();
            int local_best = 0;
            for (const auto& alias_value : handheld.value(QStringLiteral("aliases")).toArray()) {
                const QString alias = alias_value.toString();
                if (alias.size() >= 6 && probe.contains(alias, Qt::CaseInsensitive))
                    local_best = std::max(local_best, static_cast<int>(alias.size()));
            }
            if (local_best > best_match_length) {
                best_device = handheld;
                best_chipset = chipset;
                best_match_length = local_best;
                tied = false;
            } else if (local_best > 0 && local_best == best_match_length &&
                       handheld.value(QStringLiteral("id")).toString() !=
                           best_device.value(QStringLiteral("id")).toString()) {
                tied = true;
            }
        }
    }
    if (best_match_length == 0 || tied)
        return QJsonObject{{QStringLiteral("status"),
                             tied ? QStringLiteral("ambiguous-family")
                                  : QStringLiteral("unknown-handheld")},
                           {QStringLiteral("probe_source"), machine}};

    // The same Odin 2 input name can be reused by Portal/Mini. Without a
    // family-specific machine identifier we refuse to assume ordinary Odin 2.
    if (best_device.value(QStringLiteral("id")).toString() ==
            QStringLiteral("ayn-odin-2") &&
        !machine.contains(QStringLiteral("Odin 2"), Qt::CaseInsensitive) &&
        !machine.contains(QStringLiteral("Odin2"), Qt::CaseInsensitive)) {
        return QJsonObject{{QStringLiteral("status"), QStringLiteral("ambiguous-odin2-family")},
                           {QStringLiteral("probe_source"), machine}};
    }

    QJsonObject selected_model;
    double closest = std::numeric_limits<double>::max();
    bool equally_close = false;
    for (const auto& model_value : best_device.value(QStringLiteral("models")).toArray()) {
        const auto model = model_value.toObject();
        const double diff = std::abs(model.value(QStringLiteral("ram_gib")).toDouble() - ram);
        if (diff + 0.05 < closest) {
            selected_model = model;
            closest = diff;
            equally_close = false;
        } else if (std::abs(diff - closest) <= 0.05) {
            equally_close = true;
        }
    }
    const bool variant_verified = ram > 0.0 && closest < 2.0 && !equally_close &&
                                  !selected_model.isEmpty();
    const QString family = best_device.value(QStringLiteral("id")).toString();
    const QString profile = variant_verified
        ? family + QStringLiteral("-") + selected_model.value(QStringLiteral("id")).toString()
        : QString{};
    const QString path = UserPresetFile(profile);
    return QJsonObject{
        {QStringLiteral("status"), variant_verified
             ? QStringLiteral("exact-variant") : QStringLiteral("family-only")},
        {QStringLiteral("manufacturer"), best_device.value(QStringLiteral("manufacturer")).toString()},
        {QStringLiteral("chipset"), best_chipset.value(QStringLiteral("name")).toString()},
        {QStringLiteral("handheld"), best_device.value(QStringLiteral("handheld")).toString()},
        {QStringLiteral("model"), variant_verified
             ? selected_model.value(QStringLiteral("name")).toString() : QStringLiteral("Uncertain")},
        {QStringLiteral("profile_id"), profile},
        {QStringLiteral("ram_observed_gib"), ram},
        {QStringLiteral("user_preset_exists"), !path.isEmpty() && QFileInfo::exists(path)},
        {QStringLiteral("probe_source"), machine}};
}

} // namespace

namespace HandheldProfiles {
QJsonObject Detect() {
    auto match = FindModel();
    QSettings prefs = Preferences();
    match[QStringLiteral("last_applied_profile")] =
        prefs.value(QStringLiteral("last_applied_profile")).toString();
    match[QStringLiteral("stock_reset_pending")] =
        prefs.value(QStringLiteral("pending_after_reset"), false).toBool();
    return match;
}

QString Format(const QJsonObject& info) {
    QStringList lines{QStringLiteral("HANDHELD PROFILE DATABASE"),
        QStringLiteral("Detection: ") + info.value(QStringLiteral("status")).toString()};
    if (!info.value(QStringLiteral("profile_id")).toString().isEmpty()) {
        lines << QStringLiteral("Chipset: ") + info.value(QStringLiteral("chipset")).toString()
              << QStringLiteral("Device: ") +
                 info.value(QStringLiteral("manufacturer")).toString() + QChar(u' ') +
                 info.value(QStringLiteral("handheld")).toString()
              << QStringLiteral("Model: ") + info.value(QStringLiteral("model")).toString()
              << QStringLiteral("Profile ID: ") +
                 info.value(QStringLiteral("profile_id")).toString()
              << QStringLiteral("Saved user preset: ") +
                 (info.value(QStringLiteral("user_preset_exists")).toBool()
                     ? QStringLiteral("Yes") : QStringLiteral("No (stock Lichii defaults retained)"));
    } else {
        lines << QStringLiteral("No exact device preset selected; no settings will be overwritten.");
    }
    lines << QStringLiteral("Last applied profile: ") +
                 info.value(QStringLiteral("last_applied_profile")).toString();
    return lines.join(QChar(u'\n'));
}

bool MaybeApplyFirstLaunch(bool fresh_global_config, QString* reason) {
    auto say = [reason](const QString& message) {
        if (reason) *reason = message;
    };
    if (suppress_profiles_after_reset) {
        say(QStringLiteral("Stock reset active; deferred until restart"));
        return false;
    }
    QSettings prefs = Preferences();
    const bool after_reset = prefs.value(QStringLiteral("pending_after_reset"), false).toBool();
    if (!fresh_global_config && !after_reset) {
        say(QStringLiteral("Existing settings preserved"));
        return false;
    }
    const auto detected = FindModel();
    if (detected.value(QStringLiteral("status")).toString() != QStringLiteral("exact-variant")) {
        say(QStringLiteral("Handheld model not unambiguously identified; stock settings preserved"));
        return false;
    }
    const QString id = detected.value(QStringLiteral("profile_id")).toString();
    const QString preset = UserPresetFile(id);
    if (preset.isEmpty()) {
        say(QStringLiteral("Invalid profile ID; stock settings preserved"));
        return false;
    }
    if (prefs.value(QStringLiteral("last_applied_profile")).toString() == id &&
        !after_reset) {
        say(QStringLiteral("Profile was already processed"));
        return false;
    }
    if (!QFileInfo::exists(preset)) {
        prefs.setValue(QStringLiteral("last_applied_profile"), id);
        prefs.remove(QStringLiteral("pending_after_reset"));
        say(QStringLiteral("Device detected; no user preset. Using Lichii stock defaults."));
        return false;
    }
    const auto json = ReadJson(preset);
    if (json.value(QStringLiteral("schema_version")).toInt() != 1 ||
        json.value(QStringLiteral("profile_id")).toString() != id ||
        !json.value(QStringLiteral("settings")).isObject()) {
        say(QStringLiteral("Preset format invalid; stock defaults retained"));
        return false;
    }

    const auto settings = json.value(QStringLiteral("settings")).toObject();
    const QStringList allow = AllowedSettingNames();
    // Strict validation before mutating any setting.
    static const QRegularExpression safe_value(
        QStringLiteral(R"(^(true|false|-?[0-9]+)$)"));
    for (auto it = settings.constBegin(); it != settings.constEnd(); ++it) {
        if (!allow.contains(it.key()) || !it.value().isString() ||
            !safe_value.match(it.value().toString()).hasMatch() ||
            Settings::values.linkage.by_key.find(it.key().toStdString()) ==
                Settings::values.linkage.by_key.end()) {
            say(QStringLiteral("Preset contains unknown or invalid settings; nothing applied"));
            return false;
        }
    }

    int changed = 0;
    for (auto it = settings.constBegin(); it != settings.constEnd(); ++it) {
        auto* setting = Settings::values.linkage.by_key.at(it.key().toStdString());
        const std::string wanted = it.value().toString().toStdString();
        if (setting->ToStringGlobal() != wanted) {
            setting->LoadString(wanted);
            ++changed;
        }
    }
    prefs.setValue(QStringLiteral("last_applied_profile"), id);
    prefs.remove(QStringLiteral("pending_after_reset"));
    say(QStringLiteral("Applied %1 saved performance settings from %2").arg(changed).arg(id));
    return changed > 0;
}

// The user-reported 29 FPS Ocarina profile was captured on an Odin 3 Ultra,
// SM8750/Adreno 830, with the exact integrated build-861 executable. This is a
// per-title recommendation, not a change to general handheld defaults.
//
// Never replace an existing per-game file: a user who has already opened Game
// Settings, even with no visible modifications, keeps their own configuration.
// No power profile, fan control, controller mapping, Steam or ROM data is touched.
bool MaybeSeedOcarinaSm8750(QString* reason) {
    auto say = [reason](const QString& message) {
        if (reason)
            *reason = message;
    };
#if defined(Q_OS_LINUX) && (defined(Q_PROCESSOR_ARM_64) || defined(__aarch64__))
    const QString compatible =
        ReadSmall(QStringLiteral("/proc/device-tree/compatible")).toLower();
    // Match the actual Snapdragon 8 Elite SoC, not a potentially reused input
    // controller name. Covers AYN Odin 3 and other Linux SM8750/Adreno 830 units.
    const QStringList ids = compatible.split(QRegularExpression(QStringLiteral(R"(\s+)")),
                                             Qt::SkipEmptyParts);
    const bool is_sm8750 = std::any_of(ids.cbegin(), ids.cend(), [](const QString& id) {
        return id == QStringLiteral("qcom,sm8750") ||
               id.startsWith(QStringLiteral("qcom,sm8750-"));
    });
    if (!is_sm8750) {
        say(QStringLiteral("Not SM8750 hardware: existing Ocarina defaults retained"));
        return false;
    }

    const auto config_path =
        Common::FS::GetEdenPath(Common::FS::EdenPath::ConfigDir) / "custom" /
        "0400486024DEC000.ini";
    const QString path = QString::fromStdString(Common::FS::PathToUTF8String(config_path));
    const QFileInfo file_info(path);
    if (file_info.exists() || file_info.isSymLink()) {
        say(QStringLiteral("Existing Ocarina per-game settings preserved"));
        return false;
    }
    const QString parent = file_info.absolutePath();
    if (QFileInfo(parent).isSymLink() || !QDir().mkpath(parent)) {
        say(QStringLiteral("Cannot safely create Ocarina settings folder"));
        return false;
    }

    // Only switchable per-game settings are included. Settings forcibly global
    // in Config::desktop_global_only_settings must never be silently overridden.
    // Values from the 2026-12-31 captured effective profile; per-game explicit
    // overrides make a new profile independent of unrelated global preferences.
    struct OotSetting {
        const char* section;
        const char* key;
        const char* value;
        bool requires_large_ram;
    };
    static constexpr OotSetting settings[] = {
        {"Cpu", "cpu_backend", "0", false},            // Dynarmic (captured)
        {"Cpu", "cpu_accuracy", "0", false},
        {"Core", "use_multi_core", "true", false},
        {"Core", "memory_layout_mode", "4", true},     // 12 GiB layout
        {"Core", "sync_core_speed", "true", false},
        {"Core", "use_speed_limit", "true", false},
        {"Core", "speed_limit", "100", false},
        {"System", "fast_cpu_time", "0", false},
        {"System", "use_docked_mode", "0", false},
        {"Renderer", "backend", "1", false},           // Vulkan
        {"Renderer", "vulkan_device", "0", false},
        {"Renderer", "resolution_setup", "2", false}, // 0.75x
        {"Renderer", "fps_limit", "60", false},
        {"Renderer", "nx2_frame_rate_limit", "60", false},
        {"Renderer", "scaling_filter", "13", false},    // SGSR
        {"Renderer", "anti_aliasing", "0", false},
        {"Renderer", "oot_anti_aliasing", "1", false}, // No sharpening
        {"Renderer", "ocarina_fsr", "false", false},
        {"Renderer", "frame_gen", "true", false},      // Displayed FPS may include generated frames
        {"Renderer", "gpu_accuracy", "0", false},
        {"Renderer", "nvdec_emulation", "2", false},
        {"Renderer", "dma_accuracy", "0", false},
        {"Renderer", "gpu_fence_behavior", "0", false},
        {"Renderer", "native_async_draws", "0", false},
        {"Renderer", "native_pipeline_wait_ms", "8", false},
        {"Renderer", "skip_unbuilt_mesh_draws", "false", false},
        {"Renderer", "precache_shaders", "0", false},
        {"Renderer", "build_all_cached_shaders", "false", false},
        {"Renderer", "use_video_framerate", "false", false},
        {"Renderer", "use_reactive_flushing", "true", false},
        {"Renderer", "enable_buffer_history", "false", false},
        {"Renderer", "render_thread", "true", false},
        {"Renderer", "skip_cpu_inner_invalidation", "false", false},
        {"Renderer", "use_asynchronous_shaders", "true", false},
        {"Renderer", "pin_gpu_threads", "true", false},
        {"Renderer", "dyna_state", "2", false},
        {"Renderer", "mesh_shaders", "0", false},
        {"Renderer", "shader_feedback", "false", false},
        {"Renderer", "use_graphics_pipeline_library", "true", false},
        {"Renderer", "frame_pacing_mode", "0", false},
        {"Renderer", "accelerate_astc", "1", false},
        {"Renderer", "astc_recompression", "2", false},
        {"Renderer", "gpu_unswizzle_enabled", "false", false},
    };
    // The captured Ultra has 24 GiB. Avoid forcing a 12 GiB guest memory layout
    // on smaller 8/12 GiB models; remaining game settings can still be seeded.
    const bool enough_ram = RamGigabytes() >= 14.0;
    QByteArray contents("; Lichii_Odin: SM8750/Adreno 830 Ocarina recommended settings.\n"
                        "; Based on one 29 FPS user observation; frame generation on.\n");
    QByteArray section;
    for (const OotSetting& entry : settings) {
        if (entry.requires_large_ram && !enough_ram)
            continue;
        const QByteArray target(entry.section);
        if (target != section) {
            section = target;
            contents.append("\n[").append(section).append("]\n");
        }
        contents.append(entry.key).append("\\use_global=false\n");
        contents.append(entry.key).append("\\default=false\n");
        contents.append(entry.key).append('=').append(entry.value).append('\n');
    }

    // NewOnly (O_EXCL) guarantees that even a concurrent settings writer is
    // never overwritten. Do not use an ordinary QSaveFile rename for this case.
    QFile output(path);
    if (!output.open(QIODevice::WriteOnly | QIODevice::NewOnly)) {
        say(QStringLiteral("Existing settings preserved or new profile unavailable"));
        return false;
    }
    const qint64 written = output.write(contents);
    const bool complete = written == contents.size() && output.flush();
    output.close();
    if (!complete || !output.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner)) {
        output.remove();
        say(QStringLiteral("Could not safely finish Ocarina preset; no replacement attempted"));
        return false;
    }
    say(QStringLiteral("Created SM8750 Ocarina-only recommended profile (%1 RAM layout)")
            .arg(enough_ram ? QStringLiteral("12 GiB") : QStringLiteral("system default")));
    return true;
#else
    say(QStringLiteral("This Ocarina preset is only for Linux ARM64 SM8750 systems"));
    return false;
#endif
}

bool SaveCurrentAsDefault(QString* reason) {
    auto say = [reason](const QString& message) {
        if (reason) *reason = message;
    };
    const auto detected = FindModel();
    if (detected.value(QStringLiteral("status")).toString() != QStringLiteral("exact-variant")) {
        say(QStringLiteral("Cannot save: exact handheld model/variant not confidently identified"));
        return false;
    }
    const QString id = detected.value(QStringLiteral("profile_id")).toString();
    const QString path = UserPresetFile(id);
    if (path.isEmpty()) {
        say(QStringLiteral("Unsafe profile ID"));
        return false;
    }
    const QString directory = QFileInfo(path).absolutePath();
    if (QFileInfo(directory).isSymLink() || QFileInfo(path).isSymLink() ||
        !QDir().mkpath(directory)) {
        say(QStringLiteral("Preset directory could not be safely created"));
        return false;
    }
    QJsonObject values;
    for (const QString& key : AllowedSettingNames()) {
        auto it = Settings::values.linkage.by_key.find(key.toStdString());
        if (it != Settings::values.linkage.by_key.end()) {
            const QString value = QString::fromStdString(it->second->ToStringGlobal());
            values.insert(key, value);
        }
    }
    const QJsonObject document{
        {QStringLiteral("schema_version"), 1},
        {QStringLiteral("profile_id"), id},
        {QStringLiteral("chipset"), detected.value(QStringLiteral("chipset")).toString()},
        {QStringLiteral("device"), detected.value(QStringLiteral("handheld")).toString()},
        {QStringLiteral("model"), detected.value(QStringLiteral("model")).toString()},
        {QStringLiteral("settings"), values}};
    QSaveFile output(path);
    if (!output.open(QIODevice::WriteOnly)) {
        say(QStringLiteral("Unable to write handheld preset"));
        return false;
    }
    const QByteArray payload = QJsonDocument(document).toJson(QJsonDocument::Indented);
    if (output.write(payload) != payload.size() || !output.commit()) {
        say(QStringLiteral("Preset save failed"));
        return false;
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner);
    say(QStringLiteral("Saved %1 allowed settings to %2. Preset activates on first setup after reset.")
            .arg(values.size()).arg(path));
    return true;
}

void ResetToStock() {
    suppress_profiles_after_reset = true;
    QSettings prefs = Preferences();
    prefs.remove(QStringLiteral("last_applied_profile"));
    prefs.setValue(QStringLiteral("pending_after_reset"), true);
    prefs.sync();
}
} // namespace HandheldProfiles
