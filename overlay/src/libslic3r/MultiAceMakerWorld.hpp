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
// Rev29 (download buttons still do nothing in rev27, other
// track): a MakerWorld download button does not necessarily
// navigate. The site can fetch the file itself and hand it to
// the browser as a blob / Content-Disposition download, which
// fires NO wxWebView navigation event at all -- our interception
// then never sees the click, however correct it is. The GUI
// therefore also registers the native WebView2 DownloadStarting
// handler (Windows): every download the page starts, blob
// included, is decided here (makerworld_native_download), a
// model file is downloaded by WebView2 itself into the user's
// download folder (page session, signed URL and blob all work,
// cookies still never read by us) with the same progress bar,
// then opened converted exactly like the intercepted path.
// The navigation interception and the in-page profile fetch
// stay as the other layers. The profile-endpoint fallback
// navigation also learned the JSON answer: navigating to the
// endpoint can land on a JSON document instead of redirecting,
// so the landed page is asked to follow its own signed URL
// (makerworld_page_json_redirect_script).
// Rev26 (download stuck on "connexion au site", nothing after):
// the in-page fetch is audited and bounded -- proper JS string
// escaping, an AbortController timeout inside the page, redirect
// and non-JSON answers handled, error kinds reported instead of
// raw exception text. A fetch that times out or fails on the
// network/CORS side falls back ONCE to a plain navigation to
// the profile endpoint in the web view (the site's own session
// and redirects, no CORS), whose signed file navigation is
// intercepted as before; a login refusal never falls back. The
// direct file fetch gets a short first-byte timeout (20 s) with
// a clear message, instead of sitting on "connexion au site"
// until the 45 s stall watchdog.
// Rev30 (real report rev29: after a MakerWorld download click
// the MultiACE tab site is white; closing and reopening the
// slicer makes it work again): the web views are isolated by
// state and events, and the MultiACE tab recovers by itself.
// Audit rev29: the MultiACE tab remembered only its loaded URL
// and, on activation, returned at once when the URL matched --
// so a view blanked while hidden (renderer/process failure,
// error, dead page after the synchronous conversion froze the
// UI) stayed white forever, only a restart or the manual
// Recharger button revived it; a load error also left the
// cached URL in place, so reactivation never retried. The
// native download progress also repainted/layouted on every
// BytesReceivedChanged event, unthrottled, which can starve
// the other views' repaint. Decisions live below
// (multiace_tab_action and friends, pure and tested): the
// download state alone never reloads or touches the MultiACE
// view; the end of a download only marks the tab "to reload"
// (deferred, nothing loaded while hidden), and activation /
// the health timer reload it automatically, bounded, with a
// clear message instead of a silent white page. Note: this
// wxWidgets version exposes no per-view WebView2 user-data
// folder, so the browser profile stays shared by the process;
// isolation here is state, events, sender checks and recovery,
// not a separate profile (said plainly, not oversold).
// Rev31 (real report rev30: download still does nothing,
// native handler included): deep audit at the rev31 section
// below. Short version: the site button calls its endpoint
// by fetch/XHR inside the page, so a login refusal, a site
// outage/maintenance or an anti-bot block produces no
// navigation and no native download for any waiting layer to
// see. Rev31 adds the route U1 Home proves on Android: open
// the model in the user's real browser, watch the download
// folder(s), open the arriving .3mf/.stl converted
// automatically (+ manual "latest download" button), and say
// plainly when MakerWorld itself seems down/blocked/login-
// walled instead of leaving a silent dead button.
// Rev33 (real report rev32: the native download does retrieve
// the file, converted on the plate, creator settings kept;
// the top buttons are useless and the browser route goes):
// one native button, "Récupérer ce modèle sur le plateau",
// above the page. It asks the model page itself to start its
// own download (makerworld_native_retrieve_script clicks the
// site's download control in the page session, cookies never
// read by us, no unofficial API), and the rev29 native
// handler / rev22 interception then fetch the file and open
// it converted through the rev32 converter (settings kept as
// they are). The Retour / Avancer / Recharger / Accueil
// buttons and the rev31 browser route (open in the user's
// browser + Downloads watcher + latest-download button) are
// removed: navigation is the site's own, a file downloaded
// by hand can still be dragged in and is converted the same.
// Rev34 (real MakerWorld page: the model download is NOT a
// visible "Telecharger" button; the green button says
// "Ouvrir dans Bambu Studio" / "Open in Bambu Studio" and
// "Telecharger en 3MF" / "Download 3MF" hides in the small
// arrow menu beside it, next to "Telecharger en STL", so the
// rev33 script found no visible download control): the
// retrieve script now does the user's own two clicks by
// itself -- open that arrow menu (never the Bambu Studio
// button itself, which would hand the model to Bambu
// Studio), then click the 3MF menu item (never the STL one)
// as soon as it shows. Everything after that click is the
// rev29/rev22 retrieval and the rev32 converter, settings
// kept as they are, model opened converted on the Prepare
// plate. Still no cookie read, no unofficial API, no
// endpoint guessed: only the site's own controls are clicked,
// in the page session.
// Rev35: the green button itself is recovered into
// SnapMultiACE. A capture-phase guard installed on the model
// page (makerworld_green_button_guard_script) intercepts the
// user's click on "Ouvrir dans Bambu Studio" / "Open in Bambu
// Studio" before the site sees it -- Bambu Studio is never
// opened -- and reports through a vetoed sentinel navigation;
// the GUI then runs the exact rev34 retrieve path (arrow menu
// -> "Telecharger en 3MF" -> native/intercepted retrieval ->
// rev32 converter, creator settings kept, model opened
// converted on the Prepare plate). The native button above
// the page stays as the rescue touch ("touche secours"), the
// small arrow / chevron still opens the site menu by hand
// (manual 3MF/STL choice kept), and the green button's label
// is left as the site shows it: only its click is diverted.
// Rev36 (real report rev35: signing in to MakerWorld shows
// a blank page): the sign-in is a popup, and rev35 loaded
// the popup address INTO the model page -- for the usual
// window.open() login that address is about:blank first
// (the site then navigates the popup itself), so the model
// page was replaced by a blank page and the login form
// never existed. wxWebView also does nothing on its own
// for a new window ("you must handle this event if you
// want anything to happen"). Rev36 never loads a popup
// address in the main view again: a trusted popup (blank
// window.open, MakerWorld/Bambu sign-in, Google/Apple) is
// given a real separate popup window with the same
// browser profile/session (native WebView2
// NewWindowRequested + put_NewWindow on Windows, so the
// opener relation the login expects is kept; plain popup
// dialog loading the address as fallback), the model page
// stays exactly as it was underneath, and closing a login
// popup reloads the model page so it comes back signed
// in, ready for the green button -> converted on Prepare
// (rev35 path unchanged). Downloads / external / refused
// popups keep their rev21 decisions. No credential is
// asked, seen or stored by us: the login form is the
// site's own, in its own window.
// Rev39 (real report rev38: MakerWorld download, sign-in,
// "the site does not answer"): every silent step of the
// login -> green button -> file chain now recovers by
// itself or says so. (1) A sign-in popup still blank
// after a few seconds (handoff refused / site never
// navigated its window.open) is loaded with the real
// MakerWorld home in that same popup window, same
// session, so "Se connecter" can be touched there;
// still blank after that, it is closed with a clear
// message -- never a white window waiting forever.
// (2) Closing the login window with a green-button
// request waiting now loads that exact model page
// (not a blind Reload the site may redirect home), and
// the resume is not consumed by an intermediate
// non-model load: it waits for the model page, once,
// same model, fresh only. (3) The retrieve script
// waits for the SPA to render its controls (after the
// signed-in reload the document loads before the green
// button/menu exist) and presses the arrow toggle and
// the 3MF item with a real pointer/mouse sequence --
// React/Radix menus open on pointerdown, a bare
// synthetic .click() is exactly "the site does not
// answer". The Bambu Studio button itself and the STL
// item are still never pressed. (4) A download started
// inside the login popup (blob/Content-Disposition)
// gets the same native handler as the main page, and
// refused popup navigations are said, not silent.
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
// Rev26: the in-page profile fetch aborts itself after this
// long; the GUI watchdog behind it (a few seconds later, in
// case the script never ran) then starts the navigation
// fallback instead of leaving a static message.
inline constexpr long long kMakerWorldPageFetchTimeoutSeconds = 20;
inline constexpr long long kMakerWorldPageWatchdogSeconds = 25;
// Rev26: direct file fetch with no first byte at all (the
// "connexion au site" hang) is stopped and said after this
// long; once bytes flow, the 45 s stall rule above applies.
inline constexpr long long kMakerWorldFirstByteTimeoutSeconds = 20;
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
           makerworld_host_is(host, "makerworld.com.cn") ||
           makerworld_host_is(host, "bambulab.com") ||
           makerworld_host_is(host, "bambu-lab.com") ||
           makerworld_host_is(host, "bambulab.cn") ||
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
        !makerworld_host_is(url.host, "makerworld.com.cn") &&
        !makerworld_host_is(url.host, "bambulab.com") &&
        !makerworld_host_is(url.host, "bambu-lab.com") &&
        !makerworld_host_is(url.host, "bambulab.cn"))
        return false;
    const std::string path = makerworld_lower(url.path);
    if (path.find("/f3mf") != std::string::npos)
        return true;
    // Rev29: profile file endpoints under other spellings the
    // site has used ("/instance/<id>/file", ".../profile/...").
    if (path.find("/instance/") != std::string::npos &&
        (path.find("/file") != std::string::npos ||
         path.find("/profile") != std::string::npos))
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

// Rev38: "bambustudio://open?file=<https file>" (the site's "Open in
// Bambu Studio") : return the file address so the normal download
// path takes it. Only when that address already passes the
// download rules; anything else is returned unchanged (refused).
inline std::string makerworld_unwrap_slicer_link(const std::string& url)
{
    const std::string lower = makerworld_lower(url);
    if (lower.rfind("bambustudio://open", 0) != 0 &&
        lower.rfind("bambustudioopen://", 0) != 0)
        return url;
    std::string inner;
    std::size_t at = lower.find("?file=");
    if (at == std::string::npos)
        at = lower.find("&file=");
    if (at != std::string::npos)
        inner = url.substr(at + 6);
    else if (lower.rfind("bambustudioopen://", 0) == 0)
        inner = url.substr(18);
    // Encoded value: it ends at the first '&', then decode once.
    // Plain value: keep it whole (signed query parameters).
    if (makerworld_lower(inner).rfind("https%3a", 0) == 0)
        inner = makerworld_percent_decode(inner.substr(0, inner.find('&')));
    if (makerworld_navigation(inner) != MakerWorldNav::InterceptDownload)
        return url;
    return inner;
}

// Rev38: scheme and host only (never the path or tokens) of a
// refused link, so the status line can name what was refused.
inline std::string makerworld_refused_label(const std::string& url)
{
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    return parsed.scheme + ":" + parsed.host;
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
        !makerworld_host_is(parsed.host, "makerworld.com.cn") &&
        !makerworld_host_is(parsed.host, "bambulab.com") &&
        !makerworld_host_is(parsed.host, "bambu-lab.com") &&
        !makerworld_host_is(parsed.host, "bambulab.cn"))
        return false;
    const std::string path = makerworld_lower(parsed.path);
    return path.find("/instance/") != std::string::npos &&
           (path.find("/f3mf") != std::string::npos ||
            path.find("/file") != std::string::npos ||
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
    NoAnswer,      // rev26: no first byte, connexion sans réponse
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
    case MakerWorldDownload::NoAnswer:
        return "MakerWorld : connexion au site sans réponse "
               "depuis 20 secondes, téléchargement arrêté, rien "
               "n'a été ouvert. Vérifie ta connexion, puis "
               "réessaie depuis la page du modèle, ou télécharge "
               "le fichier toi-même et glisse le .3mf dans "
               "SnapMultiACE.";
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

// Rev28: one visible progress bar for the whole MakerWorld
// operation, decided here (pure) and only drawn by the GUI.
// Preparing (profile fetch / connection, size unknown yet) =
// indeterminate pulse, never a fake percentage. Downloading =
// real percent + Mo when the site announces a total, Mo only
// (indeterminate) when it does not. Converting = download is
// 100 % and the label says the U1 conversion / opening on the
// plate is running: load_project is synchronous, so no fake
// conversion percentage is invented. Done = 100 %, project
// shown in Prepare. Cancel is offered only while bytes can
// still be stopped (Preparing/Downloading), never during the
// conversion, which cannot be interrupted safely.
enum class MakerWorldProgressPhase {
    Hidden,
    Preparing,
    Downloading,
    Converting,
    Done,
};

struct MakerWorldProgress {
    MakerWorldProgressPhase phase = MakerWorldProgressPhase::Hidden;
    bool visible = false;
    bool indeterminate = false;
    bool cancellable = false;
    int percent = -1; // -1 = unknown, gauge pulses
    std::string label;
};

// Real percent, clamped; -1 when the total is unknown.
inline int makerworld_progress_percent(std::size_t downloaded,
                                       std::size_t total)
{
    if (total == 0)
        return -1;
    const std::size_t pct = downloaded * 100 / total;
    return static_cast<int>(std::min<std::size_t>(100, pct));
}

inline MakerWorldProgress makerworld_progress(
    MakerWorldProgressPhase phase, std::size_t downloaded = 0,
    std::size_t total = 0)
{
    MakerWorldProgress out;
    out.phase = phase;
    switch (phase) {
    case MakerWorldProgressPhase::Hidden:
        return out;
    case MakerWorldProgressPhase::Preparing:
        out.visible = true;
        out.indeterminate = true;
        out.cancellable = true;
        out.label = "MakerWorld prépare le fichier modèle…";
        return out;
    case MakerWorldProgressPhase::Downloading:
        out.visible = true;
        out.cancellable = true;
        out.percent = makerworld_progress_percent(downloaded, total);
        out.indeterminate = out.percent < 0;
        out.label = makerworld_progress_text(downloaded, total);
        return out;
    case MakerWorldProgressPhase::Converting:
        out.visible = true;
        out.percent = 100;
        out.label = "Téléchargement terminé";
        if (downloaded > 0) {
            const std::size_t tenths =
                (downloaded * 10 + 512u * 1024u) / (1024u * 1024u);
            out.label += " (" + std::to_string(tenths / 10) + "," +
                         std::to_string(tenths % 10) + " Mo)";
        }
        out.label += " — conversion pour la U1 et ouverture "
                     "sur le plateau…";
        return out;
    case MakerWorldProgressPhase::Done:
        out.visible = true;
        out.percent = 100;
        out.label = "Modèle ouvert converti pour la U1, "
                    "sur le plateau (Préparer).";
        return out;
    }
    return out;
}

inline bool makerworld_download_stalled(long long now_seconds,
                                        long long last_byte_seconds)
{
    return now_seconds - last_byte_seconds >=
           kMakerWorldStallSeconds;
}

// --- Rev26: page-fetch audit, timeouts, navigation fallback ---

// Which timeout a direct fetch has hit, if any. No first byte
// yet = the "connexion au site" hang: stopped after
// kMakerWorldFirstByteTimeoutSeconds from the hop start. Bytes
// already flowing: the 45 s stall rule from the last byte.
enum class MakerWorldTimeout { None, NoAnswer, Stalled };

inline MakerWorldTimeout makerworld_download_timeout(
    long long now_seconds, long long hop_start_seconds,
    long long last_byte_seconds, bool received_any)
{
    if (!received_any)
        return now_seconds - hop_start_seconds >=
                       kMakerWorldFirstByteTimeoutSeconds
                   ? MakerWorldTimeout::NoAnswer
                   : MakerWorldTimeout::None;
    return makerworld_download_stalled(now_seconds, last_byte_seconds)
               ? MakerWorldTimeout::Stalled
               : MakerWorldTimeout::None;
}

// Escape a string for a double-quoted JS string literal in the
// in-page fetch script. The rev22 inline escaping dropped
// newlines silently and missed control characters; a URL with
// a quote or backslash could break (or bend) the script.
inline std::string makerworld_js_string_escape(const std::string& in)
{
    std::string out;
    for (const unsigned char c : in) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        case '<':  out += "\\u003c"; break; // never "</script>"
        default:
            if (c < 0x20) {
                const char* hex = "0123456789abcdef";
                out += "\\u00";
                out += hex[c >> 4];
                out += hex[c & 0xF];
            } else {
                out += static_cast<char>(c);
            }
        }
    }
    return out;
}

// The in-page profile fetch, built here so it is testable.
// Audit vs rev22: AbortController timeout (the fetch can no
// longer hang silently), redirect answers followed to their
// signed URL when they are not JSON, tolerant JSON shapes
// (url / data.url / download_url / file_url, https only),
// error KINDS on the sentinel ("timeout", "reseau", "non-json",
// "sans-lien", or the HTTP status) instead of raw exception
// text. Cookies stay in the page session, never read by us.
inline std::string makerworld_page_fetch_script(const std::string& url)
{
    const std::string timeout_ms =
        std::to_string(kMakerWorldPageFetchTimeoutSeconds * 1000);
    return "(function(){var u=\"" + makerworld_js_string_escape(url) +
           "\";var ctl=(typeof AbortController!=='undefined')"
           "?new AbortController():null;"
           "var timer=ctl?setTimeout(function(){ctl.abort();}," +
           timeout_ms +
           "):0;"
           "function done(){if(timer)clearTimeout(timer);}"
           "function fail(kind){done();window.location.href="
           "'https://makerworld.com/?snapmultiace_dl_error='"
           "+encodeURIComponent(kind);}"
           "fetch(u,{credentials:'include',cache:'no-store',"
           "redirect:'follow',"
           "headers:{'Accept':'application/json, */*'},"
           "signal:ctl?ctl.signal:undefined})"
           ".then(function(r){"
           "if(!r.ok)throw String(r.status);"
           "var type=(r.headers.get('content-type')||'')"
           ".toLowerCase();"
           "if(type.indexOf('json')<0){"
           "if(r.redirected&&r.url&&r.url!==u){done();"
           "window.location.href=r.url;return null;}"
           "throw 'non-json';}"
           "return r.json().catch(function(){throw 'non-json';});})"
           ".then(function(j){if(j===null)return;done();"
           "var d=(j&&(j.url||j.download_url||j.file_url||"
           "(j.data&&(j.data.url||j.data.download_url||"
           "j.data.file_url))))||'';"
           "if(typeof d!=='string'||d.indexOf('https://')!==0)"
           "throw 'sans-lien';"
           "window.location.href=d;})"
           ".catch(function(e){"
           "if(e&&e.name==='AbortError')fail('timeout');"
           "else if(e&&e.name==='TypeError')fail('reseau');"
           "else fail(String(e&&e.message?e.message:e)"
           ".slice(0,40));});})();";
}

// What the GUI should do with a page-fetch refusal sentinel.
// Timeout / network (CORS included: fetch following a redirect
// to the signed CDN can fail there while a plain navigation
// works) / unexpected answer shape fall back ONCE to navigating
// to the profile endpoint in the web view. A login refusal
// (401/403) and a plain 404 never fall back: navigating would
// only lose the model page for the same answer.
inline bool makerworld_page_fetch_fallback(const std::string& detail)
{
    if (detail == "timeout" || detail == "reseau" ||
        detail == "non-json" || detail == "sans-lien" ||
        detail == "script-refuse")
        return true;
    // Transient server answers: a navigation is a different
    // transport, worth the one try.
    return detail == "408" || detail == "429" ||
           detail.rfind("5", 0) == 0;
}

// Clear French message for a page-fetch refusal that is shown
// (no fallback left, or login). Timeout says timeout, plainly.
inline std::string makerworld_page_fetch_message(
    const std::string& detail)
{
    if (detail == "native-not-found")
        return "MakerWorld n'a pas de bouton de "
               "téléchargement sur cette page : le menu "
               "« Télécharger en 3MF » à côté de « Ouvrir "
               "dans Bambu Studio » n'a pas été trouvé "
               "(connexion demandée, ou page du site "
               "changée), rien n'a été ouvert. Connecte-toi "
               "sur la page si tu le souhaites, puis "
               "réessaie, ou télécharge le fichier toi-même "
               "et glisse le .3mf dans SnapMultiACE.";
    if (detail == "401" || detail == "403")
        return makerworld_download_message(
            MakerWorldDownload::LoginRequired, 403);
    if (detail == "timeout" || detail == "timeout-navigation")
        return "MakerWorld n'a pas répondu à temps pour le "
               "téléchargement (délai dépassé) : rien n'a été "
               "ouvert. Vérifie ta connexion, puis réessaie "
               "depuis la page du modèle, ou télécharge le "
               "fichier toi-même et glisse le .3mf dans "
               "SnapMultiACE.";
    return "MakerWorld n'a pas donné le fichier modèle" +
           (detail.empty() ? std::string() : " (" + detail + ")") +
           " : rien n'a été ouvert. Réessaie depuis la page du "
           "modèle, ou télécharge le fichier toi-même et glisse "
           "le .3mf dans SnapMultiACE.";
}

// --- Rev29: native download (WebView2 DownloadStarting) --------

// What the GUI should do with a download the page itself
// started natively (blob, Content-Disposition, signed URL,
// form): the case no navigation event ever reports.
enum class MakerWorldNativeDownload {
    Model,   // .3mf/.stl: WebView2 downloads it to our folder,
             // then it is opened converted like any other
    Refuse,  // anything else: cancelled, said plainly
};

// Decide from the download URI and the file name the browser
// suggests (Content-Disposition / blob name). A model name
// wins whatever the URI shape (blob:, data:, signed CDN); a
// model URI wins whatever the suggested name; everything else
// is refused -- the MakerWorld view is for model files, and a
// silent native download to an unknown folder is exactly the
// "button does nothing" trap this replaces.
inline MakerWorldNativeDownload makerworld_native_download(
    const std::string& uri, const std::string& suggested_name)
{
    if (makerworld_path_ends_with_ci(suggested_name, ".3mf") ||
        makerworld_path_ends_with_ci(suggested_name, ".stl"))
        return MakerWorldNativeDownload::Model;
    const MakerWorldUrl parsed = makerworld_parse_url(uri);
    if (makerworld_path_ends_with_ci(parsed.path, ".3mf") ||
        makerworld_path_ends_with_ci(parsed.path, ".stl") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(parsed.path), ".3mf") ||
        makerworld_path_ends_with_ci(
            makerworld_percent_decode(parsed.path), ".stl"))
        return MakerWorldNativeDownload::Model;
    // Profile endpoint reached natively (redirect chain): its
    // suggested name may be empty before the JSON is read.
    if (makerworld_is_profile_endpoint(uri))
        return MakerWorldNativeDownload::Model;
    return MakerWorldNativeDownload::Refuse;
}

// Is this download an STL (geometry) rather than a 3MF project?
inline bool makerworld_native_is_stl(const std::string& uri,
                                     const std::string& name)
{
    if (makerworld_path_ends_with_ci(name, ".stl"))
        return true;
    if (makerworld_path_ends_with_ci(name, ".3mf"))
        return false;
    const MakerWorldUrl parsed = makerworld_parse_url(uri);
    return makerworld_path_ends_with_ci(parsed.path, ".stl") ||
           makerworld_path_ends_with_ci(parsed.path, "/stl");
}

// Rev29: the fallback navigation can land ON the profile
// endpoint's JSON document (no redirect, no download): the
// page then shows {"name","url"} as text and nothing else
// happens. This script, run on that landed page only, reads
// its own text, follows the signed https URL it announces
// (intercepted as a download as usual), or reports the
// refusal sentinel. No cookie is read, no other page is
// touched: the GUI runs it only while a profile download is
// awaited and the current URL is the profile endpoint.
inline std::string makerworld_page_json_redirect_script()
{
    return "(function(){function fail(kind){window.location.href="
           "'https://makerworld.com/?snapmultiace_dl_error='"
           "+encodeURIComponent(kind);}"
           "try{var t=(document.body?document.body.innerText:'')"
           "||'';var j=JSON.parse(t);"
           "var d=(j&&(j.url||j.download_url||j.file_url||"
           "(j.data&&(j.data.url||j.data.download_url||"
           "j.data.file_url))))||'';"
           "if(typeof d!=='string'||d.indexOf('https://')!==0)"
           "throw 'sans-lien';window.location.href=d;}"
           "catch(e){fail('sans-lien');}})();";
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

// Rev27: our own back/forward stack is now AUTHORITATIVE for
// the four buttons. Rev23/rev26 tried the native web-view
// history first (GoBack/GoForward): in the real build that can
// land on the initial about:blank, on a sign-in redirect, or
// on a same-page query variant (search filters), which looks
// like "Retour does nothing" and then desynchronises this
// stack (the landed URL was pushed as a brand-new page, losing
// Avancer). Rev27 navigates explicitly to the target this
// stack chooses (LoadURL), moves the index at click time, and
// protects the stack while that load is in flight ("pending"):
// intermediate redirect URLs seen by polling are ignored, the
// final loaded URL either confirms the entry or replaces it
// (redirect / sign-in wall), never pushes a phantom page.
// Trade-off, deliberate: the target page reloads instead of
// restoring SPA scroll state -- predictable beats clever.
// Organic in-site moves (links, SPA pushState) still feed the
// stack through observe(): navigation events + light polling
// of the current URL. Only real pages become entries:
// about:blank, downloads, the rev22 error sentinel and
// refused/external URLs never do. A same-path query change
// (replaceState filters/sort) updates the entry instead of
// creating a phantom Retour step.
class MakerWorldHistory {
public:
    // Polling observation (also TITLE_CHANGED): while one of
    // our own button navigations is pending, only the exact
    // target confirms it; anything else is the old page or an
    // intermediate redirect and must not move the stack. If
    // the target never shows up (load silently failed), the
    // pending state expires after ~20 s of polling and normal
    // observation resumes, which self-heals the index.
    void observe(const std::string& url)
    {
        if (!m_pending.empty()) {
            if (is_real_page(url) &&
                makerworld_history_key(url) ==
                    makerworld_history_key(m_pending)) {
                confirm_pending(url);
                return;
            }
            if (++m_pending_polls < kPendingPollLimit)
                return;
            cancel_pending(); // fall through, observe normally
        }
        observe_organic(url);
    }

    // Final-load observation (NAVIGATED / LOADED): the page
    // that really landed. During a pending button navigation
    // it confirms the entry, or replaces it when the site
    // redirected elsewhere (language, sign-in wall) -- the
    // stack then holds the page actually shown, no phantom.
    void observe_loaded(const std::string& url)
    {
        if (!m_pending.empty()) {
            if (is_real_page(url))
                confirm_pending(url);
            else
                cancel_pending(); // blank/download/error landing
            return;
        }
        observe_organic(url);
    }

    void cancel_pending()
    {
        m_pending.clear();
        m_pending_polls = 0;
    }
    bool pending() const { return !m_pending.empty(); }

    // Button navigations: move the index NOW and return the
    // exact URL the GUI must LoadURL (empty = nowhere to go,
    // the GUI says so instead of a dead grey button).
    std::string begin_back()
    {
        if (!can_back())
            return std::string();
        --m_index;
        return start_pending(m_entries[m_index]);
    }
    std::string begin_forward()
    {
        if (!can_forward())
            return std::string();
        ++m_index;
        return start_pending(m_entries[m_index]);
    }
    // Accueil: reuse the home entry already in the stack when
    // there is one (Avancer then returns where the user was),
    // otherwise push it like a browser navigation. Already on
    // the home entry: reload it, never a silent no-op.
    std::string begin_home(const std::string& home_url)
    {
        const std::string key = makerworld_history_key(home_url);
        for (int i = 0; i < static_cast<int>(m_entries.size());
             ++i) {
            if (makerworld_history_key(m_entries[i]) == key) {
                m_index = i;
                return start_pending(m_entries[m_index]);
            }
        }
        m_entries.resize(static_cast<std::size_t>(m_index + 1));
        m_entries.push_back(home_url);
        m_index = static_cast<int>(m_entries.size()) - 1;
        trim();
        return start_pending(m_entries[m_index]);
    }
    // Recharger the page shown: index unchanged, pending set
    // so a redirect landing replaces the entry truthfully.
    std::string begin_reload(const std::string& current_url)
    {
        if (!is_real_page(current_url))
            return std::string();
        if (m_index < 0 ||
            makerworld_history_key(m_entries[m_index]) !=
                makerworld_history_key(current_url))
            observe_organic(current_url);
        if (m_index < 0)
            return std::string();
        return start_pending(m_entries[m_index]);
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
    // 40 polls at 500 ms = ~20 s for a button load to land.
    static constexpr int kPendingPollLimit = 40;

    static bool is_real_page(const std::string& url)
    {
        if (url.empty() || url == "about:blank")
            return false;
        std::string detail;
        if (makerworld_is_page_fetch_error(url, detail))
            return false;
        return makerworld_navigation(url) ==
               MakerWorldNav::AllowPage;
    }

    std::string start_pending(const std::string& target)
    {
        m_pending = target;
        m_pending_polls = 0;
        return target;
    }
    void confirm_pending(const std::string& landed_url)
    {
        if (m_index >= 0)
            m_entries[m_index] = landed_url;
        cancel_pending();
    }
    void trim()
    {
        if (m_entries.size() > kMaxEntries) {
            const std::size_t drop =
                m_entries.size() - kMaxEntries;
            m_entries.erase(m_entries.begin(),
                            m_entries.begin() +
                                static_cast<std::ptrdiff_t>(drop));
            m_index -= static_cast<int>(drop);
        }
    }

    void observe_organic(const std::string& url)
    {
        if (!is_real_page(url))
            return;
        const std::string key = makerworld_history_key(url);
        if (m_index >= 0 &&
            makerworld_history_key(m_entries[m_index]) == key)
            return; // still on the same page (polling, reload)
        if (m_index > 0 &&
            makerworld_history_key(m_entries[m_index - 1]) == key) {
            --m_index; // landed on the previous page
            return;
        }
        if (m_index >= 0 &&
            m_index + 1 < static_cast<int>(m_entries.size()) &&
            makerworld_history_key(m_entries[m_index + 1]) == key) {
            ++m_index; // landed on the next page
            return;
        }
        if (m_index >= 0 && same_page_other_query(
                                m_entries[m_index], url)) {
            // replaceState (search filters, sort, ...): same
            // page, new query -- update, no phantom step.
            m_entries[m_index] = url;
            return;
        }
        // New page: any forward entries are gone, as in a
        // browser.
        m_entries.resize(static_cast<std::size_t>(m_index + 1));
        m_entries.push_back(url);
        m_index = static_cast<int>(m_entries.size()) - 1;
        trim();
    }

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
    std::string              m_pending;
    int                      m_pending_polls = 0;
};

struct MakerWorldNavButtons {
    bool back    = false;
    bool forward = false;
    bool reload  = false;
    bool home    = false;
};

// Enabled state of the four buttons, rev27: with a web view
// they are ALWAYS active (except while the page itself is
// fetching a profile file, rev22, when navigation would kill
// that fetch; the cancel button stays). Rev23 greyed Retour /
// Accueil on the home page and Avancer without a next page:
// in the real build that reads as "the buttons do not work".
// Now every click does something visible or says plainly why
// there is nowhere to go (makerworld_nav_message). The extra
// parameters stay for call-site stability; the state no
// longer depends on them.
inline MakerWorldNavButtons makerworld_nav_buttons(
    bool has_view, bool loaded, const std::string& current_url,
    bool native_can_back, bool native_can_forward,
    bool history_can_back, bool history_can_forward,
    bool awaiting_file)
{
    (void)loaded;
    (void)current_url;
    (void)native_can_back;
    (void)native_can_forward;
    (void)history_can_back;
    (void)history_can_forward;
    MakerWorldNavButtons out;
    if (!has_view || awaiting_file)
        return out;
    out.back = out.forward = out.reload = out.home = true;
    return out;
}

// What each button click says in the status line, so a click
// is never silent: the action started, or plainly nowhere to
// go (first/last page) instead of a dead grey button.
enum class MakerWorldNavAction {
    Back,
    Forward,
    Reload,
    Home,
    NoBack,
    NoForward,
};

inline std::string makerworld_nav_message(
    MakerWorldNavAction action)
{
    switch (action) {
    case MakerWorldNavAction::Back:
        return "Retour : page MakerWorld précédente…";
    case MakerWorldNavAction::Forward:
        return "Avancer : page MakerWorld suivante…";
    case MakerWorldNavAction::Reload:
        return "Rechargement de la page MakerWorld…";
    case MakerWorldNavAction::Home:
        return "Chargement de la page officielle MakerWorld…";
    case MakerWorldNavAction::NoBack:
        return "Retour : déjà sur la première page MakerWorld "
               "visitée.";
    case MakerWorldNavAction::NoForward:
        return "Avancer : aucune page MakerWorld suivante.";
    }
    return std::string();
}

// --- Rev30: web-view isolation, MultiACE tab auto-recovery ---
//
// Symptom (rev29, real): MakerWorld download click, then the
// MultiACE tab site is white until the slicer is closed and
// reopened. The tab must recover on its own: activation decides
// here, the GUI only draws/loads. A healthy loaded page is
// repainted (Show/Layout/Refresh) and kept as is -- its state
// is not thrown away on every tab switch, and a MakerWorld
// download in progress alone never reloads it. A page marked
// "to reload" (download finished, load error, WebView2 process
// failure, stuck load), a failed or never-loaded page, or a
// view sitting on about:blank / another URL reloads
// automatically on activation. A load already pending is left
// alone (restarting it on every switch would keep it white);
// the watchdog below bounds a stuck pending load instead.

inline constexpr long long kMultiAceTabLoadTimeoutMs = 15000;
inline constexpr int kMultiAceTabMaxAutoReloads = 2;
// Native download progress events can fire many times a second;
// repainting/layouting the MakerWorld page on each one starves
// the other web views. Same percent inside this interval is
// skipped; a percent change (small files) and 100 % always show.
inline constexpr long long kMakerWorldProgressMinIntervalMs = 250;

enum class MultiAceTabAction {
    Keep,    // a load is pending: touch nothing
    Repaint, // healthy page: Show/Layout/Refresh only, keep state
    Reload,  // load the stock MultiACE page again, automatically
};

struct MultiAceTabState {
    bool force_reload = false;   // manual Recharger / new address
    bool needs_reload = false;   // marked dirty, deferred reload
    bool page_loaded = false;    // LOADED seen for the stock page
    bool load_pending = false;   // a load is in flight
    bool load_failed = false;    // last load errored / timed out
    std::string expected_url;    // http://<printer>/multiace/
    std::string current_url;     // what the view really shows
    // Isolation guarantee, tested: this flag alone changes
    // nothing for the MultiACE tab. It is carried here so the
    // GUI passes the real state and the test pins the rule.
    bool makerworld_downloading = false;
};

// The view is really on the stock MultiACE page (its own
// sub-paths / query / fragment allowed, the no-trailing-slash
// redirect allowed), not on about:blank or somewhere else.
inline bool multiace_tab_current_url_healthy(
    const std::string& expected_url, const std::string& current_url)
{
    if (expected_url.empty() || current_url.empty() ||
        current_url == "about:blank")
        return false;
    if (current_url == expected_url ||
        current_url.rfind(expected_url, 0) == 0)
        return true;
    std::string bare = expected_url;
    if (!bare.empty() && bare.back() == '/')
        bare.pop_back();
    if (current_url == bare)
        return true;
    return current_url.size() > bare.size() &&
           current_url.rfind(bare, 0) == 0 &&
           (current_url[bare.size()] == '?' ||
            current_url[bare.size()] == '#');
}

inline MultiAceTabAction multiace_tab_action(
    const MultiAceTabState& state)
{
    if (state.force_reload || state.needs_reload ||
        state.load_failed)
        return MultiAceTabAction::Reload;
    if (state.load_pending)
        return MultiAceTabAction::Keep;
    if (!state.page_loaded ||
        !multiace_tab_current_url_healthy(state.expected_url,
                                          state.current_url))
        return MultiAceTabAction::Reload;
    // Healthy page. makerworld_downloading is deliberately not
    // consulted: a download in the other view must not restart
    // this page; only the deferred dirty mark at its end (or a
    // real error / process failure here) reloads it.
    return MultiAceTabAction::Repaint;
}

// A pending load that produced neither LOADED nor ERROR for
// this long is stuck (white page): mark it failed so the
// bounded auto-reload below, or the next activation, retries.
inline bool multiace_tab_load_timed_out(bool load_pending,
                                        long long started_ms,
                                        long long now_ms)
{
    return load_pending && started_ms > 0 &&
           now_ms - started_ms >= kMultiAceTabLoadTimeoutMs;
}

// Automatic reload while the tab is on screen (error / process
// failure / stuck load / download just finished): bounded, so
// an unreachable printer ends on a clear message and the manual
// Recharger button, never on an endless reload loop. A hidden
// tab is never loaded in the background: activation reloads it.
inline bool multiace_tab_auto_reload_allowed(bool needs_reload,
                                             bool load_pending,
                                             bool tab_shown,
                                             int auto_reloads)
{
    return needs_reload && !load_pending && tab_shown &&
           auto_reloads < kMultiAceTabMaxAutoReloads;
}

// Throttle for the native download progress repaint (see
// kMakerWorldProgressMinIntervalMs above).
inline bool makerworld_progress_should_show(
    int last_percent, const std::string& last_label,
    long long last_shown_ms, const MakerWorldProgress& next,
    long long now_ms)
{
    if (last_shown_ms <= 0)
        return true;
    if (next.percent == 100)
        return true;
    if (next.percent >= 0 && next.percent != last_percent)
        return true;
    if (next.percent < 0 && next.label != last_label)
        return true;
    return now_ms - last_shown_ms >=
           kMakerWorldProgressMinIntervalMs;
}

// --- Rev33/rev34: native retrieve button ------------------------
// (rev34: the arrow menu of "Ouvrir dans Bambu Studio" is
// opened and its "Telecharger en 3MF" item clicked, see the
// header comment; the button itself and the STL item are
// never clicked.)
//
// The one button above the MakerWorld page. It does not call
// any API and does not guess an endpoint: it asks the model
// page itself to start its own download, exactly like the
// user's click on the site's download control, in the page
// session. Whatever the site then does -- profile endpoint
// fetch, signed-file navigation, native blob download -- is
// the rev22/rev26/rev29 path that retrieves the file and
// opens it converted on the plate, creator settings kept
// (rev32 converter). If the page has no download control
// (login wall, site change), the refusal sentinel says so
// plainly instead of a silent dead button.

// Is this the page of one model ("/models/<id>...", any
// language prefix, makerworld.com or .com.cn)? The retrieve
// button only acts there: on the home/search pages a stray
// download control could grab the wrong model.
inline bool makerworld_is_model_page(const std::string& url)
{
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    if (parsed.scheme != "https" || parsed.has_userinfo ||
        (!makerworld_host_is(parsed.host, "makerworld.com") &&
         !makerworld_host_is(parsed.host, "makerworld.com.cn")))
        return false;
    const std::string path = makerworld_lower(parsed.path);
    const std::size_t at = path.find("/models/");
    if (at == std::string::npos)
        return false;
    const std::size_t id = at + 8; // strlen("/models/")
    return id < path.size() &&
           std::isdigit(static_cast<unsigned char>(path[id]));
}

// Script run on the model page only (rev34, rev39 wait +
// real press): the site's own download is a two-step menu,
// not a visible button. Order:
//  1. a visible "Telecharger en 3MF" / "Download 3MF" control
//     already on the page (menu already open, or the green
//     button itself set to download) is pressed directly;
//  2. else the small arrow beside "Ouvrir dans Bambu Studio"
//     / "Open in Bambu Studio" is pressed -- the toggle is
//     found by aria-haspopup in the button's container, by a
//     small clickable immediately right of the button on the
//     same row, or by the chevron inside the button's right
//     edge -- and the 3MF menu item is pressed as soon as it
//     becomes visible (polled ~9 s, menu animation included,
//     one re-press of the toggle if the menu never opened).
//     The Bambu Studio button itself is NEVER pressed (it
//     would hand the model to Bambu Studio) and the STL/CAD
//     item is never pressed (geometry only, creator settings
//     lost);
//  3. else the rev33 fallbacks: a visible profile file link
//     ("/instance/.../f3mf|download|file"), then a visible
//     generic Telecharger/Download control (app and STL
//     labels excluded).
// Rev39: the controls are waited for (polled ~15 s) instead
// of failing at once -- after the signed-in reload the
// document is loaded long before the SPA renders the green
// button/menu, and the instant rev38 script then reported
// "no download button" while the site was still answering.
// Presses are a real pointer/mouse sequence
// (pointerdown/mousedown/pointerup/mouseup/click), like the
// user's own finger: React/Radix menus open on pointerdown,
// a bare synthetic .click() is "the site does not answer".
// No cookie, no form, no credential is read; the presses
// are the site's own controls, in its own session. Nothing
// found after the wait, or a menu with no 3MF item, =
// refusal sentinel "native-not-found", said plainly.
inline std::string makerworld_native_retrieve_script()
{
    return "(function(){function fail(kind){window.location.href="
           "'https://makerworld.com/?snapmultiace_dl_error='"
           "+encodeURIComponent(kind);}"
           "try{function vis(e){if(!e)return false;"
           "var r=e.getBoundingClientRect();"
           "var s=window.getComputedStyle(e);"
           "return r.width>0&&r.height>0&&"
           "s.display!=='none'&&s.visibility!=='hidden'&&"
           "s.opacity!=='0';}"
           "function txt(e){var a='';"
           "if(e.getAttribute)a=(e.getAttribute('aria-label')||'')"
           "+' '+(e.getAttribute('title')||'');"
           "return ((e.innerText||e.textContent||'')+' '+a)"
           ".trim().toLowerCase().replace(/\\s+/g,' ');}"
           "function press(e){try{if(e.scrollIntoView)"
           "e.scrollIntoView({block:'nearest'});}catch(x){}"
           "var types=['pointerdown','mousedown','pointerup',"
           "'mouseup'];"
           "for(var i=0;i<types.length;i++){try{"
           "var Ev=(types[i].indexOf('pointer')===0&&"
           "typeof PointerEvent!=='undefined')?PointerEvent:"
           "MouseEvent;"
           "e.dispatchEvent(new Ev(types[i],{bubbles:true,"
           "cancelable:true,view:window}));}catch(x){}}"
           "e.click();}"
           "function isDl(t){return t.indexOf('télécharger')>=0||"
           "t.indexOf('telecharger')>=0||"
           "t.indexOf('download')>=0;}"
           "function bad(t){return t.indexOf('stl')>=0||"
           "t.indexOf('cad')>=0||"
           "t.indexOf('application')>=0||"
           "t.indexOf('app store')>=0||"
           "t.indexOf('google play')>=0;}"
           "var SEL='button,a,[role=button],[role=menuitem],"
           "[role=option]';"
           "function find3mf(){var els="
           "document.querySelectorAll(SEL);var best=null;"
           "for(var i=0;i<els.length;i++){if(!vis(els[i]))continue;"
           "var t=txt(els[i]);"
           "if(t.length===0||t.length>60)continue;"
           "if(isDl(t)&&t.indexOf('3mf')>=0&&!bad(t)){"
           "if(!best||t.length<best.t.length)"
           "best={e:els[i],t:t};}}"
           "return best?best.e:null;}"
           "function findBambu(){var els="
           "document.querySelectorAll(SEL);var best=null;"
           "for(var i=0;i<els.length;i++){if(!vis(els[i]))continue;"
           "var t=txt(els[i]);"
           "if(t.length===0||t.length>60)continue;"
           "if(t.indexOf('bambu studio')>=0&&"
           "(t.indexOf('ouvrir')>=0||t.indexOf('open')>=0)){"
           "if(!best||t.length<best.t.length)"
           "best={e:els[i],t:t};}}"
           "return best?best.e:null;}"
           "function findToggle(main){"
           "var mr=main.getBoundingClientRect();var geo=null;"
           "function consider(c){"
           "if(!c||c===main||c.contains(main)||!vis(c))return null;"
           "var t=txt(c);"
           "if(t.indexOf('bambu studio')>=0||isDl(t))return null;"
           "var r=c.getBoundingClientRect();"
           "var sameRow=r.top<mr.bottom&&r.bottom>mr.top;"
           "if(!sameRow)return null;"
           "var hp=c.getAttribute&&"
           "c.getAttribute('aria-haspopup');"
           "if(hp&&hp!=='false')return c;"
           "if(r.left>=mr.right-8&&r.left<mr.right+120&&"
           "r.width<=90&&r.width>0){"
           "var d=Math.abs(r.left-mr.right);"
           "if(!geo||d<geo.d)geo={e:c,d:d};}"
           "return null;}"
           "var node=main;"
           "for(var up=0;up<5&&node;up++){"
           "node=node.parentElement;if(!node)break;"
           "var cands=node.querySelectorAll("
           "'button,[role=button],[aria-haspopup]');"
           "for(var i=0;i<cands.length;i++){"
           "var hit=consider(cands[i]);if(hit)return hit;}}"
           "var all=document.querySelectorAll(SEL);"
           "for(var j=0;j<all.length;j++){"
           "var hit2=consider(all[j]);if(hit2)return hit2;}"
           "return geo?geo.e:null;}"
           "function profileLink(){"
           "var links=document.querySelectorAll('a[href]');"
           "for(var i=0;i<links.length;i++){"
           "var href=(links[i].getAttribute('href')||'')"
           ".toLowerCase();"
           "if(vis(links[i])&&href.indexOf('/instance/')>=0&&"
           "href.indexOf('stl')<0&&"
           "(href.indexOf('f3mf')>=0||"
           "href.indexOf('/download')>=0||"
           "href.indexOf('/file')>=0))return links[i];}"
           "return null;}"
           "function fallback(){"
           "var link=profileLink();"
           "if(link){link.click();return;}"
           "var els=document.querySelectorAll(SEL);var best=null;"
           "for(var j=0;j<els.length;j++){if(!vis(els[j]))continue;"
           "var t=txt(els[j]);"
           "if(t.length===0||t.length>40)continue;"
           "if(t.indexOf('bambu studio')>=0||bad(t))continue;"
           "if(isDl(t)){"
           "if(!best||t.length<best.t.length)"
           "best={e:els[j],t:t};}}"
           "if(best){press(best.e);return;}"
           "fail('native-not-found');}"
           "function waitMenu(tries,toggle){var item=find3mf();"
           "if(item){press(item);return;}"
           "if(tries===40&&toggle)press(toggle);"
           "if(tries<=0){fallback();return;}"
           "setTimeout(function(){waitMenu(tries-1,toggle);},150);}"
           "function attempt(){"
           "var direct=find3mf();"
           "if(direct){press(direct);return true;}"
           "var main=findBambu();"
           "if(main){var toggle=findToggle(main);"
           "if(toggle){press(toggle);waitMenu(60,toggle);"
           "return true;}"
           "try{if(main.scrollIntoView)"
           "main.scrollIntoView({block:'center'});}catch(x){}"
           "var mr=main.getBoundingClientRect();"
           "var el=document.elementFromPoint("
           "mr.right-14,mr.top+mr.height/2);"
           "if(el&&el!==main&&main.contains(el)){"
           "press(el);waitMenu(60,null);return true;}"
           "return false;}"
           "var link=profileLink();"
           "if(link){link.click();return true;}"
           "return false;}"
           "function waitControls(tries){"
           "if(attempt())return;"
           "if(tries<=0){fallback();return;}"
           "setTimeout(function(){waitControls(tries-1);},250);}"
           "waitControls(60);"
           "}catch(e){fail('native-not-found');}})();";
}

// Retrieve clicked away from a model page: nothing is
// grabbed, the way is said plainly.
inline std::string makerworld_retrieve_not_model_message()
{
    return "Ouvre d'abord un modèle MakerWorld, puis touche "
           "« Récupérer ce modèle sur le plateau » : le "
           "fichier sera récupéré et ouvert converti pour "
           "la U1, réglages du créateur gardés.";
}

// The site did not start any download after the retrieve
// click (profile choice waiting, login asked, site down):
// said plainly, never a silent wait.
inline std::string makerworld_retrieve_no_start_message()
{
    return "MakerWorld n'a pas démarré le téléchargement : "
           "si le menu à côté de « Ouvrir dans Bambu Studio » "
           "est ouvert, touche « Télécharger en 3MF » dans "
           "la page ; si la page affiche un choix de profil, "
           "choisis-le dans la page ; si elle demande une "
           "connexion, connecte-toi sur la page si tu le "
           "souhaites ; sinon retouche le bouton vert du "
           "modèle ou la touche secours « Récupérer ce "
           "modèle sur le plateau », ou télécharge le "
           "fichier toi-même et glisse le .3mf dans "
           "SnapMultiACE, il sera converti pour la U1.";
}

// Hint shown once the page is up (rev35): the model's green
// button is diverted into SnapMultiACE, and the native
// button above the page is the rescue touch.
inline std::string makerworld_retrieve_hint()
{
    return "Ouvre un modèle, puis touche son bouton vert "
           "« Ouvrir dans Bambu Studio » : il est récupéré "
           "par SnapMultiACE (Bambu Studio ne s'ouvre pas) "
           "et le fichier s'ouvrira converti pour la U1 sur "
           "le plateau Préparer, réglages du créateur "
           "gardés. Touche secours au-dessus de la page : "
           "« Récupérer ce modèle sur le plateau ».";
}

// --- Rev35: green button recovered into SnapMultiACE ------
// Guard installed on the model page only (GUI: on load and
// when the SPA URL becomes a model page). Capture-phase
// click listener, installed once per document: a click on
// the green "Ouvrir dans Bambu Studio" / "Open in Bambu
// Studio" control is stopped before the site's own handler
// (Bambu Studio is never opened, no bambu:// handoff) and
// reported to the GUI through the vetoed sentinel
// navigation below, exactly like the health/error reports.
// The GUI then runs the rev34 retrieve path unchanged
// (arrow menu -> "Telecharger en 3MF" -> retrieval ->
// converter -> Prepare). Deliberately NOT intercepted:
// the small arrow toggle beside the button and the chevron
// at its right edge (manual menu, 3MF/STL choice kept),
// the "Telecharger en 3MF/STL" menu items themselves, and
// every other control. Only on a model page, so a stray
// same-labelled control elsewhere can never grab a model.
// A second green click within 8 s is swallowed (double
// click while the menu/download starts); after that a
// retry is allowed. No cookie, no form, no credential is
// read, no label is rewritten.
inline std::string makerworld_green_button_guard_script()
{
    return "(function(){try{"
           "if(window.__snapmultiaceGreenGuard)return;"
           "window.__snapmultiaceGreenGuard=1;"
           "function txt(e){var a='';"
           "if(e.getAttribute)a=(e.getAttribute('aria-label')||'')"
           "+' '+(e.getAttribute('title')||'');"
           "return ((e.innerText||e.textContent||'')+' '+a)"
           ".trim().toLowerCase().replace(/\\s+/g,' ');}"
           "document.addEventListener('click',function(ev){"
           "try{"
           "if(!/\\/models\\/[0-9]/.test("
           "location.pathname.toLowerCase()))return;"
           "var el=ev.target;var main=null;"
           "for(var up=0;up<7&&el;up++){"
           "if(el.tagName&&(el.tagName==='BUTTON'||"
           "el.tagName==='A'||"
           "(el.getAttribute&&"
           "el.getAttribute('role')==='button'))){main=el;break;}"
           "el=el.parentElement;}"
           "if(!main)return;"
           "var t=txt(main);"
           "if(t.length===0||t.length>60)return;"
           "if(t.indexOf('bambu studio')<0)return;"
           "if(t.indexOf('ouvrir')<0&&t.indexOf('open')<0)"
           "return;"
           "var r=main.getBoundingClientRect();"
           "if(ev.target!==main&&r.width>120&&"
           "typeof ev.clientX==='number'&&"
           "ev.clientX>r.right-40)return;"
           "ev.preventDefault();ev.stopPropagation();"
           "if(ev.stopImmediatePropagation)"
           "ev.stopImmediatePropagation();"
           "var now=Date.now();"
           "if(window.__snapmultiaceGreenBusy&&"
           "now-window.__snapmultiaceGreenBusy<8000)return;"
           "window.__snapmultiaceGreenBusy=now;"
           "window.location.href="
           "'https://makerworld.com/?snapmultiace_green=1';"
           "}catch(e){}},true);"
           "}catch(e){}})();";
}

// Sentinel the green-button guard navigates to; intercepted
// and vetoed before anything loads, the page stays as it
// was, and the GUI runs the rev34 retrieve path.
inline bool makerworld_is_green_button_report(
    const std::string& url)
{
    const std::string marker = "snapmultiace_green=";
    const std::size_t at = url.find(marker);
    if (at == std::string::npos)
        return false;
    std::string value = url.substr(at + marker.size());
    const std::size_t cut = value.find_first_of("&#");
    if (cut != std::string::npos)
        value = value.substr(0, cut);
    return value == "1";
}

// --- Rev36: sign-in popup, never a blank model page -------
//
// What a new-window request (window.open / target=_blank)
// must become. The rev35 code loaded the popup address in
// the main view: a login window.open() starts on
// about:blank, so the model page turned blank and the
// login never appeared. Now: a trusted page (MakerWorld /
// Bambu sign-in redirects, Google/Apple identity pages,
// and the blank first address of a window.open the site
// navigates itself) gets a REAL separate popup window
// sharing the browser session, model page untouched
// underneath; a model file keeps the download
// interception; another site keeps the default browser;
// anything else is refused with a message. The main view
// is never navigated by a popup request again.
enum class MakerWorldNewWindow {
    Popup,            // real separate window, same session
    InterceptDownload,// model file: existing download path
    OpenExternal,     // other site: default browser
    Refuse,           // blob:/data:/javascript:/userinfo...
};

inline bool makerworld_is_blank_url(const std::string& url)
{
    return url.empty() || url == "about:blank";
}

inline MakerWorldNewWindow makerworld_new_window(
    const std::string& url)
{
    // window.open() with no address yet: the site navigates
    // the popup itself a moment later (the classic login
    // flow). It still needs its real popup window; loading
    // about:blank in the model page was the rev35 bug.
    if (makerworld_is_blank_url(url))
        return MakerWorldNewWindow::Popup;
    switch (makerworld_navigation(url)) {
    case MakerWorldNav::AllowPage:
    case MakerWorldNav::UpgradeHttps:
        return MakerWorldNewWindow::Popup;
    case MakerWorldNav::InterceptDownload:
        return MakerWorldNewWindow::InterceptDownload;
    case MakerWorldNav::OpenExternal:
        return MakerWorldNewWindow::OpenExternal;
    case MakerWorldNav::Unsupported:
    case MakerWorldNav::Block:
    default:
        return MakerWorldNewWindow::Refuse;
    }
}

// Is this popup address a sign-in page? Only used to word
// the status line and to reload the model page when the
// login window closes (so it comes back signed in); the
// login itself is entirely the site's own form.
inline bool makerworld_is_login_url(const std::string& url)
{
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    if (parsed.host == "accounts.google.com" ||
        parsed.host == "appleid.apple.com")
        return true;
    if (!makerworld_page_host_allowed(parsed.host))
        return false;
    if (parsed.host.rfind("login.", 0) == 0 ||
        parsed.host.rfind("auth.", 0) == 0 ||
        parsed.host.rfind("accounts.", 0) == 0)
        return true;
    const std::string path = makerworld_lower(parsed.path);
    return path.find("/login") != std::string::npos ||
           path.find("/sign-in") != std::string::npos ||
           path.find("/signin") != std::string::npos ||
           path.find("/sign_in") != std::string::npos ||
           path.find("/oauth") != std::string::npos ||
           path.find("/auth/") != std::string::npos;
}

// Address a plain fallback popup dialog may load by
// itself when the native popup handoff is unavailable
// (non-Windows, backend not ready): the trusted page,
// https-upgraded. Empty for a blank window.open (only the
// site can navigate that popup, through the native
// handoff) and for anything that is not a trusted page.
inline std::string makerworld_popup_fallback_url(
    const std::string& url)
{
    if (makerworld_is_blank_url(url))
        return std::string();
    if (makerworld_navigation(url) ==
        MakerWorldNav::AllowPage)
        return url;
    if (makerworld_navigation(url) ==
            MakerWorldNav::UpgradeHttps &&
        url.rfind("http://", 0) == 0)
        return "https://" + url.substr(7);
    return std::string();
}

inline std::string makerworld_popup_message(
    const std::string& url)
{
    if (makerworld_is_blank_url(url) ||
        makerworld_is_login_url(url))
        return "Fenêtre de connexion MakerWorld ouverte : "
               "connecte-toi dedans (page officielle, "
               "SnapMultiACE ne voit pas ton mot de passe), "
               "puis ferme-la : la page du modèle se "
               "rechargera connectée, bouton vert ensuite.";
    return "Page MakerWorld ouverte dans une fenêtre "
           "séparée : la page du modèle reste dessous, "
           "inchangée.";
}

inline std::string makerworld_popup_closed_message(
    bool login_seen)
{
    if (!login_seen)
        return std::string();
    return "Fenêtre de connexion fermée : page MakerWorld "
           "rechargée. Si tu es connecté, touche le bouton "
           "vert du modèle (ou la touche secours "
           "« Récupérer ce modèle sur le plateau ») : "
           "modèle converti pour la U1 sur Préparer.";
}

// Rev36 fluid link login -> green button: if the user had
// already touched the green button (or the rescue touch)
// and the site answered with the sign-in window instead of
// the file, that one request is remembered. When the login
// window closes and the model page has reloaded signed in,
// the retrieve is relaunched by itself, once, for the same
// model only: no second click, and never a surprise
// download when the user only signed in while browsing.
// A request older than this is stale and is dropped (the
// plain "touch the green button" message is shown instead).
inline constexpr long long kMakerWorldPendingRetrieveSeconds =
    15 * 60;

// Stable identity of a model page ("host/models/<id>"),
// language prefix and slug ignored, so the page reloaded
// after sign-in still matches the model the user asked
// for even if the site rewrites its address. Empty for
// anything that is not a model page.
inline std::string makerworld_model_key(const std::string& url)
{
    if (!makerworld_is_model_page(url))
        return std::string();
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    const std::string path = makerworld_lower(parsed.path);
    const std::size_t at = path.find("/models/");
    std::size_t id = at + 8; // strlen("/models/")
    std::string digits;
    while (id < path.size() &&
           std::isdigit(static_cast<unsigned char>(path[id])))
        digits += path[id++];
    if (digits.empty())
        return std::string();
    return parsed.host + "/models/" + digits;
}

// May the remembered green-button request resume now?
// Same model, still fresh, and not already resumed once
// (a second sign-in demand must not loop: the user then
// touches the green button again himself).
// Rev39: what a page load after the login window closed
// means for the remembered request. Resume only on the
// same model page, fresh, once. An intermediate load
// (redirect, home, login page again, another document
// first) must NOT consume the request -- rev38 cleared it
// on the first LOADED whatever it was, so a site redirect
// after sign-in silently lost the download ("the site
// does not answer"). Wait keeps it armed for the model
// page load; GiveUp is only stale / already resumed /
// no model remembered, said plainly by the GUI.
enum class MakerWorldResume {
    Resume, // same model, fresh, once: relaunch by itself
    Wait,   // not the model page yet: keep waiting for it
    GiveUp, // stale / already resumed: touch green again
};

inline MakerWorldResume makerworld_resume_decision(
    const std::string& pending_url,
    const std::string& current_url, long long age_seconds,
    bool already_resumed)
{
    const std::string pending = makerworld_model_key(pending_url);
    if (pending.empty() || already_resumed || age_seconds < 0 ||
        age_seconds > kMakerWorldPendingRetrieveSeconds)
        return MakerWorldResume::GiveUp;
    if (pending == makerworld_model_key(current_url))
        return MakerWorldResume::Resume;
    return MakerWorldResume::Wait;
}

inline bool makerworld_pending_retrieve_resume(
    const std::string& pending_url,
    const std::string& current_url, long long age_seconds,
    bool already_resumed)
{
    return makerworld_resume_decision(pending_url, current_url,
                                      age_seconds,
                                      already_resumed) ==
           MakerWorldResume::Resume;
}

// Status while an intermediate page loads after sign-in
// and the remembered model is still expected: said, not
// a silent wait.
inline std::string makerworld_resume_wait_message()
{
    return "Connexion MakerWorld terminée : retour au "
           "modèle en cours, la récupération repartira "
           "toute seule dès que sa page est affichée, "
           "modèle converti pour la U1 sur Préparer.";
}

// Status while the login window is open and a green-button
// request is waiting behind it: what happens next is said
// before the user signs in, not discovered after.
inline std::string makerworld_popup_pending_message()
{
    return "Fenêtre de connexion MakerWorld ouverte : "
           "connecte-toi dedans (page officielle, "
           "SnapMultiACE ne voit pas ton mot de passe), "
           "puis ferme-la : la récupération du modèle "
           "repartira toute seule, modèle converti pour "
           "la U1 sur Préparer, sans retoucher le bouton "
           "vert.";
}

// Popup status, pending-aware: with a green-button
// request waiting, the user is told it resumes by itself;
// without one, the plain sign-in wording is unchanged.
inline std::string makerworld_popup_message(
    const std::string& url, bool retrieve_pending);

inline std::string makerworld_popup_closed_pending_message()
{
    return "Fenêtre de connexion fermée : page du modèle "
           "rechargée connectée, récupération du modèle "
           "ensuite toute seule, sans retoucher le bouton "
           "vert.";
}

// Status when the remembered request actually relaunches
// after the signed-in reload.
inline std::string makerworld_resume_after_login_message()
{
    return "Connexion MakerWorld terminée : récupération "
           "du modèle relancée toute seule, il s'ouvrira "
           "converti pour la U1 sur le plateau Préparer, "
           "réglages du créateur gardés.";
}

inline std::string makerworld_popup_message(
    const std::string& url, bool retrieve_pending)
{
    if (retrieve_pending &&
        (makerworld_is_blank_url(url) ||
         makerworld_is_login_url(url)))
        return makerworld_popup_pending_message();
    return makerworld_popup_message(url);
}

// The one case no popup can be given here (blank
// window.open without the native handoff): said plainly,
// and the model page is still there -- never blanked.
inline std::string makerworld_popup_blank_message()
{
    return "MakerWorld a demandé une fenêtre de connexion "
           "vide que SnapMultiACE n'a pas pu ouvrir ici : "
           "la page du modèle est restée affichée (plus de "
           "page blanche). Retouche « Se connecter » dans "
           "la page, ou télécharge le .3mf toi-même et "
           "glisse-le dans SnapMultiACE, il sera converti "
           "pour la U1.";
}

// Rev39: sign-in popup that stays blank ("the site does
// not answer" in the login window). The native handoff can
// be refused after the dialog is shown, or the site never
// navigates its window.open(): rev38 then left a white
// window forever with a status saying to sign in inside
// it. Decision, pure: a popup still on about:blank after
// kMakerWorldPopupBlankSeconds gets the real MakerWorld
// home loaded in that same popup window (same session,
// "Se connecter" touchable there, no auth address guessed);
// still blank one more period after that fallback, the
// window is closed with a clear message and the model
// page (and any remembered green-button request) is kept
// for a manual retry. A popup showing any real page is
// never touched, however long the user takes to sign in.
inline constexpr long long kMakerWorldPopupBlankSeconds = 8;

enum class MakerWorldPopupWatch {
    Wait,     // real page, or blank but still young
    LoadHome, // blank too long: load MakerWorld home here
    GiveUp,   // still blank after the fallback: close, say it
};

inline MakerWorldPopupWatch makerworld_popup_watch(
    const std::string& current_url, long long age_seconds,
    bool fallback_tried)
{
    if (!makerworld_is_blank_url(current_url) ||
        age_seconds < kMakerWorldPopupBlankSeconds)
        return MakerWorldPopupWatch::Wait;
    return fallback_tried ? MakerWorldPopupWatch::GiveUp
                          : MakerWorldPopupWatch::LoadHome;
}

inline std::string makerworld_popup_stuck_message()
{
    return "MakerWorld n'a pas répondu dans la fenêtre de "
           "connexion : la page est chargée à nouveau "
           "dans cette fenêtre. Connecte-toi dedans "
           "(« Se connecter », page officielle, "
           "SnapMultiACE ne voit pas ton mot de passe), "
           "puis ferme la fenêtre : le modèle se "
           "récupérera converti pour la U1 sur Préparer.";
}

inline std::string makerworld_popup_giveup_message()
{
    return "MakerWorld ne répond pas dans la fenêtre de "
           "connexion, elle a été fermée : la page du "
           "modèle est restée affichée. Retouche le bouton "
           "vert du modèle ou « Se connecter » dans la "
           "page, ou télécharge le .3mf toi-même et "
           "glisse-le dans SnapMultiACE, il sera converti "
           "pour la U1.";
}

// Rev39: retrieve watchdog, longer than the page-fetch one
// because the script itself now waits for the SPA controls
// (~15 s) and the menu (~9 s) before giving up; the
// "not started" message must not fire while it still works.
inline constexpr long long kMakerWorldRetrieveWatchdogSeconds =
    35;

// --- Rev31: site health, said plainly ---------------------------

enum class MakerWorldSiteHealth {
    Unknown,
    Ok,
    Maintenance, // site down / maintenance page / refresh loop
    Blocked,     // anti-bot block page
    LoginWall,   // download needs the user's own sign-in
};

// Classify what the loaded page really is, from its URL,
// title and first visible text. Conservative on purpose: a
// normal model page (which merely shows a "Se connecter"
// header) is Ok; LoginWall needs a login URL or an explicit
// "log in to download" wording, Maintenance/Blocked need the
// site's own outage/block wording.
inline MakerWorldSiteHealth makerworld_site_health(
    const std::string& url, const std::string& title,
    const std::string& body_text)
{
    const std::string hay =
        makerworld_lower(title + "\n" + body_text.substr(0, 6000));
    auto has = [&hay](const char* needle) {
        return hay.find(needle) != std::string::npos;
    };
    if (has("under maintenance") || has("en maintenance") ||
        has("we'll be back") || has("we will be back") ||
        has("try refreshing") || has("refreshing your page") ||
        has("refresh the page and try again") ||
        has("service unavailable") ||
        has("temporarily unavailable") ||
        has("hors service") || has("site en maintenance"))
        return MakerWorldSiteHealth::Maintenance;
    if (has("you have been blocked") ||
        has("vous avez été bloqué") ||
        has("sorry, you have been blocked") ||
        has("just a moment") || has("cf-chl") ||
        has("attention required"))
        return MakerWorldSiteHealth::Blocked;
    const MakerWorldUrl parsed = makerworld_parse_url(url);
    const std::string path = makerworld_lower(parsed.path);
    if (path.find("/login") != std::string::npos ||
        path.find("/sign-in") != std::string::npos ||
        path.find("/signin") != std::string::npos ||
        has("log in to download") || has("sign in to download") ||
        has("connecte-toi pour télécharger") ||
        has("connectez-vous pour télécharger") ||
        has("connexion requise pour télécharger") ||
        has("login required to download"))
        return MakerWorldSiteHealth::LoginWall;
    if (!body_text.empty() || !title.empty())
        return MakerWorldSiteHealth::Ok;
    return MakerWorldSiteHealth::Unknown;
}

inline std::string makerworld_site_health_message(
    MakerWorldSiteHealth health)
{
    switch (health) {
    case MakerWorldSiteHealth::Maintenance:
        return "MakerWorld semble hors service ou en "
               "maintenance (c'est le site, pas SnapMultiACE) : "
               "le téléchargement ne peut pas partir pour le "
               "moment. Réessaie plus tard, ou télécharge le "
               "fichier toi-même et glisse le .3mf dans "
               "SnapMultiACE, il sera converti pour la U1.";
    case MakerWorldSiteHealth::Blocked:
        return "MakerWorld bloque l'affichage intégré "
               "(protection du site) : ce n'est pas "
               "SnapMultiACE. Télécharge le fichier toi-même "
               "et glisse le .3mf dans SnapMultiACE, il sera "
               "converti pour la U1.";
    case MakerWorldSiteHealth::LoginWall:
        return "MakerWorld demande une connexion pour "
               "télécharger ce modèle. Aucun compte n'est "
               "forcé : connecte-toi sur la page si tu le "
               "souhaites, puis touche « Récupérer ce modèle "
               "sur le plateau », ou télécharge le fichier "
               "toi-même et glisse le .3mf dans SnapMultiACE.";
    case MakerWorldSiteHealth::Ok:
    case MakerWorldSiteHealth::Unknown:
    default:
        return std::string();
    }
}

// Page load failed outright (no answer at all): the site may
// be down, said as such.
inline std::string makerworld_site_unreachable_message()
{
    return "Page MakerWorld injoignable : le site est "
           "peut-être hors service ou en maintenance, ou ta "
           "connexion a un souci. Réessaie dans quelques "
           "minutes, ou télécharge le fichier toi-même et "
           "glisse le .3mf dans SnapMultiACE, il sera "
           "converti pour la U1.";
}



// Health probe run on the loaded page only: reads the title
// and first visible text, classifies with the same wording
// as makerworld_site_health (kept in sync by test), and
// reports through the vetoed sentinel navigation, like the
// rev22 refusal sentinel. Once per document+URL: SPA moves
// re-probe, the same page never loops. No cookie, no form,
// no credential is read.
inline std::string makerworld_page_health_script()
{
    return "(function(){try{"
           "if(window.__snapmultiaceHealth===location.href)"
           "return;window.__snapmultiaceHealth=location.href;"
           "var t=((document.title||'')+'\\n'+"
           "(document.body?document.body.innerText:''))"
           ".slice(0,6000).toLowerCase();"
           "var kind='ok';"
           "if(/under maintenance|en maintenance|we'll be back|"
           "we will be back|try refreshing|refreshing your page|"
           "refresh the page and try again|service unavailable|"
           "temporarily unavailable|hors service|"
           "site en maintenance/.test(t))kind='maintenance';"
           "else if(/you have been blocked|"
           "vous avez été bloqué|just a moment|cf-chl|"
           "attention required/.test(t))kind='blocked';"
           "else if(/\\/login|\\/sign-in|\\/signin/"
           ".test(location.pathname.toLowerCase())||"
           "/log in to download|sign in to download|"
           "connecte-toi pour télécharger|"
           "connectez-vous pour télécharger|"
           "connexion requise pour télécharger|"
           "login required to download/.test(t))"
           "kind='login';"
           "if(kind!=='ok')window.location.href="
           "'https://makerworld.com/?snapmultiace_health='"
           "+kind;"
           "}catch(e){}})();";
}

// Sentinel the health probe navigates to; intercepted and
// vetoed before anything loads, the page stays as it was.
inline bool makerworld_is_health_report(const std::string& url,
                                        MakerWorldSiteHealth& health)
{
    const std::string marker = "snapmultiace_health=";
    const std::size_t at = url.find(marker);
    if (at == std::string::npos)
        return false;
    std::string kind = url.substr(at + marker.size());
    const std::size_t cut = kind.find_first_of("&#");
    if (cut != std::string::npos)
        kind = kind.substr(0, cut);
    if (kind == "maintenance")
        health = MakerWorldSiteHealth::Maintenance;
    else if (kind == "blocked")
        health = MakerWorldSiteHealth::Blocked;
    else if (kind == "login")
        health = MakerWorldSiteHealth::LoginWall;
    else
        return false;
    return true;
}

} // namespace multiace
