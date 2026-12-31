// Rev20: SnapMultiACE rename, legacy config migration.
// Copy-never-move, never overwrite a SnapMultiACE config,
// .conf last with paths rewritten, old folder intact.
#include "../overlay/src/libslic3r/MultiAceConfigMigration.hpp"

#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

using namespace multiace;
namespace fs = std::filesystem;

static void write_file(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
}
static std::string read_file(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)),
                       std::istreambuf_iterator<char>());
}

int main() {
    const fs::path root = fs::temp_directory_path() /
                          "snapmultiace-migration-test";
    fs::remove_all(root);
    const fs::path legacy = root / kLegacyAppKey;
    const fs::path fresh = root / kSnapMultiAceAppKey;

    // No legacy config: skipped, nothing created.
    {
        auto r = migrate_legacy_config(fresh.string(), "");
        assert(r.skipped && !r.migrated && r.error.empty());
        assert(!fs::exists(fresh / "SnapMultiACE.conf"));
    }

    // Legacy install: conf with absolute legacy paths, a user
    // preset, printer state, logs and a lock file.
    write_file(legacy / "MultiACEU1SnapmakerTest3.conf",
               "[app]\nrecent = " + legacy.string() +
                   "/user/project.3mf\nwin = C:\\Users\\x\\AppData\\"
                   "Roaming\\MultiACEU1SnapmakerTest3\\user\n"
                   "[multiace]\nprinter_host = 192.168.1.50\n");
    write_file(legacy / "user" / "default" / "filament" / "PLA.json",
               "{\"name\":\"PLA\"}");
    write_file(legacy / "printers" / "u1.json", "{}");
    write_file(legacy / "log" / "debug.log", "big history");
    write_file(legacy / "ota" / "payload.bin", "redownloadable");
    write_file(legacy / "instance.lock", "1234");

    {
        auto r = migrate_legacy_config(fresh.string(), "");
        assert(r.migrated && r.error.empty() && r.files_copied >= 3);
        const std::string conf = read_file(fresh / "SnapMultiACE.conf");
        // Settings carried over, paths rewritten to the new folder.
        assert(conf.find("printer_host = 192.168.1.50") !=
               std::string::npos);
        assert(conf.find(fresh.string() + "/user/project.3mf") !=
               std::string::npos);
        assert(conf.find("Roaming\\SnapMultiACE\\user") !=
               std::string::npos);
        assert(conf.find(kLegacyAppKey) == std::string::npos);
        // Presets + printer state copied; logs/ota/lock skipped.
        assert(read_file(fresh / "user" / "default" / "filament" /
                         "PLA.json") == "{\"name\":\"PLA\"}");
        assert(fs::exists(fresh / "printers" / "u1.json"));
        assert(!fs::exists(fresh / "log" / "debug.log"));
        assert(!fs::exists(fresh / "ota" / "payload.bin"));
        assert(!fs::exists(fresh / "instance.lock"));
        // Old folder fully intact (copy, never move).
        assert(fs::exists(legacy / "MultiACEU1SnapmakerTest3.conf"));
        assert(fs::exists(legacy / "user" / "default" / "filament" /
                          "PLA.json"));
    }

    // Second launch: existing SnapMultiACE config wins, even if
    // the legacy one changed afterwards.
    write_file(fresh / "SnapMultiACE.conf", "[app]\nchanged = 1\n");
    write_file(legacy / "MultiACEU1SnapmakerTest3.conf",
               "[app]\nchanged = legacy\n");
    {
        auto r = migrate_legacy_config(fresh.string(), "");
        assert(r.skipped && !r.migrated);
        assert(read_file(fresh / "SnapMultiACE.conf") ==
               "[app]\nchanged = 1\n");
    }

    // Portable data_dir next to the exe: same folder, only the
    // .conf name changes, AppData sibling not touched.
    const fs::path portable_root = root / "portable";
    const fs::path data_dir = portable_root / "data_dir";
    write_file(data_dir / "MultiACEU1SnapmakerTest3.conf",
               "[multiace]\nprinter_host = 10.0.0.2\n");
    write_file(data_dir / "user" / "preset.json", "{}");
    {
        auto r = migrate_legacy_config(
            fresh.string(), (portable_root / "SnapMultiACE.exe").string());
        assert(r.migrated && r.error.empty());
        assert(read_file(data_dir / "SnapMultiACE.conf")
                   .find("printer_host = 10.0.0.2") !=
               std::string::npos);
        assert(fs::exists(data_dir / "MultiACEU1SnapmakerTest3.conf"));
    }

    // Path rewriting unit checks (both separators, conf name).
    assert(rewrite_legacy_config_paths(
               "a=/x/MultiACEU1SnapmakerTest3/b "
               "c=C:\\y\\MultiACEU1SnapmakerTest3\\d "
               "e=MultiACEU1SnapmakerTest3.conf",
               "/x/MultiACEU1SnapmakerTest3", "/x/SnapMultiACE") ==
           "a=/x/SnapMultiACE/b c=C:\\y\\SnapMultiACE\\d "
           "e=SnapMultiACE.conf");

    fs::remove_all(root);
    std::printf("test_multiace_config_migration: OK\n");
    return 0;
}
