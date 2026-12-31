#pragma once
// SnapMultiACE rev23: MakerWorld page on the Home tab, under
// Snapmaker Cloud. Pure logic only (no GUI, no network, no file
// access): the GUI layer shows the real makerworld.com page in a
// web view, asks here what to do with each navigation, and only
// downloads a model file the page itself offers publicly.
//
// Rules (Fabrice): no Bambu account is forced, no credential is
// asked for, stored or sent by us, no unofficial API is called and
// no login wall is bypassed. Browsing is the real site. When the
// site itself starts a public .3mf/.stl download, that navigation
// is intercepted and the file is fetched without cookies or
// account headers. Rev22 (A400M blocked in rev21 with only a
// static "downloading" message): the profile endpoint
// ("/instance/<id>/f3mf") is first asked by the page itself, in
// the page's own browser session, exactly as the site's own
// download button does -- cookies stay inside the web view, we
// never read them -- because that endpoint answers a small JSON
// {"name","url"} pointing at a short-lived signed file URL, and
// may refuse a cookieless refetch (session / anti-bot cookie).
// Only the resulting signed file navigation is intercepted and
// fetched by us, without cookies. Progress, a cancel button, a
// stall watchdog and a visible error replace the silent wait.
// The file is saved in the user's download folder and opened through
// the existing rev20 path (Plater::load_project, which converts a
// Bambu/MakerWorld 3MF to the Snapmaker U1). If the site answers
// that a login is required, we say so clearly and stop: the user
// may sign in on the real page if they want to, or download the
// file themselves and drag it in. Nothing is retried behind their
// back. Rev23: the Retour / Avancer / Recharger / Accueil
// MakerWorld buttons get a real enabled/disabled state and a
// history that follows the site's SPA routing (pushState /
// replaceState fire no wxWebView navigation event, so the GUI
// polls the current URL lightly while the page is shown and
// feeds MakerWorldHistory below; native GoBack/GoForward stays
// first choice, our history is the fallback and the state).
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

// Rev22: no byte received for this long = stalled download, said
// plainly and cancelled instead of an endless static message
// (rev21 waited silently up to its 300 s total timeout).
inline constexpr long long kMakerWorldStallSeconds = 45;
// A download that keeps progressing may take this long in total
// (large multi-plate models); the stall watchdog above is what
// bounds silence, not this total.
inline constexpr long kMakerWorldTotalTimeoutSeconds = 1800;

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
inline std::string makerworld_percent_decode(const std::string& in);

inline bool makerworld_is_download_url(const MakerWorldUrl& url)
{
    if (url.scheme != "https" || url.has_userinfo)
        return false;
    if (makerworld_path_ends_with_ci(url.path, ".3mf") ||
        makerworld_path_ends_with_ci(url.path, ".stl") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(url.path), ".3mf") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(url.path), ".stl"))
        return true;
    if (!makerworld_host_is(url.host, "makerworld.com") &&
        !makerworld_host_is(url.host, "bambulab.com") &&
        !makerworld_host_is(url.host, "bambu-lab.com"))
        return false;
    const std::string path = makerworld_lower(url.path);
    if (path.find("/f3mf") != std::string::npos)
        return true;
    // Raw-file endpoint of a profile ("/instance/<id>/stl").
    if (path.find("/instance/") != std::string::npos &&
        (makerworld_path_ends_with_ci(path, "/stl") ||
         path.find("/stl?") != std::string::npos))
        return true;
    return path.find("/download") != std::string::npos &&
           (path.find("/instance/") != std::string::npos ||
            path.find("/design/") != std::string::npos ||
            path.find("/design-service/") != std::string::npos ||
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

// The profile endpoint the page itself calls: it answers JSON
// {"name","url"} (signed file URL), not the file, and may need
// the page session. Rev22 lets the page ask it (see header
// comment) instead of refetching it cookieless and hanging.
inline bool makerworld_is_profile_endpoint(const std::string& url)
{
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    if (parsed.scheme != "https" || parsed.has_userinfo)
        return false;
    if (!makerworld_host_is(parsed.host, "makerworld.com") &&
        !makerworld_host_is(parsed.host, "bambulab.com") &&
        !makerworld_host_is(parsed.host, "bambu-lab.com"))
        return false;
    const std::string path = makerworld_lower(parsed.path);
    return path.find("/instance/") != std::string::npos &&
           (path.find("/f3mf") != std::string::npos ||
            makerworld_path_ends_with_ci(path, "/stl"));
}

// Sentinel the in-page fetch navigates to when the site refuses
// (401/403/...): intercepted before anything loads, turned into
// a visible message, the model page stays exactly as it was.
inline bool makerworld_is_page_fetch_error(const std::string& url,
                                           std::string& detail)
{
    const std::string marker = "snapmultiace_dl_error=";
    const std::size_t at = url.find(marker);
    if (at == std::string::npos)
        return false;
    detail = makerworld_percent_decode(url.substr(at + marker.size()));
    const std::size_t cut = detail.find_first_of("&#");
    if (cut != std::string::npos)
        detail = detail.substr(0, cut);
    if (detail.size() > 40)
        detail = detail.substr(0, 40);
    return true;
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
    const std::string& url, const std::string& content_disposition,
    const std::string& name_hint = std::string())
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
    if (name.empty() && !name_hint.empty())
        name = name_hint; // {"name": ...} of the profile endpoint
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
    BlockedBySite, // anti-bot / protection page, not a login wall
    Cancelled,     // user cancelled: nothing saved, nothing opened
    Stalled,       // no byte for kMakerWorldStallSeconds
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
    if (makerworld_contains_ci(body_prefix, "cloudflare") ||
        makerworld_contains_ci(body_prefix, "cf-chl") ||
        makerworld_contains_ci(body_prefix, "just a moment"))
        return MakerWorldDownload::BlockedBySite;
    if (http_status == 401)
        return MakerWorldDownload::LoginRequired;
    if (http_status == 403)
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
    case MakerWorldDownload::BlockedBySite:
        return "MakerWorld a bloqué la récupération automatique "
               "(protection du site) : rien n'a été ouvert. "
               "Réessaie depuis la page du modèle, ou télécharge le "
               "fichier toi-même et glisse le .3mf dans "
               "SnapMultiACE.";
    case MakerWorldDownload::Cancelled:
        return "Téléchargement MakerWorld annulé : rien n'a été "
               "enregistré ni ouvert.";
    case MakerWorldDownload::Stalled:
        return "Téléchargement MakerWorld bloqué (aucune donnée "
               "reçue depuis 45 secondes) : il a été arrêté, rien "
               "n'a été ouvert. Vérifie ta connexion, puis "
               "réessaie depuis la page du modèle.";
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

// --- Rev22: profile-endpoint JSON, progress, stall ------------

// Extract one JSON string value ("key": "...") with the usual
// escapes, bounded and tolerant: this reads the small answer of
// the profile endpoint, it is not a general JSON parser.
inline bool makerworld_json_string(const std::string& body,
                                   const std::string& key,
                                   std::string& value)
{
    const std::string needle = "\"" + key + "\"";
    std::size_t at = body.find(needle);
    if (at == std::string::npos)
        return false;
    at = body.find(':', at + needle.size());
    if (at == std::string::npos)
        return false;
    at = body.find('"', at + 1);
    if (at == std::string::npos)
        return false;
    value.clear();
    for (std::size_t i = at + 1; i < body.size(); ++i) {
        const char c = body[i];
        if (c == '"')
            return true;
        if (c == '\\' && i + 1 < body.size()) {
            const char e = body[++i];
            switch (e) {
            case 'n': value += '\n'; break;
            case 't': value += '\t'; break;
            case 'r': value += '\r'; break;
            case 'u': {
                if (i + 4 >= body.size())
                    return false;
                unsigned cp = 0;
                for (int k = 0; k < 4; ++k) {
                    const char h = body[++i];
                    cp <<= 4;
                    if (h >= '0' && h <= '9') cp += unsigned(h - '0');
                    else if (h >= 'a' && h <= 'f') cp += unsigned(h - 'a' + 10);
                    else if (h >= 'A' && h <= 'F') cp += unsigned(h - 'A' + 10);
                    else return false;
                }
                if (cp < 0x80) {
                    value += static_cast<char>(cp);
                } else if (cp < 0x800) {
                    value += static_cast<char>(0xC0 | (cp >> 6));
                    value += static_cast<char>(0x80 | (cp & 0x3F));
                } else {
                    value += static_cast<char>(0xE0 | (cp >> 12));
                    value += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                    value += static_cast<char>(0x80 | (cp & 0x3F));
                }
                break;
            }
            default: value += e; break; // \/ \\ \" and friends
            }
        } else {
            value += c;
        }
        if (value.size() > 4096)
            return false;
    }
    return false;
}

struct MakerWorldProfileAnswer {
    std::string name; // file name announced by the site, may be empty
    std::string url;  // signed file URL to fetch, validated below
};

// The profile endpoint answers {"name": "...", "url": "https://..."}
// (sometimes nested under "data"). Only a plain https URL without
// embedded credentials, pointing at a .3mf/.stl file (or announced
// with such a name), is followed -- once, by the GUI layer.
inline bool makerworld_parse_profile_answer(
    const std::string& body, MakerWorldProfileAnswer& out)
{
    if (body.empty() || body.size() > 64u * 1024u)
        return false;
    const std::size_t first = body.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || body[first] != '{')
        return false;
    if (!makerworld_json_string(body, "url", out.url))
        return false;
    makerworld_json_string(body, "name", out.name);
    const MakerWorldUrl parsed = makerworld_parse_url(out.url);
    if (parsed.scheme != "https" || parsed.has_userinfo ||
        parsed.host.empty())
        return false;
    const bool file_path =
        makerworld_path_ends_with_ci(parsed.path, ".3mf") ||
        makerworld_path_ends_with_ci(parsed.path, ".stl") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(parsed.path), ".3mf") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(parsed.path), ".stl");
    const bool file_name =
        makerworld_path_ends_with_ci(out.name, ".3mf") ||
        makerworld_path_ends_with_ci(out.name, ".stl");
    return file_path || file_name;
}

// Visible progress, French format: "12,3 Mo / 45,6 Mo (27 %)".
// Unknown total (chunked answer): bytes received only, never a
// fake percentage.
inline std::string makerworld_progress_text(std::size_t downloaded,
                                            std::size_t total)
{
    auto mo = [](std::size_t bytes) {
        const std::size_t tenths =
            (bytes * 10 + 512u * 1024u) / (1024u * 1024u);
        return std::to_string(tenths / 10) + "," +
               std::to_string(tenths % 10) + " Mo";
    };
    std::string text = "Téléchargement du modèle MakerWorld… " +
                       mo(downloaded);
    if (total > 0) {
        const std::size_t pct =
            std::min<std::size_t>(100, downloaded * 100 / total);
        text += " / " + mo(total) + " (" + std::to_string(pct) + " %)";
    }
    return text;
}

inline bool makerworld_download_stalled(long long now_seconds,
                                        long long last_byte_seconds)
{
    return now_seconds - last_byte_seconds >=
           kMakerWorldStallSeconds;
}

// --- Rev23: navigation buttons + SPA history --------------------

// The site home, in any language variant the site itself uses
// ("/", "/fr", "/fr/", "/en", ...): Accueil is disabled there
// (Recharger refreshes it) and Retour must never fall back to
// the initial about:blank entry the web view starts on.
inline bool makerworld_is_home_url(const std::string& url)
{
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    if (parsed.scheme != "https" || parsed.has_userinfo ||
        !makerworld_host_is(parsed.host, "makerworld.com"))
        return false;
    std::string path = makerworld_lower(parsed.path);
    while (path.size() > 1 && path.back() == '/')
        path.pop_back();
    if (path.empty() || path == "/")
        return true;
    // One short language segment only ("/fr", "/en", "/zh-cn").
    if (path.size() < 3 || path.size() > 6 || path[0] != '/')
        return false;
    for (std::size_t i = 1; i < path.size(); ++i) {
        const char c = path[i];
        if (!((c >= 'a' && c <= 'z') || c == '-'))
            return false;
    }
    return true;
}

// Comparison key for history entries: fragment dropped, one
// trailing slash dropped, scheme/host lower-cased by the parser.
// The query stays: a different search is a different page.
inline std::string makerworld_history_key(const std::string& url)
{
    std::string key = url;
    const std::size_t hash = key.find('#');
    if (hash != std::string::npos)
        key = key.substr(0, hash);
    const MakerWorldUrl parsed = makerworld_parse_url(key);
    if (!parsed.host.empty()) {
        const std::size_t query = key.find('?');
        std::string head = query == std::string::npos
                               ? key
                               : key.substr(0, query);
        while (head.size() > 3 && head.back() == '/' &&
               head.compare(head.size() - 3, 3, "://") != 0)
            head.pop_back();
        key = head + (query == std::string::npos
                          ? std::string()
                          : key.substr(query));
    }
    return key;
}

// Our own back/forward stack, fed with the URLs the GUI observes
// (navigation events + light polling of the current URL while
// the MakerWorld page is shown). MakerWorld is a SPA: most
// in-site moves are history.pushState, which fire no wxWebView
// navigation event, so without this the buttons could neither
// show a truthful state nor fall back when the backend does not
// expose the SPA entries through CanGoBack. Native
// GoBack/GoForward remains the first choice in the GUI (it
// preserves the page state through popstate); this stack only
// decides the enabled state and provides the fallback target.
class MakerWorldHistory {
public:
    // Observe the URL now shown. Only real pages are kept:
    // about:blank, downloads, the rev22 error sentinel and
    // refused/external URLs never become history entries.
    void observe(const std::string& url)
    {
        if (url.empty() || url == "about:blank")
            return;
        std::string detail;
        if (makerworld_is_page_fetch_error(url, detail))
            return;
        if (makerworld_navigation(url) != MakerWorldNav::AllowPage)
            return;
        const std::string key = makerworld_history_key(url);
        if (m_index >= 0 &&
            makerworld_history_key(m_entries[m_index]) == key)
            return; // still on the same page (polling, reload)
        if (m_index > 0 &&
            makerworld_history_key(m_entries[m_index - 1]) == key) {
            --m_index; // native Retour landed on the previous page
            return;
        }
        if (m_index >= 0 &&
            m_index + 1 < static_cast<int>(m_entries.size()) &&
            makerworld_history_key(m_entries[m_index + 1]) == key) {
            ++m_index; // native Avancer landed on the next page
            return;
        }
        if (m_index >= 0 && same_page_other_query(
                                m_entries[m_index], url)) {
            // replaceState (search filters, sort, ...): same page,
            // new query -- update the entry, no phantom Retour step.
            m_entries[m_index] = url;
            return;
        }
        // New page: any forward entries are gone, as in a browser.
        m_entries.resize(static_cast<std::size_t>(m_index + 1));
        m_entries.push_back(url);
        m_index = static_cast<int>(m_entries.size()) - 1;
        if (m_entries.size() > kMaxEntries) {
            const std::size_t drop = m_entries.size() - kMaxEntries;
            m_entries.erase(m_entries.begin(),
                            m_entries.begin() +
                                static_cast<std::ptrdiff_t>(drop));
            m_index -= static_cast<int>(drop);
        }
    }

    bool can_back() const { return m_index > 0; }
    bool can_forward() const
    {
        return m_index >= 0 &&
               m_index + 1 < static_cast<int>(m_entries.size());
    }
    std::string current() const
    {
        return m_index >= 0 ? m_entries[m_index] : std::string();
    }
    // Fallback targets (native history unavailable): peek only,
    // the index moves when observe() sees the loaded page, so a
    // failed load leaves the stack exactly as it was.
    std::string back_target() const
    {
        return can_back() ? m_entries[m_index - 1] : std::string();
    }
    std::string forward_target() const
    {
        return can_forward() ? m_entries[m_index + 1]
                             : std::string();
    }
    std::size_t size() const { return m_entries.size(); }

private:
    static constexpr std::size_t kMaxEntries = 100;
    static bool same_page_other_query(const std::string& a,
                                      const std::string& b)
    {
        const MakerWorldUrl pa = makerworld_parse_url(a);
        const MakerWorldUrl pb = makerworld_parse_url(b);
        if (pa.host.empty() || pa.host != pb.host)
            return false;
        std::string path_a = pa.path;
        std::string path_b = pb.path;
        while (path_a.size() > 1 && path_a.back() == '/')
            path_a.pop_back();
        while (path_b.size() > 1 && path_b.back() == '/')
            path_b.pop_back();
        return path_a == path_b;
    }
    std::vector<std::string> m_entries;
    int                      m_index = -1;
};

struct MakerWorldNavButtons {
    bool back    = false;
    bool forward = false;
    bool reload  = false;
    bool home    = false;
};

// Enabled state of the four buttons. Rules:
// - no web view (unsupported computer): everything disabled;
// - while the page itself is fetching a profile file
//   (awaiting_file), navigation would kill that fetch: all four
//   disabled for those few seconds, the cancel button stays;
// - Retour: our history has a previous page, or the native
//   history does and we are not on the home page (at home the
//   only native entry behind is the initial about:blank, which
//   must never be shown);
// - Avancer: our history or the native history has a next page;
// - Recharger: always with a view (before the first load or
//   after an error it loads the home page instead of reloading
//   about:blank);
// - Accueil MakerWorld: disabled on the home page itself.
inline MakerWorldNavButtons makerworld_nav_buttons(
    bool has_view, bool loaded, const std::string& current_url,
    bool native_can_back, bool native_can_forward,
    bool history_can_back, bool history_can_forward,
    bool awaiting_file)
{
    MakerWorldNavButtons out;
    if (!has_view || awaiting_file)
        return out;
    const bool on_page = loaded && !current_url.empty() &&
                         current_url != "about:blank";
    out.back = on_page &&
               (history_can_back ||
                (native_can_back &&
                 !makerworld_is_home_url(current_url)));
    out.forward = on_page &&
                  (history_can_forward || native_can_forward);
    out.reload  = true;
    out.home    = !makerworld_is_home_url(current_url);
    return out;
}

} // namespace multiace
