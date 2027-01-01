// Offline tests rev15: SnapMultiACE auto-update decisions.
// Simulated GitHub Releases only, no network, no installer run.
#include "../overlay/src/libslic3r/MultiAceUpdate.hpp"

#include <cassert>
#include <cstdio>

using namespace multiace;

static std::string release_json(const std::string& tag, int rev,
                                const std::string& extra_assets = "",
                                bool prerelease = false) {
    const std::string base =
        "https://github.com/fustvmax-png/snapmultiace/releases/download/" +
        tag + "/";
    return std::string("{\"tag_name\":\"") + tag +
           "\",\"name\":\"SnapMultiACE rev" + std::to_string(rev) +
           "\",\"body\":\"Nouveautes rev" + std::to_string(rev) +
           "\",\"draft\":false,\"prerelease\":" +
           (prerelease ? "true" : "false") + ",\"assets\":[" +
           "{\"name\":\"SnapMultiACE-U1-Slicer-rev" + std::to_string(rev) +
           "_Windows_Installer.exe\",\"browser_download_url\":\"" + base +
           "SnapMultiACE-U1-Slicer-rev" + std::to_string(rev) +
           "_Windows_Installer.exe\",\"size\":145000000,"
           "\"digest\":\"sha256:aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}," +
           "{\"name\":\"SnapMultiACE-U1-Slicer-rev" + std::to_string(rev) +
           "-Windows-x64-portable.zip\",\"browser_download_url\":\"" + base +
           "portable.zip\",\"size\":180000000}," +
           "{\"name\":\"SHA256SUMS.txt\",\"browser_download_url\":\"" + base +
           "SHA256SUMS.txt\",\"size\":330}" + extra_assets + "]}";
}

int main() {
    // Current build identity.
    assert(kCurrentRev == 46);
    // Rev46 running (base rev37 Release, multi-diameter only,
    // separate test version): a rev46 release is up to date,
    // rev47 offered; rev37 Latest never downgrades it.
    assert(parse_latest_release(release_json("v1.2.0-rev46", 46))
               .status == UpdateCheck::UpToDate);
    assert(parse_latest_release(release_json("v1.2.0-rev37", 37))
               .status == UpdateCheck::UpToDate);
    assert(parse_latest_release(release_json("v1.2.0-rev47", 47))
               .status == UpdateCheck::Available);
    assert(std::string(kUpdateApiUrl).find(
               "api.github.com/repos/fustvmax-png/snapmultiace/") !=
           std::string::npos);

    // Tag parsing: rev required, plain semver never triggers.
    assert(parse_rev("v1.0.0-rev16") == 16);
    assert(parse_rev("v1.0.0-rev9") == 9);
    assert(parse_rev("rev15") == 15);
    assert(!parse_rev("v2.4.3"));
    assert(!parse_rev("v1.0.0"));
    assert(!parse_rev(""));

    // Newer complete release from our repo: available, notes kept.
    {
        auto r = parse_latest_release(release_json("v1.0.0-rev16", 16), 15);
        assert(r.status == UpdateCheck::Available);
        assert(r.release.rev == 16);
        assert(r.release.installer_name ==
               "SnapMultiACE-U1-Slicer-rev16_Windows_Installer.exe");
        assert(r.release.notes.find("Nouveautes rev16") != std::string::npos);
        assert(update_url_allowed(r.release.installer_url));
        assert(update_url_allowed(r.release.sums_url));
    }
    // Same rev / older rev: up to date, nothing offered.
    assert(parse_latest_release(release_json("v1.0.0-rev15", 15), 15)
               .status == UpdateCheck::UpToDate);
    assert(parse_latest_release(release_json("v1.0.0-rev9", 9), 15)
               .status == UpdateCheck::UpToDate);
    // Prerelease, garbage, no-rev tag: invalid, nothing offered.
    assert(parse_latest_release(release_json("v1.0.0-rev16", 16, "", true), 15)
               .status == UpdateCheck::Invalid);
    assert(parse_latest_release("not json", 15).status ==
           UpdateCheck::Invalid);
    assert(parse_latest_release(release_json("v9.9.9", 99), 15).status ==
           UpdateCheck::Invalid);

    // Installer from another repo (e.g. upstream Orca): refused.
    {
        std::string j = release_json("v1.0.0-rev16", 16);
        const std::string ours =
            "https://github.com/fustvmax-png/snapmultiace/releases/download/"
            "v1.0.0-rev16/SnapMultiACE-U1-Slicer-rev16_Windows_Installer.exe";
        const std::string theirs =
            "https://github.com/Snapmaker/OrcaSlicer/releases/download/"
            "v2.4.3/SnapMultiACE-U1-Slicer-rev16_Windows_Installer.exe";
        j.replace(j.find(ours), ours.size(), theirs);
        auto r = parse_latest_release(j, 15);
        assert(r.status == UpdateCheck::Invalid);
    }
    // Missing SHA256SUMS: refused (never install unverified).
    {
        std::string j = release_json("v1.0.0-rev16", 16);
        const size_t pos = j.find(",{\"name\":\"SHA256SUMS.txt\"");
        j.erase(pos, j.find('}', pos) - pos + 1);
        assert(parse_latest_release(j, 15).status == UpdateCheck::Invalid);
    }
    // Installer rev mismatch with tag: refused.
    {
        std::string j = release_json("v1.0.0-rev16", 17);
        assert(parse_latest_release(j, 15).status == UpdateCheck::Invalid);
    }

    // SHA256SUMS parsing + digest agreement.
    {
        auto r = parse_latest_release(release_json("v1.0.0-rev16", 16), 15);
        const std::string sums =
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa  "
            "SnapMultiACE-U1-Slicer-rev16_Windows_Installer.exe\r\n"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb  "
            "other.zip\n";
        assert(expected_installer_sha256(r.release, sums) ==
               std::string(64, 'a'));
        // Digest disagrees with sums: unverifiable.
        const std::string bad =
            "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc  "
            "SnapMultiACE-U1-Slicer-rev16_Windows_Installer.exe\n";
        assert(expected_installer_sha256(r.release, bad).empty());
        // Installer not listed: unverifiable.
        assert(expected_installer_sha256(r.release, "").empty());
        // No GitHub digest: sums alone is enough.
        ReleaseInfo no_digest = r.release;
        no_digest.installer_digest.clear();
        assert(expected_installer_sha256(no_digest, bad) ==
               std::string(64, 'c'));
    }

    // SHA-256 known vectors, incl. streaming across block boundary.
    assert(sha256_hex("") ==
           "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    assert(sha256_hex("abc") ==
           "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    {
        Sha256 h;
        const std::string chunk(1000, 'a');
        for (int i = 0; i < 1000; ++i) h.update(chunk);
        assert(h.hex_digest() ==
               "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    }

    // Guard: slicing / known printing / busy block, idle allows,
    // unknown printer state does not block (print lives on printer).
    assert(update_block_reason(true, false, false, false));
    assert(update_block_reason(false, true, true, false));
    assert(update_block_reason(false, false, false, true));
    assert(!update_block_reason(false, true, false, false));
    assert(!update_block_reason(false, false, false, false));

    // Notes: images dropped, bounded, empty gets a clear placeholder.
    assert(notes_for_dialog("![hero](x.png)\n- Fix A\n- Fix B") ==
           "\n- Fix A\n- Fix B");
    assert(notes_for_dialog("").find("Pas de nouveaut") != std::string::npos);
    assert(notes_for_dialog(std::string(9000, 'x')).size() < 4200);

    // Helper script: waits for slicer, silent install over same
    // folder, relaunches, quotes escaped (path with apostrophe).
    {
        const std::string s = build_update_helper_script(
            4242, "C:\\Temp\\SnapMultiACE-rev16_Installer.exe",
            "C:\\Program Files\\SnapMultiACE",
            "C:\\Program Files\\SnapMultiACE\\snapmaker-orca.exe",
            "C:\\Temp\\snapmultiace-update.log");
        assert(s.find("Wait-Process -Id 4242") != std::string::npos);
        assert(s.find("'/S'") != std::string::npos);
        assert(s.find("'/D=' + $installDir") != std::string::npos);
        assert(s.find("Start-Process -FilePath $exe") != std::string::npos);
        // Rev20 rename: pre-rename exe relaunches as SnapMultiACE.exe.
        assert(s.find("SnapMultiACE.exe") != std::string::npos);
        assert(s.find("snapmaker-orca.exe") == std::string::npos);
        assert(relaunch_exe_path("C:\\SnapMultiACE\\SnapMultiACE.exe") ==
               "C:\\SnapMultiACE\\SnapMultiACE.exe");
        assert(relaunch_exe_path("snapmaker-orca.exe") ==
               "snapmaker-orca.exe");
        const std::string q = build_update_helper_script(
            1, "C:\\l'atelier\\i.exe", "C:\\l'atelier", "C:\\l'atelier\\e.exe",
            "C:\\Temp\\l.log");
        assert(q.find("l''atelier") != std::string::npos);
    }

    std::printf("test_multiace_update: OK\n");
    return 0;
}
