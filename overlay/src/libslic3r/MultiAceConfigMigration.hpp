// SnapMultiACE rev20: one-time settings migration from the old
// internal identity "MultiACE U1 Snapmaker Test Etape 3"
// (config key MultiACEU1SnapmakerTest3) to SnapMultiACE.
//
// Contract ("sans casser"):
// - copy, never move: the old config folder is left fully intact,
//   so the old version still runs with its own settings;
// - only when the new SnapMultiACE.conf does not exist yet: an
//   existing SnapMultiACE config is never overwritten;
// - everything else is copied first and the .conf last, so an
//   interrupted first launch simply retries the missing files on
//   the next launch instead of starting from a half config;
// - absolute paths pointing into the old folder inside the .conf
//   are rewritten to the new folder (recent files, backup path);
// - logs and re-downloadable update payloads are not copied;
// - never throws: any failure leaves the app starting with a
//   fresh config, exactly like a first install.
#pragma once

#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace multiace {

inline constexpr const char* kLegacyAppKey = "MultiACEU1SnapmakerTest3";
inline constexpr const char* kSnapMultiAceAppKey = "SnapMultiACE";

struct ConfigMigrationResult {
    bool migrated = false; // legacy settings were copied over
    bool skipped = false;  // nothing to do (no legacy / already new)
    int files_copied = 0;
    std::string error;     // non-empty only on a real failure
};

inline std::string replace_all_copy(std::string text,
                                    const std::string& from,
                                    const std::string& to) {
    if (from.empty() || from == to)
        return text;
    std::string::size_type pos = 0;
    while ((pos = text.find(from, pos)) != std::string::npos) {
        text.replace(pos, from.size(), to);
        pos += to.size();
    }
    return text;
}

// Rewrite legacy absolute paths in the copied .conf so recent
// files / backup paths keep resolving inside the new folder.
// Handles both separator styles and the renamed .conf itself.
inline std::string rewrite_legacy_config_paths(
    std::string text, const std::string& old_dir,
    const std::string& new_dir) {
    text = replace_all_copy(text, old_dir, new_dir);
    std::string old_bs = replace_all_copy(old_dir, "/", "\\");
    std::string new_bs = replace_all_copy(new_dir, "/", "\\");
    text = replace_all_copy(text, old_bs, new_bs);
    std::string old_fw = replace_all_copy(old_dir, "\\", "/");
    std::string new_fw = replace_all_copy(new_dir, "\\", "/");
    text = replace_all_copy(text, old_fw, new_fw);
    text = replace_all_copy(
        text, std::string("/") + kLegacyAppKey + "/",
        std::string("/") + kSnapMultiAceAppKey + "/");
    text = replace_all_copy(
        text, std::string("\\") + kLegacyAppKey + "\\",
        std::string("\\") + kSnapMultiAceAppKey + "\\");
    text = replace_all_copy(text,
                            std::string(kLegacyAppKey) + ".conf",
                            std::string(kSnapMultiAceAppKey) + ".conf");
    return text;
}

namespace detail {

inline bool migration_skip_top_level(const std::string& name) {
    // Regenerated / history only; copying them only slows the
    // first launch (logs can be tens of MB).
    return name == "log" || name == "ota";
}

inline bool migration_skip_file(const std::filesystem::path& rel) {
    const std::string name = rel.filename().string();
    if (name.size() > 5 &&
        name.compare(name.size() - 5, 5, ".lock") == 0)
        return true;
    return false;
}

} // namespace detail

// Copy legacy_dir into new_dir (same dir allowed: portable
// data_dir, only the .conf name changes). See contract above.
inline ConfigMigrationResult migrate_legacy_config_dir(
    const std::filesystem::path& new_dir,
    const std::filesystem::path& legacy_dir) {
    namespace fs = std::filesystem;
    ConfigMigrationResult result;
    std::error_code ec;
    const fs::path new_conf =
        new_dir / (std::string(kSnapMultiAceAppKey) + ".conf");
    const fs::path legacy_conf =
        legacy_dir / (std::string(kLegacyAppKey) + ".conf");
    if (fs::exists(new_conf, ec) || !fs::exists(legacy_conf, ec)) {
        result.skipped = true;
        return result;
    }
    try {
        fs::create_directories(new_dir, ec);
        if (ec) {
            result.error = "create new config dir: " + ec.message();
            return result;
        }
        // 1) Everything except the .conf (presets, printers,
        //    plugins, ...), never overwriting an existing file.
        for (fs::recursive_directory_iterator it(legacy_dir, ec), end;
             !ec && it != end; it.increment(ec)) {
            const fs::path rel = fs::relative(it->path(), legacy_dir, ec);
            if (ec)
                break;
            const std::string top = rel.begin()->string();
            if (detail::migration_skip_top_level(top)) {
                if (it->is_directory(ec))
                    it.disable_recursion_pending();
                continue;
            }
            if (it->is_directory(ec)) {
                fs::create_directories(new_dir / rel, ec);
                ec.clear();
                continue;
            }
            if (!it->is_regular_file(ec) ||
                detail::migration_skip_file(rel) ||
                it->path() == legacy_conf)
                continue;
            const fs::path dst = new_dir / rel;
            if (fs::exists(dst, ec))
                continue;
            fs::create_directories(dst.parent_path(), ec);
            ec.clear();
            if (fs::copy_file(it->path(), dst,
                              fs::copy_options::skip_existing, ec))
                ++result.files_copied;
            ec.clear(); // one bad file must not lose the rest
        }
        // 2) The .conf last, paths rewritten, via a temp file so
        //    a crash never leaves a truncated SnapMultiACE.conf.
        std::ifstream in(legacy_conf, std::ios::binary);
        if (!in) {
            result.error = "read legacy conf";
            return result;
        }
        std::string text((std::istreambuf_iterator<char>(in)),
                         std::istreambuf_iterator<char>());
        text = rewrite_legacy_config_paths(text, legacy_dir.string(),
                                           new_dir.string());
        const fs::path tmp = new_dir / "SnapMultiACE.conf.migrating";
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            out << text;
            out.close();
            if (!out) {
                result.error = "write new conf";
                fs::remove(tmp, ec);
                return result;
            }
        }
        fs::rename(tmp, new_conf, ec);
        if (ec) {
            result.error = "rename new conf: " + ec.message();
            fs::remove(tmp, ec);
            return result;
        }
        ++result.files_copied;
        result.migrated = true;
        return result;
    } catch (const std::exception& e) {
        result.error = e.what();
        return result;
    } catch (...) {
        result.error = "unknown";
        return result;
    }
}

// Entry point called once at startup, before the config loads.
// user_data_dir is the new default config folder
// (%APPDATA%\SnapMultiACE on Windows); the legacy folder is its
// sibling. A portable data_dir next to the exe wins over the
// default folder, exactly like the upstream startup logic.
inline ConfigMigrationResult migrate_legacy_config(
    const std::string& user_data_dir, const std::string& exe_path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!exe_path.empty()) {
        const fs::path portable =
            fs::path(exe_path).parent_path() / "data_dir";
        if (fs::is_directory(portable, ec))
            return migrate_legacy_config_dir(portable, portable);
    }
    if (user_data_dir.empty()) {
        ConfigMigrationResult result;
        result.skipped = true;
        return result;
    }
    const fs::path new_dir(user_data_dir);
    return migrate_legacy_config_dir(new_dir,
                                     new_dir.parent_path() /
                                         kLegacyAppKey);
}

} // namespace multiace
