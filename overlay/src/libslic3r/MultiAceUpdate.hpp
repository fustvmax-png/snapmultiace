#pragma once
// SnapMultiACE rev15: automatic update, pure logic (no GUI, no
// network here -- the GUI layer fetches, this file decides).
//
// Source of truth is ONLY our own GitHub repository
// fustvmax-png/snapmultiace, Releases "latest". Never the upstream
// Snapmaker / OrcaSlicer update servers (those entry points stay
// neutralised in GUI_App). A release is offered only when ALL hold:
//   - tag carries a rev number ("v1.0.0-rev16") strictly newer than
//     the running rev;
//   - it is neither draft nor prerelease;
//   - it carries exactly one Windows installer asset named
//     SnapMultiACE-...-rev<N>_Windows_Installer.exe (same rev as the
//     tag) and a SHA256SUMS.txt asset, both downloaded from
//     github.com/fustvmax-png/snapmultiace/releases/download/... ;
//   - the downloaded installer matches the SHA256 from
//     SHA256SUMS.txt (and the GitHub asset digest when present).
// Anything else = no update offered, current version untouched.
// Release convention for future revs: keep tag vX.Y.Z-revN, installer
// name SnapMultiACE-U1-Slicer-revN_Windows_Installer.exe and a
// SHA256SUMS.txt listing it, or the updater will (safely) refuse.
#include <cctype>
#include <cstdint>
#include <cstring>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace multiace {

inline constexpr int kCurrentRev = 34;
inline constexpr const char* kUpdateApiUrl =
    "https://api.github.com/repos/fustvmax-png/snapmultiace/releases/latest";
inline constexpr const char* kUpdateDownloadPrefix =
    "https://github.com/fustvmax-png/snapmultiace/releases/download/";

inline std::string update_lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(
        static_cast<unsigned char>(c)));
    return s;
}

// "v1.0.0-rev16" / "rev16" -> 16 ; no rev marker -> nullopt (a plain
// semver tag is never compared, so it can never trigger an update).
inline std::optional<int> parse_rev(const std::string& text) {
    const std::string s = update_lower(text);
    size_t pos = 0;
    while ((pos = s.find("rev", pos)) != std::string::npos) {
        size_t i = pos + 3;
        if (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
            long value = 0;
            while (i < s.size() &&
                   std::isdigit(static_cast<unsigned char>(s[i]))) {
                value = value * 10 + (s[i] - '0');
                if (value > 100000) return std::nullopt;
                ++i;
            }
            return static_cast<int>(value);
        }
        pos += 3;
    }
    return std::nullopt;
}

inline bool update_url_allowed(const std::string& url) {
    return url.rfind(kUpdateDownloadPrefix, 0) == 0 &&
           url.find("..") == std::string::npos;
}

struct ReleaseInfo {
    int rev = 0;
    std::string tag;
    std::string name;            // release title
    std::string notes;           // release body (nouveautés)
    std::string installer_name;
    std::string installer_url;
    long long installer_size = 0;
    std::string installer_digest; // "sha256:<hex>" from GitHub, may be empty
    std::string sums_url;         // SHA256SUMS.txt asset
};

enum class UpdateCheck {
    UpToDate,      // latest release is this rev or older
    Available,     // newer, complete, allowed release
    Invalid,       // answer unusable / not ours / incomplete: offer nothing
};

struct UpdateResult {
    UpdateCheck status = UpdateCheck::Invalid;
    ReleaseInfo release;   // valid when status == Available
    std::string message;   // clear French reason when Invalid
};

inline UpdateResult parse_latest_release(const std::string& json_text,
                                         int current_rev = kCurrentRev) {
    UpdateResult out;
    auto invalid = [&out](const char* why) {
        out.status = UpdateCheck::Invalid;
        out.message = why;
        return out;
    };
    const nlohmann::json j =
        nlohmann::json::parse(json_text, nullptr, false);
    if (j.is_discarded() || !j.is_object())
        return invalid("Réponse de GitHub illisible.");
    if (j.value("draft", false) || j.value("prerelease", false))
        return invalid("La dernière Release est un brouillon ou une pré-version.");
    ReleaseInfo info;
    info.tag = j.value("tag_name", std::string());
    info.name = j.value("name", std::string());
    info.notes = j.value("body", std::string());
    const auto rev = parse_rev(info.tag);
    if (!rev)
        return invalid("La dernière Release n'a pas de numéro de rev reconnu.");
    info.rev = *rev;
    if (info.rev <= current_rev) {
        out.status = UpdateCheck::UpToDate;
        out.release = info;
        return out;
    }
    if (!j.contains("assets") || !j["assets"].is_array())
        return invalid("La Release ne contient aucun fichier.");
    int installers = 0;
    for (const auto& asset : j["assets"]) {
        if (!asset.is_object()) continue;
        const std::string name = asset.value("name", std::string());
        const std::string url =
            asset.value("browser_download_url", std::string());
        const std::string lower = update_lower(name);
        if (lower == "sha256sums.txt") {
            if (!update_url_allowed(url))
                return invalid("SHA256SUMS.txt ne vient pas de notre dépôt.");
            info.sums_url = url;
            continue;
        }
        const bool is_installer =
            lower.rfind("snapmultiace", 0) == 0 &&
            lower.find("installer") != std::string::npos &&
            lower.size() > 4 &&
            lower.compare(lower.size() - 4, 4, ".exe") == 0 &&
            lower.find("portable") == std::string::npos;
        if (!is_installer) continue;
        ++installers;
        const auto asset_rev = parse_rev(name);
        if (!asset_rev || *asset_rev != info.rev)
            return invalid("L'installateur ne correspond pas au numéro de la Release.");
        if (!update_url_allowed(url))
            return invalid("L'installateur ne vient pas de notre dépôt GitHub.");
        info.installer_name = name;
        info.installer_url = url;
        info.installer_size = asset.value("size", 0LL);
        info.installer_digest = asset.value("digest", std::string());
    }
    if (installers != 1)
        return invalid("La Release ne contient pas exactement un installateur Windows SnapMultiACE.");
    if (info.sums_url.empty())
        return invalid("La Release ne contient pas SHA256SUMS.txt : mise à jour refusée par sécurité.");
    if (info.installer_size <= 0)
        return invalid("Taille de l'installateur inconnue.");
    out.status = UpdateCheck::Available;
    out.release = info;
    return out;
}

// "<hex>  <filename>" lines (sha256sum format, "*" binary marker ok).
inline std::optional<std::string> sha256_from_sums(
    const std::string& sums_text, const std::string& filename) {
    size_t pos = 0;
    while (pos < sums_text.size()) {
        size_t eol = sums_text.find('\n', pos);
        std::string line = sums_text.substr(
            pos, eol == std::string::npos ? std::string::npos : eol - pos);
        pos = eol == std::string::npos ? sums_text.size() : eol + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() < 67) continue;
        const std::string hex = update_lower(line.substr(0, 64));
        bool hex_ok = true;
        for (char c : hex)
            if (!std::isxdigit(static_cast<unsigned char>(c))) hex_ok = false;
        if (!hex_ok) continue;
        std::string name = line.substr(64);
        const size_t first = name.find_first_not_of(" \t*");
        if (first == std::string::npos) continue;
        name = name.substr(first);
        // Compare base names only (sums may carry a folder prefix).
        const size_t slash = name.find_last_of("/\\");
        if (slash != std::string::npos) name = name.substr(slash + 1);
        if (name == filename) return hex;
    }
    return std::nullopt;
}

// Expected hash: SHA256SUMS is required; the GitHub asset digest,
// when present, must agree with it. Returns "" when unverifiable.
inline std::string expected_installer_sha256(const ReleaseInfo& info,
                                             const std::string& sums_text) {
    const auto from_sums = sha256_from_sums(sums_text, info.installer_name);
    if (!from_sums) return std::string();
    if (!info.installer_digest.empty()) {
        std::string digest = update_lower(info.installer_digest);
        const std::string prefix = "sha256:";
        if (digest.rfind(prefix, 0) != 0) return std::string();
        digest = digest.substr(prefix.size());
        if (digest != *from_sums) return std::string();
    }
    return *from_sums;
}

// --- SHA-256 (FIPS 180-4), streaming, no external dependency. ------
class Sha256 {
public:
    Sha256() { reset(); }
    void reset() {
        m_state[0] = 0x6a09e667; m_state[1] = 0xbb67ae85;
        m_state[2] = 0x3c6ef372; m_state[3] = 0xa54ff53a;
        m_state[4] = 0x510e527f; m_state[5] = 0x9b05688c;
        m_state[6] = 0x1f83d9ab; m_state[7] = 0x5be0cd19;
        m_bits = 0;
        m_block_len = 0;
    }
    void update(const unsigned char* data, size_t len) {
        m_bits += static_cast<uint64_t>(len) * 8;
        while (len > 0) {
            const size_t take = std::min(len, sizeof(m_block) - m_block_len);
            std::memcpy(m_block + m_block_len, data, take);
            m_block_len += take;
            data += take;
            len -= take;
            if (m_block_len == sizeof(m_block)) {
                transform(m_block);
                m_block_len = 0;
            }
        }
    }
    void update(const std::string& data) {
        update(reinterpret_cast<const unsigned char*>(data.data()),
               data.size());
    }
    std::string hex_digest() {
        const uint64_t bits = m_bits;
        unsigned char pad = 0x80;
        update(&pad, 1);
        pad = 0;
        while (m_block_len != 56) update(&pad, 1);
        unsigned char len_bytes[8];
        for (int i = 0; i < 8; ++i)
            len_bytes[i] = static_cast<unsigned char>(bits >> (56 - 8 * i));
        // Feed length without touching m_bits accounting again.
        std::memcpy(m_block + m_block_len, len_bytes, 8);
        transform(m_block);
        m_block_len = 0;
        static const char* digits = "0123456789abcdef";
        std::string out;
        for (uint32_t word : m_state)
            for (int i = 28; i >= 0; i -= 4)
                out += digits[(word >> i) & 0xf];
        return out;
    }

private:
    static uint32_t rotr(uint32_t x, int n) {
        return (x >> n) | (x << (32 - n));
    }
    void transform(const unsigned char block[64]) {
        static const uint32_t k[64] = {
            0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
            0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
            0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
            0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
            0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
            0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
            0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
            0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (uint32_t(block[4*i]) << 24) | (uint32_t(block[4*i+1]) << 16) |
                   (uint32_t(block[4*i+2]) << 8) | uint32_t(block[4*i+3]);
        for (int i = 16; i < 64; ++i) {
            const uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            const uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=m_state[0],b=m_state[1],c=m_state[2],d=m_state[3];
        uint32_t e=m_state[4],f=m_state[5],g=m_state[6],h=m_state[7];
        for (int i = 0; i < 64; ++i) {
            const uint32_t s1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            const uint32_t ch = (e & f) ^ (~e & g);
            const uint32_t t1 = h + s1 + ch + k[i] + w[i];
            const uint32_t s0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            const uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            const uint32_t t2 = s0 + maj;
            h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        m_state[0]+=a; m_state[1]+=b; m_state[2]+=c; m_state[3]+=d;
        m_state[4]+=e; m_state[5]+=f; m_state[6]+=g; m_state[7]+=h;
    }
    uint32_t m_state[8];
    uint64_t m_bits = 0;
    unsigned char m_block[64];
    size_t m_block_len = 0;
};

inline std::string sha256_hex(const std::string& data) {
    Sha256 h;
    h.update(data);
    return h.hex_digest();
}

// --- Guard: never update during slicing or printing. ---------------
// printing_known=false means the printer could not be asked (off /
// unreachable): closing the slicer cannot stop a print already on
// the printer, so that case does not block; a KNOWN printing/paused
// state always blocks.
inline std::optional<std::string> update_block_reason(bool slicing,
                                                      bool printing_known,
                                                      bool printing,
                                                      bool busy) {
    if (busy)
        return std::string("Une mise à jour est déjà en cours.");
    if (slicing)
        return std::string("Découpage en cours : mise à jour reportée. "
                           "Réessaie quand le découpage est fini.");
    if (printing_known && printing)
        return std::string("Impression en cours sur la U1 : mise à jour "
                           "reportée. Réessaie quand l'impression est finie.");
    return std::nullopt;
}

// Release notes for the startup dialog: plain text, markdown images
// dropped, length bounded so the dialog stays readable.
inline std::string notes_for_dialog(const std::string& body,
                                    size_t max_chars = 4000) {
    std::string out;
    size_t i = 0;
    while (i < body.size()) {
        if (body.compare(i, 2, "![") == 0) { // image: drop ![..](..)
            const size_t close = body.find("](", i);
            const size_t end = close == std::string::npos
                                   ? std::string::npos
                                   : body.find(')', close);
            if (end != std::string::npos) { i = end + 1; continue; }
        }
        if (body[i] != '\r') out += body[i];
        ++i;
    }
    while (!out.empty() && (out.back() == '\n' || out.back() == ' '))
        out.pop_back();
    if (out.empty())
        out = "(Pas de nouveautés détaillées dans cette Release.)";
    if (out.size() > max_chars) {
        out = out.substr(0, max_chars);
        const size_t nl = out.find_last_of('\n');
        if (nl != std::string::npos && nl > max_chars / 2)
            out = out.substr(0, nl);
        out += "\n\n… (suite sur la page GitHub de la Release)";
    }
    return out;
}

// PowerShell helper run detached AFTER the slicer has committed to
// closing cleanly: waits for the slicer process to exit (files
// unlocked), installs silently over the same folder (settings live
// in the user config folder, untouched), relaunches the slicer.
// On installer failure it relaunches the current version and says so.
inline std::string ps_single_quoted(const std::string& s) {
    std::string out = "'";
    for (char c : s) {
        if (c == '\'') out += "''";
        else out += c;
    }
    out += "'";
    return out;
}

// Rev20 rename: the exe is SnapMultiACE.exe now. If an update is
// launched from a pre-rename snapmaker-orca.exe still sitting in
// the install folder, relaunch the renamed exe after installing,
// never the old binary.
inline std::string relaunch_exe_path(const std::string& exe_path) {
    const std::string legacy = "snapmaker-orca.exe";
    if (exe_path.size() > legacy.size() &&
        update_lower(exe_path.substr(exe_path.size() - legacy.size())) ==
            legacy) {
        const char sep = exe_path[exe_path.size() - legacy.size() - 1];
        if (sep == '\\' || sep == '/')
            return exe_path.substr(0, exe_path.size() - legacy.size()) +
                   "SnapMultiACE.exe";
    }
    return exe_path;
}

inline std::string build_update_helper_script(long pid,
                                              const std::string& installer,
                                              const std::string& install_dir,
                                              const std::string& exe_path,
                                              const std::string& log_path) {
    std::string s;
    s += "$ErrorActionPreference = 'Continue'\r\n";
    s += "$installer = " + ps_single_quoted(installer) + "\r\n";
    s += "$installDir = " + ps_single_quoted(install_dir) + "\r\n";
    s += "$exe = " + ps_single_quoted(relaunch_exe_path(exe_path)) +
         "\r\n";
    s += "$log = " + ps_single_quoted(log_path) + "\r\n";
    s += "try { Wait-Process -Id " + std::to_string(pid) +
         " -Timeout 600 -ErrorAction SilentlyContinue } catch {}\r\n";
    s += "if (Get-Process -Id " + std::to_string(pid) +
         " -ErrorAction SilentlyContinue) { exit 1 }\r\n";
    // NSIS silent install over the same folder; /D= must stay last
    // and unquoted (NSIS rule), settings folder is not touched.
    s += "$p = Start-Process -FilePath $installer -ArgumentList @('/S', "
         "('/D=' + $installDir)) -Wait -PassThru\r\n";
    s += "if ($p.ExitCode -ne 0) {\r\n";
    s += "  Add-Content -Path $log -Value ('Installer exit code: ' + $p.ExitCode)\r\n";
    s += "  Add-Type -AssemblyName PresentationFramework\r\n";
    s += "  [System.Windows.MessageBox]::Show('La mise a jour SnapMultiACE "
         "a echoue. Ta version actuelle est intacte et va se relancer.', "
         "'SnapMultiACE') | Out-Null\r\n";
    s += "}\r\n";
    s += "if (Test-Path $exe) { Start-Process -FilePath $exe }\r\n";
    return s;
}

} // namespace multiace
