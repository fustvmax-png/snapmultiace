#pragma once
// SnapMultiACE rev21: MakerWorld page on the Home tab, under
// Snapmaker Cloud. Pure logic only (no GUI, no network, no file
// access): the GUI layer shows the real makerworld.com page in a
// web view, asks here what to do with each navigation, and only
// downloads a model file the page itself offers publicly.
//
// Rules (Fabrice): no Bambu account is forced, no credential is
// asked for, stored or sent by us, no unofficial API is called and
// no login wall is bypassed. Browsing is the real site. When the
// site itself starts a public .3mf/.stl download, that navigation
// is intercepted, the file is fetched without cookies or account
// headers, saved in the user's download folder and opened through
// the existing rev20 path (Plater::load_project, which converts a
// Bambu/MakerWorld 3MF to the Snapmaker U1). If the site answers
// that a login is required, we say so clearly and stop: the user
// may sign in on the real page if they want to, or download the
// file themselves and drag it in. Nothing is retried behind their
// back.
#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace multiace {

inline std::string makerworld_lower(std::string s)
{
    for (char& c : s)
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

inline bool makerworld_contains_ci(const std::string& hay,
                                   const std::string& needle)
{
    return makerworld_lower(hay).find(makerworld_lower(needle)) !=
           std::string::npos;
}

// Largest public model file we accept in memory (Android U1 Home
// uses 150 MB; a MakerWorld print profile above this is refused
// with a clear message instead of exhausting memory).
inline constexpr std::size_t kMakerWorldMaxBytes = 200u * 1024u * 1024u;

// Home page of the real site. French UI gets the French site,
// every other language gets the root and lets the site choose.
inline std::string makerworld_home_url(const std::string& language_code)
{
    const std::string lang = makerworld_lower(language_code);
    if (lang.rfind("fr", 0) == 0)
        return "https://makerworld.com/fr/";
    return "https://makerworld.com/";
}

struct MakerWorldUrl {
    std::string scheme; // lower case, without "://"
    std::string host;   // lower case, without port or userinfo
    std::string path;   // as written, query/fragment stripped
    bool        has_userinfo = false;
};

inline MakerWorldUrl makerworld_parse_url(const std::string& url)
{
    MakerWorldUrl out;
    // Scheme is up to the first ':' ("blob:https://..." is blob,
    // not https); an authority follows only for "scheme://host".
    const std::size_t colon = url.find(':');
    if (colon == std::string::npos)
        return out;
    out.scheme = makerworld_lower(url.substr(0, colon));
    if (url.compare(colon, 3, "://") != 0)
        return out;
    std::string rest = url.substr(colon + 3);
    const std::size_t path_at = rest.find_first_of("/?#");
    std::string authority = path_at == std::string::npos
                                ? rest
                                : rest.substr(0, path_at);
    if (path_at != std::string::npos && rest[path_at] == '/') {
        std::string tail = rest.substr(path_at);
        const std::size_t cut = tail.find_first_of("?#");
        out.path = cut == std::string::npos ? tail : tail.substr(0, cut);
    }
    const std::size_t at = authority.rfind('@');
    if (at != std::string::npos) {
        out.has_userinfo = true;
        authority = authority.substr(at + 1);
    }
    const std::size_t port = authority.find(':');
    if (port != std::string::npos)
        authority = authority.substr(0, port);
    out.host = makerworld_lower(authority);
    return out;
}

inline bool makerworld_host_is(const std::string& host,
                               const std::string& domain)
{
    return host == domain ||
           (host.size() > domain.size() + 1 &&
            host.compare(host.size() - domain.size(), domain.size(),
                         domain) == 0 &&
            host[host.size() - domain.size() - 1] == '.');
}

// Pages that may load inside the MakerWorld view: the real site,
// its Bambu Lab sign-in redirects, and the usual identity
// providers the site itself may redirect to. Signing in stays the
// user's choice on those real pages; we never see the password.
inline bool makerworld_page_host_allowed(const std::string& host)
{
    return makerworld_host_is(host, "makerworld.com") ||
           makerworld_host_is(host, "bambulab.com") ||
           makerworld_host_is(host, "bambu-lab.com") ||
           host == "accounts.google.com" ||
           host == "appleid.apple.com";
}

inline bool makerworld_path_ends_with_ci(const std::string& path,
                                         const std::string& suffix)
{
    const std::string lower = makerworld_lower(path);
    return lower.size() >= suffix.size() &&
           lower.compare(lower.size() - suffix.size(), suffix.size(),
                         suffix) == 0;
}

// A navigation that is really a model file download offered by
// the page: a .3mf/.stl file (MakerWorld serves those from a CDN
// host, hence any https host), or the site's own profile download
// endpoint ("/instance/<id>/f3mf", ".../download" on a MakerWorld
// host). A model page URL is never a download.
inline bool makerworld_is_download_url(const MakerWorldUrl& url)
{
    if (url.scheme != "https" || url.has_userinfo)
        return false;
    if (makerworld_path_ends_with_ci(url.path, ".3mf") ||
        makerworld_path_ends_with_ci(url.path, ".stl"))
        return true;
    if (!makerworld_host_is(url.host, "makerworld.com") &&
        !makerworld_host_is(url.host, "bambulab.com") &&
        !makerworld_host_is(url.host, "bambu-lab.com"))
        return false;
    const std::string path = makerworld_lower(url.path);
    if (path.find("/f3mf") != std::string::npos)
        return true;
    return path.find("/download") != std::string::npos &&
           (path.find("/instance/") != std::string::npos ||
            path.find("/design/") != std::string::npos ||
            path.find("/model") != std::string::npos);
}

enum class MakerWorldNav {
    AllowPage,        // load in the MakerWorld view
    InterceptDownload,// public model file: fetch + open converted
    OpenExternal,     // other site: default browser, view untouched
    UpgradeHttps,     // http MakerWorld link: reload as https
    Unsupported,      // blob:/data:/file: download we cannot fetch
    Block,            // anything else (javascript:, userinfo, ...)
};

inline MakerWorldNav makerworld_navigation(const std::string& url)
{
    if (url.empty() || url == "about:blank")
        return MakerWorldNav::AllowPage;
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    if (parsed.scheme == "blob" || parsed.scheme == "data")
        return MakerWorldNav::Unsupported;
    if (parsed.scheme == "http" &&
        makerworld_page_host_allowed(parsed.host) &&
        !parsed.has_userinfo)
        return MakerWorldNav::UpgradeHttps;
    if (parsed.scheme != "https" || parsed.has_userinfo ||
        parsed.host.empty())
        return MakerWorldNav::Block;
    if (makerworld_is_download_url(parsed))
        return MakerWorldNav::InterceptDownload;
    if (makerworld_page_host_allowed(parsed.host))
        return MakerWorldNav::AllowPage;
    return MakerWorldNav::OpenExternal;
}

inline std::string makerworld_percent_decode(const std::string& in)
{
    auto hex = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    std::string out;
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '%' && i + 2 < in.size() && hex(in[i + 1]) >= 0 &&
            hex(in[i + 2]) >= 0) {
            out += static_cast<char>(hex(in[i + 1]) * 16 + hex(in[i + 2]));
            i += 2;
        } else if (in[i] == '+') {
            out += ' ';
        } else {
            out += in[i];
        }
    }
    return out;
}

// File name for an intercepted download. The name the site sends
// (Content-Disposition) wins, then the URL file name; the result
// is always a plain .3mf/.stl name with no path, no Windows
// reserved characters and a bounded length. Empty = not a model
// file we open (the GUI then reports it instead of guessing).
inline std::string makerworld_download_filename(
    const std::string& url, const std::string& content_disposition)
{
    std::string name;
    const std::string disp = content_disposition;
    const std::string disp_lower = makerworld_lower(disp);
    const std::size_t star = disp_lower.find("filename*=");
    const std::size_t plain = disp_lower.find("filename=");
    if (star != std::string::npos) {
        std::string value = disp.substr(star + 10);
        const std::size_t semi = value.find(';');
        if (semi != std::string::npos)
            value = value.substr(0, semi);
        // RFC 5987: charset'lang'percent-encoded
        const std::size_t q1 = value.find('\'');
        const std::size_t q2 =
            q1 == std::string::npos ? q1 : value.find('\'', q1 + 1);
        if (q2 != std::string::npos)
            value = value.substr(q2 + 1);
        name = makerworld_percent_decode(value);
    } else if (plain != std::string::npos) {
        std::string value = disp.substr(plain + 9);
        const std::size_t semi = value.find(';');
        if (semi != std::string::npos)
            value = value.substr(0, semi);
        if (!value.empty() && value.front() == '"' &&
            value.size() > 1 && value.back() == '"')
            value = value.substr(1, value.size() - 2);
        name = makerworld_percent_decode(value);
    }
    if (name.empty()) {
        const MakerWorldUrl parsed = makerworld_parse_url(url);
        const std::size_t slash = parsed.path.rfind('/');
        name = makerworld_percent_decode(
            slash == std::string::npos ? parsed.path
                                       : parsed.path.substr(slash + 1));
    }
    // No directory part ever survives, whatever the site sent.
    const std::size_t slash = name.find_last_of("/\\");
    if (slash != std::string::npos)
        name = name.substr(slash + 1);
    for (char& c : name) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u < 0x20 || c == '<' || c == '>' || c == ':' || c == '"' ||
            c == '/' || c == '\\' || c == '|' || c == '?' || c == '*')
            c = '-';
    }
    while (!name.empty() &&
           (name.front() == ' ' || name.front() == '.'))
        name.erase(name.begin());
    while (!name.empty() && (name.back() == ' ' || name.back() == '.'))
        name.pop_back();
    if (name.empty())
        name = "makerworld";
    const bool is_3mf = makerworld_path_ends_with_ci(name, ".3mf");
    const bool is_stl = makerworld_path_ends_with_ci(name, ".stl");
    if (!is_3mf && !is_stl) {
        // Profile endpoint without a file name: it serves a 3MF.
        // Any other explicit extension is refused, not renamed.
        const std::size_t dot = name.rfind('.');
        if (dot != std::string::npos && dot > 0)
            return std::string();
        name += ".3mf";
    }
    if (name.size() > 100) {
        const std::string ext = name.substr(name.size() - 4);
        name = name.substr(0, 96) + ext;
    }
    return name;
}

// "name.3mf", "name (1).3mf", ... against the names already in
// the download folder: an intercepted download never overwrites
// a file the user already has.
inline std::string makerworld_unique_filename(
    const std::string& name, const std::vector<std::string>& existing)
{
    auto taken = [&existing](const std::string& candidate) {
        return std::find(existing.begin(), existing.end(), candidate) !=
               existing.end();
    };
    if (!taken(name))
        return name;
    const std::size_t dot = name.rfind('.');
    const std::string stem =
        dot == std::string::npos ? name : name.substr(0, dot);
    const std::string ext =
        dot == std::string::npos ? std::string() : name.substr(dot);
    for (int i = 1; i < 1000; ++i) {
        const std::string candidate =
            stem + " (" + std::to_string(i) + ")" + ext;
        if (!taken(candidate))
            return candidate;
    }
    return name;
}

enum class MakerWorldDownload {
    Ok3mf,         // real 3MF (zip): open + rev20 U1 conversion
    OkStl,         // real STL: open as geometry
    LoginRequired, // site asks for an account: stop, say it plainly
    HttpError,     // other HTTP / network failure
    NotModel,      // answered, but not a model file (html/json/...)
    TooLarge,      // above kMakerWorldMaxBytes
};

// Classify what a public fetch actually returned. A 3MF is a zip
// archive, so its first bytes decide, never the URL alone: a
// login page served with status 200 is reported as a login wall,
// not saved as a broken ".3mf".
inline MakerWorldDownload makerworld_classify_download(
    unsigned http_status, const std::string& content_type,
    const std::string& body_prefix, std::size_t body_size,
    bool want_stl)
{
    if (body_size > kMakerWorldMaxBytes)
        return MakerWorldDownload::TooLarge;
    if (http_status == 401 || http_status == 403)
        return MakerWorldDownload::LoginRequired;
    if (http_status < 200 || http_status >= 300)
        return MakerWorldDownload::HttpError;
    if (body_size == 0)
        return MakerWorldDownload::NotModel;
    const bool zip = body_prefix.size() >= 4 &&
                     body_prefix.compare(0, 4, "PK\x03\x04", 4) == 0;
    if (zip)
        return MakerWorldDownload::Ok3mf;
    const std::string head = makerworld_lower(body_prefix.substr(0, 512));
    const std::string type = makerworld_lower(content_type);
    const bool html_or_json =
        head.find("<!doctype") != std::string::npos ||
        head.find("<html") != std::string::npos ||
        (!head.empty() && (head.front() == '{' || head.front() == '[')) ||
        type.find("text/html") != std::string::npos ||
        type.find("application/json") != std::string::npos;
    if (html_or_json) {
        if (makerworld_contains_ci(body_prefix, "login") ||
            makerworld_contains_ci(body_prefix, "sign in") ||
            makerworld_contains_ci(body_prefix, "connexion"))
            return MakerWorldDownload::LoginRequired;
        return MakerWorldDownload::NotModel;
    }
    if (want_stl)
        return MakerWorldDownload::OkStl;
    // Binary STL has no magic bytes; only accept it when the file
    // name asked for STL (handled above). Anything else that is
    // not a zip is not opened as a project.
    return MakerWorldDownload::NotModel;
}

// Clear French messages, shown as-is. No account is ever demanded
// by us: when the site demands one, the message says the user may
// sign in on the real page or bring the file themselves.
inline std::string makerworld_download_message(MakerWorldDownload kind,
                                               unsigned http_status)
{
    switch (kind) {
    case MakerWorldDownload::Ok3mf:
    case MakerWorldDownload::OkStl:
        return std::string();
    case MakerWorldDownload::LoginRequired:
        return "MakerWorld demande une connexion pour ce "
               "téléchargement. Aucun compte n'est forcé : connecte-toi "
               "sur la page MakerWorld si tu le souhaites, puis "
               "retélécharge, ou télécharge le fichier toi-même et "
               "glisse le .3mf dans SnapMultiACE.";
    case MakerWorldDownload::TooLarge:
        return "Ce fichier MakerWorld dépasse 200 Mo : il n'a pas été "
               "téléchargé. Télécharge-le toi-même puis glisse le .3mf "
               "dans SnapMultiACE.";
    case MakerWorldDownload::NotModel:
        return "MakerWorld n'a pas envoyé un fichier modèle (.3mf) : "
               "rien n'a été ouvert. Réessaie depuis la page du modèle, "
               "ou télécharge le fichier toi-même et glisse-le dans "
               "SnapMultiACE.";
    case MakerWorldDownload::HttpError:
    default:
        return "Téléchargement MakerWorld impossible" +
               (http_status ? " (le site a répondu " +
                                  std::to_string(http_status) + ")"
                            : std::string()) +
               " : rien n'a été ouvert. Vérifie ta connexion, puis "
               "réessaie.";
    }
}

} // namespace multiace
