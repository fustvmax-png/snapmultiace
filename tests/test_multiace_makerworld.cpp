// Rev23 simulation: MakerWorld page under Snapmaker Cloud.
// Navigation decisions, download interception, safe file names,
// response classification (login wall never saved as a .3mf),
// clear French errors, and the rev23 Retour / Avancer /
// Recharger / Accueil buttons with SPA history. No account
// forced, public download only.
#include "../overlay/src/libslic3r/MultiAceMakerWorld.hpp"

#include <cassert>
#include <iostream>
#include <string>

using namespace multiace;

int main()
{
    // Home page: French UI -> French site, others -> root.
    assert(makerworld_home_url("fr_FR") == "https://makerworld.com/fr/");
    assert(makerworld_home_url("en_US") == "https://makerworld.com/");
    assert(makerworld_home_url("") == "https://makerworld.com/");

    // Real pages load in the view, incl. sign-in redirects.
    assert(makerworld_navigation("https://makerworld.com/fr/") ==
           MakerWorldNav::AllowPage);
    assert(makerworld_navigation(
               "https://makerworld.com/fr/models/123-loup") ==
           MakerWorldNav::AllowPage);
    assert(makerworld_navigation("https://www.bambulab.com/login") ==
           MakerWorldNav::AllowPage);
    assert(makerworld_navigation("https://accounts.google.com/o/oauth2") ==
           MakerWorldNav::AllowPage);
    assert(makerworld_navigation("about:blank") ==
           MakerWorldNav::AllowPage);

    // Public model downloads are intercepted wherever the site
    // serves them from (CDN host included), query string ignored.
    assert(makerworld_navigation(
               "https://cdn.example.net/files/Loup.3mf?sign=abc") ==
           MakerWorldNav::InterceptDownload);
    assert(makerworld_navigation(
               "https://makerworld.com/api/v1/instance/42/f3mf"
               "?type=download") == MakerWorldNav::InterceptDownload);
    assert(makerworld_navigation("https://makerworld.com/x/model.stl") ==
           MakerWorldNav::InterceptDownload);

    // Other sites go to the default browser, view untouched.
    assert(makerworld_navigation("https://example.com/page") ==
           MakerWorldNav::OpenExternal);
    assert(makerworld_navigation("https://makerworld.com.evil.example/") ==
           MakerWorldNav::OpenExternal);
    assert(makerworld_navigation("https://notmakerworld.com/") ==
           MakerWorldNav::OpenExternal);

    // http MakerWorld link is upgraded, never loaded in clear.
    assert(makerworld_navigation("http://makerworld.com/fr/") ==
           MakerWorldNav::UpgradeHttps);

    // blob/data downloads cannot be fetched publicly: clear stop.
    assert(makerworld_navigation("blob:https://makerworld.com/abc") ==
           MakerWorldNav::Unsupported);
    // Dangerous / credentialed URLs are blocked outright.
    assert(makerworld_navigation("javascript:alert(1)") ==
           MakerWorldNav::Block);
    assert(makerworld_navigation("file:///C:/secret.3mf") ==
           MakerWorldNav::Block);
    assert(makerworld_navigation(
               "https://user:pass@makerworld.com/fr/") ==
           MakerWorldNav::Block);

    // File names: site name wins, path and Windows-reserved
    // characters never survive, extension is .3mf/.stl only.
    assert(makerworld_download_filename(
               "https://cdn.example.net/a/b.3mf",
               "attachment; filename=\"Loup 15 cm.3mf\"") ==
           "Loup 15 cm.3mf");
    assert(makerworld_download_filename(
               "https://makerworld.com/api/v1/instance/42/f3mf",
               "attachment; filename*=UTF-8''Loup%20%C3%A9t%C3%A9.3mf") ==
           "Loup \xc3\xa9t\xc3\xa9.3mf");
    assert(makerworld_download_filename(
               "https://cdn.example.net/../../evil%3Aname.3mf", "") ==
           "evil-name.3mf");
    assert(makerworld_download_filename(
               "https://makerworld.com/api/v1/instance/42/f3mf", "") ==
           "f3mf.3mf");
    assert(makerworld_download_filename(
               "https://cdn.example.net/pack.zip",
               "attachment; filename=\"pack.zip\"")
               .empty());
    assert(makerworld_download_filename(
               "https://cdn.example.net/model.stl", "") == "model.stl");

    // Never overwrite a file already in the download folder.
    assert(makerworld_unique_filename("loup.3mf", {}) == "loup.3mf");
    assert(makerworld_unique_filename(
               "loup.3mf", {"loup.3mf", "loup (1).3mf"}) ==
           "loup (2).3mf");

    // Response classification: a real 3MF is a zip, whatever the
    // URL said; a login wall is never saved as a broken .3mf.
    const std::string zip = std::string("PK\x03\x04", 4) + "....";
    assert(makerworld_classify_download(200, "application/octet-stream",
                                        zip, 1234, false) ==
           MakerWorldDownload::Ok3mf);
    assert(makerworld_classify_download(401, "", "", 0, false) ==
           MakerWorldDownload::LoginRequired);
    assert(makerworld_classify_download(403, "", "blocked", 7, false) ==
           MakerWorldDownload::LoginRequired);
    assert(makerworld_classify_download(
               200, "text/html",
               "<!DOCTYPE html><html>Please sign in</html>", 40, false) ==
           MakerWorldDownload::LoginRequired);
    assert(makerworld_classify_download(200, "application/json",
                                        "{\"code\":401}", 12, false) ==
           MakerWorldDownload::NotModel);
    assert(makerworld_classify_download(404, "", "", 0, false) ==
           MakerWorldDownload::HttpError);
    assert(makerworld_classify_download(0, "", "", 0, false) ==
           MakerWorldDownload::HttpError);
    assert(makerworld_classify_download(200, "model/stl",
                                        "solid loup", 10, true) ==
           MakerWorldDownload::OkStl);
    assert(makerworld_classify_download(200, "application/octet-stream",
                                        "not a zip", 9, false) ==
           MakerWorldDownload::NotModel);
    assert(makerworld_classify_download(
               200, "application/octet-stream", zip,
               kMakerWorldMaxBytes + 1, false) ==
           MakerWorldDownload::TooLarge);

    // Clear French errors, no account demanded by us.
    const std::string login =
        makerworld_download_message(MakerWorldDownload::LoginRequired, 403);
    assert(login.find("Aucun compte n'est forcé") != std::string::npos);
    assert(login.find("glisse le .3mf") != std::string::npos);
    assert(makerworld_download_message(MakerWorldDownload::HttpError, 503)
               .find("503") != std::string::npos);
    assert(makerworld_download_message(MakerWorldDownload::Ok3mf, 200)
               .empty());


    // --- Rev22: A400M blocked on a static message in rev21 ---
    // Profile endpoint recognised (page asks it in its session),
    // signed file URL is a plain download, model page is neither.
    assert(makerworld_is_profile_endpoint(
        "https://makerworld.com/api/v1/design-service/instance/"
        "12345/f3mf?type=download"));
    assert(makerworld_is_profile_endpoint(
        "https://makerworld.com/api/v1/design-service/instance/"
        "12345/stl"));
    assert(!makerworld_is_profile_endpoint(
        "https://cdn.example.net/files/A400M.3mf?sign=abc"));
    assert(!makerworld_is_profile_endpoint(
        "https://makerworld.com/fr/models/123-a400m"));
    assert(makerworld_navigation(
               "https://makerworld.com/api/v1/design-service/"
               "instance/12345/stl") ==
           MakerWorldNav::InterceptDownload);
    // Refusal sentinel from the in-page fetch.
    std::string detail;
    assert(makerworld_is_page_fetch_error(
        "https://makerworld.com/?snapmultiace_dl_error=403",
        detail) && detail == "403");
    assert(!makerworld_is_page_fetch_error(
        "https://makerworld.com/fr/models/123-a400m", detail));
    // Profile JSON answer: name + signed URL followed once.
    MakerWorldProfileAnswer answer;
    assert(makerworld_parse_profile_answer(
        "{\"name\":\"A400M.3mf\",\"url\":\"https://cdn.example.net/"
        "a/A400M.3mf?sign=x\\u0026y=1\"}", answer));
    assert(answer.name == "A400M.3mf");
    assert(answer.url ==
           "https://cdn.example.net/a/A400M.3mf?sign=x&y=1");
    assert(makerworld_parse_profile_answer(
        "{\"data\":{\"name\":\"Loup.stl\",\"url\":"
        "\"https:\\/\\/cdn.example.net\\/f\\/abc\"}}", answer));
    assert(answer.name == "Loup.stl");
    // Refused answers: not JSON, http, credentials, not a model.
    assert(!makerworld_parse_profile_answer("<html>login</html>",
                                           answer));
    assert(!makerworld_parse_profile_answer(
        "{\"url\":\"http://cdn.example.net/a.3mf\"}", answer));
    assert(!makerworld_parse_profile_answer(
        "{\"url\":\"https://user:pass@cdn.example.net/a.3mf\"}",
        answer));
    assert(!makerworld_parse_profile_answer(
        "{\"name\":\"page.html\",\"url\":"
        "\"https://cdn.example.net/page\"}", answer));
    // Name announced by the site wins over a generic signed path.
    assert(makerworld_download_filename(
               "https://cdn.example.net/f/abc123", "",
               "A400M - plateau 1.3mf") == "A400M - plateau 1.3mf");
    // Anti-bot page is not misreported as a login wall.
    assert(makerworld_classify_download(
               403, "text/html",
               "<title>Just a moment...</title> cloudflare", 40,
               false) == MakerWorldDownload::BlockedBySite);
    // Visible progress, French format, no fake percentage.
    assert(makerworld_progress_text(0, 0).find("0,0 Mo") !=
           std::string::npos);
    const std::string prog =
        makerworld_progress_text(12u * 1024 * 1024,
                                 48u * 1024 * 1024);
    assert(prog.find("12,0 Mo / 48,0 Mo (25 %)") !=
           std::string::npos);
    assert(makerworld_progress_text(5u * 1024 * 1024, 0)
               .find('%') == std::string::npos);
    // Rev28: visible progress bar states, pure core.
    assert(makerworld_progress_percent(0, 0) == -1);
    assert(makerworld_progress_percent(1, 4) == 25);
    assert(makerworld_progress_percent(9, 4) == 100);
    {
        const auto prep = makerworld_progress(
            MakerWorldProgressPhase::Preparing);
        assert(prep.visible && prep.indeterminate &&
               prep.cancellable && prep.percent == -1);
        const auto dl = makerworld_progress(
            MakerWorldProgressPhase::Downloading,
            12u * 1024 * 1024, 48u * 1024 * 1024);
        assert(dl.visible && !dl.indeterminate && dl.cancellable &&
               dl.percent == 25 &&
               dl.label.find("12,0 Mo / 48,0 Mo (25 %)") !=
                   std::string::npos);
        const auto chunked = makerworld_progress(
            MakerWorldProgressPhase::Downloading,
            5u * 1024 * 1024, 0);
        assert(chunked.visible && chunked.indeterminate &&
               chunked.percent == -1 &&
               chunked.label.find('%') == std::string::npos &&
               chunked.label.find("5,0 Mo") != std::string::npos);
        const auto conv = makerworld_progress(
            MakerWorldProgressPhase::Converting,
            48u * 1024 * 1024, 48u * 1024 * 1024);
        assert(conv.visible && !conv.indeterminate &&
               !conv.cancellable && conv.percent == 100 &&
               conv.label.find("48,0 Mo") != std::string::npos &&
               conv.label.find("conversion pour la U1") !=
                   std::string::npos &&
               conv.label.find("plateau") != std::string::npos);
        const auto done = makerworld_progress(
            MakerWorldProgressPhase::Done);
        assert(done.visible && done.percent == 100 &&
               !done.cancellable);
        const auto hidden = makerworld_progress(
            MakerWorldProgressPhase::Hidden);
        assert(!hidden.visible && !hidden.cancellable);
    }
    // Stall watchdog decision.
    assert(!makerworld_download_stalled(1000, 1000));
    assert(!makerworld_download_stalled(1044, 1000));
    assert(makerworld_download_stalled(1045, 1000));
    assert(makerworld_download_message(MakerWorldDownload::Stalled, 0)
               .find("45 secondes") != std::string::npos);
    assert(makerworld_download_message(
               MakerWorldDownload::Cancelled, 0)
               .find("annulé") != std::string::npos);
    assert(makerworld_download_message(
               MakerWorldDownload::BlockedBySite, 403)
               .find("protection du site") != std::string::npos);

    // --- Rev23: home detection, SPA history, button states ---
    assert(makerworld_is_home_url("https://makerworld.com/"));
    assert(makerworld_is_home_url("https://makerworld.com/fr/"));
    assert(makerworld_is_home_url("https://makerworld.com/fr"));
    assert(makerworld_is_home_url("https://www.makerworld.com/en/"));
    assert(!makerworld_is_home_url(
        "https://makerworld.com/fr/models/123-loup"));
    assert(!makerworld_is_home_url(
        "https://makerworld.com/fr/search/models?keyword=loup"));
    assert(!makerworld_is_home_url("https://example.com/fr/"));
    assert(!makerworld_is_home_url("about:blank"));

    // SPA walk: home -> search -> model, all pushState (observed
    // by polling), then native Retour / Avancer landings.
    MakerWorldHistory hist;
    assert(!hist.can_back() && !hist.can_forward());
    hist.observe("about:blank"); // never an entry
    hist.observe("https://makerworld.com/fr/");
    hist.observe("https://makerworld.com/fr/"); // poll, same page
    assert(hist.size() == 1 && !hist.can_back());
    hist.observe("https://makerworld.com/fr/search/models"
                 "?keyword=loup");
    hist.observe("https://makerworld.com/fr/models/123-loup");
    assert(hist.size() == 3 && hist.can_back() &&
           !hist.can_forward());
    // replaceState on the model page (tab query): no new step.
    hist.observe("https://makerworld.com/fr/models/123-loup"
                 "?tab=comments");
    assert(hist.size() == 3);
    // Native Retour: observed URL is the previous entry.
    hist.observe("https://makerworld.com/fr/search/models"
                 "?keyword=loup");
    assert(hist.can_back() && hist.can_forward());
    // Native Avancer: observed URL is the next entry (query kept).
    hist.observe("https://makerworld.com/fr/models/123-loup"
                 "?tab=comments");
    assert(hist.can_back() && !hist.can_forward());
    // Retour then a new page: forward entries are truncated.
    hist.observe("https://makerworld.com/fr/search/models"
                 "?keyword=loup");
    hist.observe("https://makerworld.com/fr/models/456-ours");
    assert(hist.can_back() && !hist.can_forward());
    assert(hist.current().find("456-ours") != std::string::npos);
    // Downloads / sentinel / external never become entries.
    hist.observe("https://cdn.example.net/files/Loup.3mf");
    hist.observe("https://makerworld.com/?snapmultiace_dl_error=403");
    hist.observe("https://example.com/page");
    assert(hist.current().find("456-ours") != std::string::npos);
    // Fallback targets peek only: the index moves when the
    // loaded page is observed, a failed load changes nothing.
    assert(hist.back_target().find("keyword=loup") !=
           std::string::npos);
    assert(hist.forward_target().empty());
    hist.observe(hist.back_target()); // fallback load landed
    assert(hist.can_forward());
    assert(hist.forward_target().find("456-ours") !=
           std::string::npos);
    hist.observe(hist.forward_target());
    assert(!hist.can_forward());

    // Button states: no view -> all off; awaiting file -> all off.
    MakerWorldNavButtons btn = makerworld_nav_buttons(
        false, false, "", false, false, false, false, false);
    assert(!btn.back && !btn.forward && !btn.reload && !btn.home);
    btn = makerworld_nav_buttons(
        true, true, "https://makerworld.com/fr/models/123-loup",
        true, false, true, false, true);
    assert(!btn.back && !btn.forward && !btn.reload && !btn.home);
    // Rev27: with a view, all four buttons are always active
    // (greyed buttons read as dead in the real build); a
    // click with nowhere to go says so in the status line.
    btn = makerworld_nav_buttons(true, true, "about:blank",
                                 false, false, false, false, false);
    assert(btn.back && btn.forward && btn.reload && btn.home);
    btn = makerworld_nav_buttons(true, true,
                                 "https://makerworld.com/fr/",
                                 true, false, false, false, false);
    assert(btn.back && btn.forward && btn.reload && btn.home);
    btn = makerworld_nav_buttons(
        true, true, "https://makerworld.com/fr/models/123-loup",
        false, false, true, false, false);
    assert(btn.back && btn.forward && btn.reload && btn.home);

    // --- Rev26: page-fetch audit, timeouts, navigation fallback --
    // JS escaping: quote, backslash, newline and "</script>"
    // can never break out of the string literal.
    assert(makerworld_js_string_escape("a\"b\\c\nd") ==
           "a\\\"b\\\\c\\nd");
    assert(makerworld_js_string_escape("</script>") ==
           "\\u003c/script>");
    const std::string script = makerworld_page_fetch_script(
        "https://makerworld.com/api/v1/design-service/instance/"
        "42/f3mf?type=download");
    assert(script.find("AbortController") != std::string::npos);
    assert(script.find("20000") != std::string::npos);
    assert(script.find("credentials:'include'") !=
           std::string::npos);
    assert(script.find("snapmultiace_dl_error=") !=
           std::string::npos);
    assert(script.find("'timeout'") != std::string::npos);
    assert(script.find("'reseau'") != std::string::npos);
    assert(script.find("download_url") != std::string::npos);
    assert(script.find("document.cookie") == std::string::npos);
    // Fallback matrix: timeout/network/shape/transient server
    // fall back once to navigation; login and 404 never do.
    assert(makerworld_page_fetch_fallback("timeout"));
    assert(makerworld_page_fetch_fallback("reseau"));
    assert(makerworld_page_fetch_fallback("non-json"));
    assert(makerworld_page_fetch_fallback("sans-lien"));
    assert(makerworld_page_fetch_fallback("script-refuse"));
    assert(makerworld_page_fetch_fallback("503"));
    assert(makerworld_page_fetch_fallback("429"));
    assert(!makerworld_page_fetch_fallback("401"));
    assert(!makerworld_page_fetch_fallback("403"));
    assert(!makerworld_page_fetch_fallback("404"));
    assert(!makerworld_page_fetch_fallback("timeout-navigation"));
    assert(!makerworld_page_fetch_fallback(""));
    // Timeout message says timeout; login keeps its message.
    assert(makerworld_page_fetch_message("timeout")
               .find("délai dépassé") != std::string::npos);
    assert(makerworld_page_fetch_message("timeout-navigation")
               .find("délai dépassé") != std::string::npos);
    assert(makerworld_page_fetch_message("403")
               .find("Aucun compte n'est forcé") !=
           std::string::npos);
    // First-byte deadline: silent connexion stopped at 20 s,
    // flowing download keeps the 45 s stall rule.
    assert(makerworld_download_timeout(1019, 1000, 1000, false) ==
           MakerWorldTimeout::None);
    assert(makerworld_download_timeout(1020, 1000, 1000, false) ==
           MakerWorldTimeout::NoAnswer);
    assert(makerworld_download_timeout(1044, 1000, 1000, true) ==
           MakerWorldTimeout::None);
    assert(makerworld_download_timeout(1045, 1000, 1000, true) ==
           MakerWorldTimeout::Stalled);
    assert(makerworld_download_message(MakerWorldDownload::NoAnswer,
                                       0)
               .find("connexion au site sans réponse") !=
           std::string::npos);
    assert(makerworld_download_message(MakerWorldDownload::NoAnswer,
                                       0)
               .find("20 secondes") != std::string::npos);
    assert(kMakerWorldPageFetchTimeoutSeconds == 20);
    assert(kMakerWorldPageWatchdogSeconds == 25);
    assert(kMakerWorldFirstByteTimeoutSeconds == 20);

    // --- Rev27: authoritative history, explicit navigation ---
    // Walk home -> search -> model (SPA), then the buttons.
    MakerWorldHistory nav;
    assert(nav.begin_back().empty());
    assert(nav.begin_forward().empty());
    assert(nav.begin_home("https://makerworld.com/fr/") ==
           "https://makerworld.com/fr/");
    assert(nav.pending());
    // Poll still sees about:blank / old page: stack untouched.
    nav.observe("about:blank");
    assert(nav.pending() && nav.size() == 1);
    nav.observe_loaded("https://makerworld.com/fr/");
    assert(!nav.pending() && !nav.can_back());
    nav.observe("https://makerworld.com/fr/search/models"
                "?keyword=loup");
    nav.observe("https://makerworld.com/fr/models/123-loup");
    assert(nav.size() == 3 && nav.can_back() &&
           !nav.can_forward());
    // Retour: index moves at click, exact target returned.
    assert(nav.begin_back().find("keyword=loup") !=
           std::string::npos);
    assert(nav.can_back() && nav.can_forward());
    // Intermediate redirect seen by polling never pushes a
    // phantom page; final load confirms the entry.
    nav.observe("https://makerworld.com/fr/models/123-loup");
    assert(nav.pending() && nav.size() == 3);
    nav.observe_loaded("https://makerworld.com/fr/search/models"
                       "?keyword=loup");
    assert(!nav.pending() && nav.can_forward());
    // Avancer back to the model.
    assert(nav.begin_forward().find("123-loup") !=
           std::string::npos);
    nav.observe_loaded("https://makerworld.com/fr/models/"
                       "123-loup");
    assert(!nav.can_forward());
    // Accueil reuses the home entry: Avancer returns to the
    // search, Retour at home then has nowhere to go.
    assert(nav.begin_home("https://makerworld.com/fr/") ==
           "https://makerworld.com/fr/");
    nav.observe_loaded("https://makerworld.com/fr/");
    assert(!nav.can_back() && nav.can_forward());
    assert(nav.begin_back().empty());
    assert(nav.begin_forward().find("keyword=loup") !=
           std::string::npos);
    nav.observe_loaded("https://makerworld.com/fr/search/"
                       "models?keyword=loup");
    // Reload: same entry, redirect landing replaces it.
    assert(nav.begin_reload(nav.current()) == nav.current());
    nav.observe_loaded("https://makerworld.com/fr/search/"
                       "models?keyword=loup");
    assert(nav.size() == 3 && !nav.pending());
    // Reload from blank: nowhere, GUI loads home instead.
    MakerWorldHistory blank;
    assert(blank.begin_reload("about:blank").empty());
    // Pending load that never lands expires by polling and
    // the stack self-heals on the page actually shown.
    MakerWorldHistory stuck;
    stuck.observe("https://makerworld.com/fr/");
    stuck.observe("https://makerworld.com/fr/models/123-loup");
    assert(stuck.begin_back() == "https://makerworld.com/fr/");
    for (int i = 0; i < 60; ++i)
        stuck.observe("https://makerworld.com/fr/models/"
                      "123-loup");
    assert(!stuck.pending());
    assert(stuck.current().find("123-loup") !=
           std::string::npos);
    // Redirect on a button load replaces the entry, no push.
    MakerWorldHistory redir;
    redir.observe("https://makerworld.com/fr/");
    redir.observe("https://makerworld.com/fr/models/123-loup");
    redir.begin_back();
    redir.observe_loaded("https://makerworld.com/fr/");
    assert(redir.size() == 2 && redir.can_forward());
    // Every click says something, nowhere-to-go included.
    assert(makerworld_nav_message(MakerWorldNavAction::Back)
               .find("Retour") != std::string::npos);
    assert(makerworld_nav_message(MakerWorldNavAction::NoBack)
               .find("première page") != std::string::npos);
    assert(makerworld_nav_message(MakerWorldNavAction::NoForward)
               .find("aucune page") != std::string::npos);
    assert(makerworld_nav_message(MakerWorldNavAction::Reload)
               .find("Rechargement") != std::string::npos);
    assert(makerworld_nav_message(MakerWorldNavAction::Home)
               .find("MakerWorld") != std::string::npos);


    // Rev29 native download decision: blob / disposition /
    // signed URL model files accepted, everything else refused.
    assert(makerworld_native_download(
               "blob:https://makerworld.com/abc-123",
               "La Cosa Bella Santa.3mf") ==
           MakerWorldNativeDownload::Model);
    assert(makerworld_native_download(
               "https://cdn.example.com/signed?token=x",
               "sonic.stl") == MakerWorldNativeDownload::Model);
    assert(makerworld_native_download(
               "https://cdn.example.com/model.3mf?sig=x", "") ==
           MakerWorldNativeDownload::Model);
    assert(makerworld_native_download(
               "https://makerworld.com/api/v1/design-service/"
               "instance/42/f3mf",
               "") == MakerWorldNativeDownload::Model);
    assert(makerworld_native_download(
               "blob:https://makerworld.com/abc", "notice.pdf") ==
           MakerWorldNativeDownload::Refuse);
    assert(makerworld_native_download(
               "https://makerworld.com/fr/models/123", "") ==
           MakerWorldNativeDownload::Refuse);
    assert(makerworld_native_is_stl("blob:x", "a.stl"));
    assert(!makerworld_native_is_stl("blob:x", "a.3mf"));
    // JSON-landed fallback script follows the signed URL only.
    const std::string json_script =
        makerworld_page_json_redirect_script();
    assert(json_script.find("innerText") != std::string::npos);
    assert(json_script.find("JSON.parse") != std::string::npos);
    assert(json_script.find("https://") != std::string::npos);
    assert(json_script.find("snapmultiace_dl_error") !=
           std::string::npos);
    // .cn hosts are the real site too, download + page.
    assert(makerworld_navigation(
               "https://makerworld.com.cn/fr/models/123") ==
           MakerWorldNav::AllowPage);
    assert(makerworld_is_profile_endpoint(
        "https://makerworld.com.cn/api/instance/42/f3mf"));

    // Rev30 isolation/recovery: after a MakerWorld download
    // click the MultiACE tab was white until restart (rev29).
    // Healthy loaded page: repaint only, state kept -- and a
    // MakerWorld download in progress alone never reloads it.
    {
        MultiAceTabState s;
        s.page_loaded = true;
        s.expected_url = "http://192.168.1.50/multiace/";
        s.current_url = "http://192.168.1.50/multiace/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        s.makerworld_downloading = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        // Sub-path / no-slash redirect of the stock site: healthy.
        s.current_url = "http://192.168.1.50/multiace";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        s.current_url = "http://192.168.1.50/multiace/#/ace";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Repaint);
        // The rev29 symptom: view blanked while hidden.
        s.current_url = "about:blank";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.current_url = "";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.current_url = "https://makerworld.com/fr/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
    }
    // Marked dirty at download end / error / process failure:
    // automatic reload on activation, download or not (the
    // reload touches only the MultiACE view).
    {
        MultiAceTabState s;
        s.page_loaded = true;
        s.needs_reload = true;
        s.expected_url = "http://100.64.0.2/multiace/";
        s.current_url = s.expected_url;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.makerworld_downloading = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.needs_reload = false;
        s.load_failed = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.load_failed = false;
        s.force_reload = true;
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
    }
    // Never loaded: load. Pending load: left alone (restarting
    // it on every tab switch would keep it white), watchdog
    // bounds it instead.
    {
        MultiAceTabState s;
        s.expected_url = "http://192.168.1.50/multiace/";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Reload);
        s.load_pending = true;
        s.current_url = "about:blank";
        assert(multiace_tab_action(s) ==
               MultiAceTabAction::Keep);
        assert(!multiace_tab_load_timed_out(true, 1000, 1000));
        assert(!multiace_tab_load_timed_out(
            true, 1000, 1000 + kMultiAceTabLoadTimeoutMs - 1));
        assert(multiace_tab_load_timed_out(
            true, 1000, 1000 + kMultiAceTabLoadTimeoutMs));
        assert(!multiace_tab_load_timed_out(false, 1000, 999999));
    }
    // Bounded auto-reload while shown; hidden tab never loaded
    // in the background; unreachable printer ends manual.
    assert(multiace_tab_auto_reload_allowed(true, false, true, 0));
    assert(multiace_tab_auto_reload_allowed(
        true, false, true, kMultiAceTabMaxAutoReloads - 1));
    assert(!multiace_tab_auto_reload_allowed(
        true, false, true, kMultiAceTabMaxAutoReloads));
    assert(!multiace_tab_auto_reload_allowed(true, false, false, 0));
    assert(!multiace_tab_auto_reload_allowed(true, true, true, 0));
    assert(!multiace_tab_auto_reload_allowed(false, false, true, 0));
    // Progress throttle: native events cannot starve other
    // views; percent changes and 100 % always show.
    {
        const MakerWorldProgress dl = makerworld_progress(
            MakerWorldProgressPhase::Downloading, 25, 100);
        assert(makerworld_progress_should_show(-2, "", 0, dl, 10));
        assert(!makerworld_progress_should_show(
            25, dl.label, 1000, dl, 1100));
        assert(makerworld_progress_should_show(
            25, dl.label, 1000, dl,
            1000 + kMakerWorldProgressMinIntervalMs));
        const MakerWorldProgress dl26 = makerworld_progress(
            MakerWorldProgressPhase::Downloading, 26, 100);
        assert(makerworld_progress_should_show(
            25, dl.label, 1000, dl26, 1010));
        const MakerWorldProgress conv = makerworld_progress(
            MakerWorldProgressPhase::Converting, 100, 100);
        assert(makerworld_progress_should_show(
            99, dl.label, 1000, conv, 1001));
        const MakerWorldProgress prep = makerworld_progress(
            MakerWorldProgressPhase::Preparing);
        assert(!makerworld_progress_should_show(
            -1, prep.label, 1000, prep, 1100));
        assert(makerworld_progress_should_show(
            -1, "autre", 1000, prep, 1100));
    }

    // --- Rev33: native retrieve button -----------------------
    // Only on a model page (any language prefix, .com/.com.cn),
    // never on home/search/login or another site.
    assert(makerworld_is_model_page(
        "https://makerworld.com/fr/models/123-loup"));
    assert(makerworld_is_model_page(
        "https://makerworld.com/en/models/123-loup"
        "#profileId-456"));
    assert(makerworld_is_model_page(
        "https://makerworld.com.cn/models/123"));
    assert(!makerworld_is_model_page("https://makerworld.com/fr/"));
    assert(!makerworld_is_model_page(
        "https://makerworld.com/fr/search/models?keyword=loup"));
    assert(!makerworld_is_model_page(
        "https://makerworld.com/fr/models/loup"));
    assert(!makerworld_is_model_page(
        "https://example.com/fr/models/123-loup"));
    assert(!makerworld_is_model_page(
        "http://makerworld.com/fr/models/123-loup"));
    assert(!makerworld_is_model_page("about:blank"));
    // Rev34: the script does the user's two clicks itself --
    // arrow menu beside "Ouvrir dans Bambu Studio" / "Open in
    // Bambu Studio", then "Telecharger en 3MF" / "Download
    // 3MF" when it shows (polled), STL/CAD and app labels
    // excluded, rev33 fallbacks kept -- and reports the
    // refusal sentinel when there is none. The Bambu Studio
    // button itself is never clicked. No cookie is read.
    {
        const std::string script =
            makerworld_native_retrieve_script();
        for (const char* needle :
             {"ouvrir", "open", "bambu studio", "3mf",
              "télécharger", "telecharger", "download",
              "aria-haspopup", "elementFromPoint", "setTimeout",
              "waitMenu(60", "findToggle", "find3mf",
              "pointerdown", "mousedown", "pointerup",
              "mouseup", "press(toggle)", "waitControls(60)",
              "/instance/", "f3mf", "application", "stl",
              ".click()", "native-not-found",
              "snapmultiace_dl_error="})
            assert(script.find(needle) != std::string::npos);
        // Direct 3MF first, menu second, fallback last.
        assert(script.find("var direct=find3mf()") <
               script.find("var main=findBambu()"));
        assert(script.find("press(toggle)") <
               script.rfind("fallback();"));
        // Never the Bambu Studio button itself.
        assert(script.find("main.click") == std::string::npos);
        assert(script.find("press(main") == std::string::npos);
        assert(script.find("document.cookie") ==
               std::string::npos);
        assert(script.find("api/v1") == std::string::npos);
    }
    // Messages: not a model page, nothing started, hint --
    // all name the native button and the kept settings.
    assert(makerworld_retrieve_not_model_message().find(
               "Récupérer ce modèle sur le plateau") !=
           std::string::npos);
    assert(makerworld_retrieve_no_start_message().find(
               "n'a pas démarré") != std::string::npos);
    assert(makerworld_retrieve_hint().find(
               "réglages du créateur gardés") !=
           std::string::npos);
    // Rev35: hint names the diverted green button, the
    // Prepare plate and the rescue touch.
    assert(makerworld_retrieve_hint().find("bouton vert") !=
           std::string::npos);
    assert(makerworld_retrieve_hint().find(
               "Bambu Studio ne s'ouvre pas") !=
           std::string::npos);
    assert(makerworld_retrieve_hint().find("Touche secours") !=
           std::string::npos);
    assert(makerworld_retrieve_no_start_message().find(
               "touche secours") != std::string::npos);
    assert(makerworld_page_fetch_message("native-not-found")
               .find("pas de bouton de téléchargement") !=
           std::string::npos);
    assert(makerworld_page_fetch_message("native-not-found")
               .find("Télécharger en 3MF") != std::string::npos);
    assert(makerworld_retrieve_no_start_message()
               .find("Télécharger en 3MF") != std::string::npos);
    assert(!makerworld_page_fetch_fallback("native-not-found"));
    // --- Rev31: site health, said plainly -------------------
    assert(makerworld_site_health(
               "https://makerworld.com/fr/models/1-loup",
               "Loup - MakerWorld",
               "Se connecter Télécharger le modèle") ==
           MakerWorldSiteHealth::Ok);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/",
               "Under Maintenance",
               "This tool is currently under maintenance. "
               "We'll be back online shortly.") ==
           MakerWorldSiteHealth::Maintenance);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/models/1",
               "MakerWorld",
               "An error occurred, try refreshing your page") ==
           MakerWorldSiteHealth::Maintenance);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/", "Just a moment...",
               "Checking your browser") ==
           MakerWorldSiteHealth::Blocked);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/login", "Connexion",
               "") == MakerWorldSiteHealth::LoginWall);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/models/1", "Loup",
               "Log in to download this model") ==
           MakerWorldSiteHealth::LoginWall);
    assert(makerworld_site_health(
               "https://makerworld.com/fr/", "", "") ==
           MakerWorldSiteHealth::Unknown);
    // Messages name the site, not SnapMultiACE, and offer
    // the drag-in fallback (rev33: no browser route anymore);
    // Ok/Unknown stay silent.
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::Maintenance)
               .find("hors service") != std::string::npos);
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::Maintenance)
               .find("pas SnapMultiACE") != std::string::npos);
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::Blocked)
               .find("glisse le .3mf") != std::string::npos);
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::Blocked)
               .find("navigateur") == std::string::npos);
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::LoginWall)
               .find("Aucun compte n'est forcé") !=
           std::string::npos);
    assert(makerworld_site_health_message(
               MakerWorldSiteHealth::Ok)
               .empty());
    assert(makerworld_site_unreachable_message().find(
               "hors service") != std::string::npos);
    assert(makerworld_site_unreachable_message().find(
               "navigateur") == std::string::npos);
    // Health probe script stays in sync with the classifier
    // wording and reports via the vetoed sentinel only.
    {
        const std::string script =
            makerworld_page_health_script();
        for (const char* needle :
             {"under maintenance", "en maintenance",
              "try refreshing", "hors service",
              "you have been blocked", "just a moment",
              "log in to download",
              "snapmultiace_health=", "__snapmultiaceHealth"})
            assert(script.find(needle) != std::string::npos);
        MakerWorldSiteHealth health;
        assert(makerworld_is_health_report(
            "https://makerworld.com/?snapmultiace_health="
            "maintenance",
            health));
        assert(health == MakerWorldSiteHealth::Maintenance);
        assert(makerworld_is_health_report(
            "https://makerworld.com/?snapmultiace_health=login"
            "&x=1",
            health));
        assert(health == MakerWorldSiteHealth::LoginWall);
        assert(!makerworld_is_health_report(
            "https://makerworld.com/fr/models/1", health));
        assert(!makerworld_is_health_report(
            "https://makerworld.com/?snapmultiace_health=ok",
            health));
    }

    // --- Rev35: green button recovered into SnapMultiACE --
    // Capture-phase guard on the model page only: the click
    // on "Ouvrir dans Bambu Studio" / "Open in Bambu Studio"
    // is stopped before the site handler and reported via
    // the vetoed sentinel; arrow/chevron, menu items and
    // other controls are left alone; double click swallowed
    // for 8 s; no cookie read, no label rewritten.
    {
        const std::string script =
            makerworld_green_button_guard_script();
        for (const char* needle :
             {"__snapmultiaceGreenGuard", "addEventListener",
              "'click'", "true)", "\\/models\\/", "[0-9]",
              "bambu studio", "ouvrir", "open",
              "preventDefault", "stopPropagation",
              "stopImmediatePropagation",
              "__snapmultiaceGreenBusy", "8000",
              "snapmultiace_green=1", "getBoundingClientRect",
              "clientX", "r.right-40"})
            assert(script.find(needle) != std::string::npos);
        // The guard never clicks anything itself: the GUI
        // retrieve path (rev34) does the site's two clicks.
        assert(script.find(".click()") == std::string::npos);
        assert(script.find("document.cookie") ==
               std::string::npos);
        assert(script.find("innerText=") == std::string::npos);
        assert(script.find("textContent=") == std::string::npos);
        // Sentinel parser: exact value only.
        assert(makerworld_is_green_button_report(
            "https://makerworld.com/?snapmultiace_green=1"));
        assert(makerworld_is_green_button_report(
            "https://makerworld.com/?snapmultiace_green=1&x=2"));
        assert(!makerworld_is_green_button_report(
            "https://makerworld.com/?snapmultiace_green=0"));
        assert(!makerworld_is_green_button_report(
            "https://makerworld.com/fr/models/1-loup"));
        assert(!makerworld_is_green_button_report(
            "https://makerworld.com/?snapmultiace_health=login"));
    }


    // --- Rev36: sign-in popup, never a blank model page --
    // A login window.open() starts on about:blank and the
    // site navigates the popup itself; rev35 loaded that
    // blank address into the model page. Now every popup
    // decision keeps the main view untouched: trusted
    // pages (blank included) get a real popup window,
    // downloads keep interception, other sites the
    // default browser, the rest is refused.
    {
        using NW = MakerWorldNewWindow;
        assert(makerworld_new_window("about:blank") ==
               NW::Popup);
        assert(makerworld_new_window("") == NW::Popup);
        assert(makerworld_new_window(
                   "https://makerworld.com/fr/sign-in") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "https://www.bambulab.com/fr/login") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "https://accounts.google.com/o/oauth2") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "https://appleid.apple.com/auth/authorize") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "http://makerworld.com/fr/login") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "https://makerworld.com/fr/models/1-loup") ==
               NW::Popup);
        assert(makerworld_new_window(
                   "https://cdn.example.net/Loup.3mf") ==
               NW::InterceptDownload);
        assert(makerworld_new_window(
                   "https://example.com/page") ==
               NW::OpenExternal);
        assert(makerworld_new_window(
                   "https://makerworld.com.evil.example/") ==
               NW::OpenExternal);
        assert(makerworld_new_window("javascript:alert(1)") ==
               NW::Refuse);
        assert(makerworld_new_window(
                   "blob:https://makerworld.com/abc") ==
               NW::Refuse);
        assert(makerworld_new_window(
                   "https://user:pass@makerworld.com/") ==
               NW::Refuse);
        // Login detection words the status + reload only.
        assert(makerworld_is_login_url(
            "https://makerworld.com/fr/sign-in?next=/fr"));
        assert(makerworld_is_login_url(
            "https://bambulab.com/login"));
        assert(makerworld_is_login_url(
            "https://login.bambulab.com/"));
        assert(makerworld_is_login_url(
            "https://accounts.google.com/signin"));
        assert(!makerworld_is_login_url(
            "https://makerworld.com/fr/models/1-loup"));
        assert(!makerworld_is_login_url(
            "https://example.com/login"));
        assert(!makerworld_is_login_url("about:blank"));
        // Fallback dialog may load a trusted address only;
        // blank / external / download / refused load
        // nothing by themselves.
        assert(makerworld_popup_fallback_url(
                   "https://makerworld.com/fr/sign-in") ==
               "https://makerworld.com/fr/sign-in");
        assert(makerworld_popup_fallback_url(
                   "http://makerworld.com/fr/login") ==
               "https://makerworld.com/fr/login");
        assert(makerworld_popup_fallback_url("about:blank")
                   .empty());
        assert(makerworld_popup_fallback_url("").empty());
        assert(makerworld_popup_fallback_url(
                   "https://example.com/login")
                   .empty());
        assert(makerworld_popup_fallback_url(
                   "https://cdn.example.net/Loup.3mf")
                   .empty());
        // Messages: login window named, password never
        // seen by us, closing reloads signed in, blank
        // failure says the model page stayed displayed.
        assert(makerworld_popup_message("about:blank")
                   .find("Fenêtre de connexion") !=
               std::string::npos);
        assert(makerworld_popup_message(
                   "https://bambulab.com/login")
                   .find("ne voit pas ton mot de passe") !=
               std::string::npos);
        assert(makerworld_popup_message(
                   "https://makerworld.com/fr/models/1")
                   .find("fenêtre séparée") !=
               std::string::npos);
        assert(makerworld_popup_closed_message(true)
                   .find("bouton vert") !=
               std::string::npos);
        assert(makerworld_popup_closed_message(true)
                   .find("converti pour la U1 sur "
                         "Préparer") != std::string::npos);
        assert(makerworld_popup_closed_message(false)
                   .empty());
        assert(makerworld_popup_blank_message().find(
                   "plus de page blanche") !=
               std::string::npos);
        assert(makerworld_popup_blank_message().find(
                   "glisse-le") != std::string::npos);
        // Fluid link login -> green button: a request made
        // before sign-in resumes by itself after the
        // signed-in reload, same model only, fresh only,
        // once only. Browsing sign-in (no request) and a
        // different model never grab anything.
        assert(makerworld_model_key(
                   "https://makerworld.com/fr/models/123-loup"
                   "?from=search") ==
               "makerworld.com/models/123");
        assert(makerworld_model_key(
                   "https://makerworld.com/en/models/123-wolf") ==
               "makerworld.com/models/123");
        assert(makerworld_model_key(
                   "https://makerworld.com/fr/").empty());
        assert(makerworld_model_key(
                   "https://example.com/models/123").empty());
        assert(makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/models/123-loup", 60,
            false));
        assert(makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/en/models/123-wolf",
            kMakerWorldPendingRetrieveSeconds, false));
        assert(!makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/models/456-autre", 60,
            false));
        assert(!makerworld_pending_retrieve_resume(
            "", "https://makerworld.com/fr/models/123-loup",
            60, false));
        assert(!makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/", 60, false));
        assert(!makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/models/123-loup",
            kMakerWorldPendingRetrieveSeconds + 1, false));
        assert(!makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/models/123-loup", -1,
            false));
        // Already resumed once: no loop on a second
        // sign-in demand, the user clicks again himself.
        assert(!makerworld_pending_retrieve_resume(
            "https://makerworld.com/fr/models/123-loup",
            "https://makerworld.com/fr/models/123-loup", 60,
            true));
        assert(makerworld_popup_pending_message().find(
                   "repartira toute seule") !=
               std::string::npos);
        assert(makerworld_popup_pending_message().find(
                   "sans retoucher le bouton vert") !=
               std::string::npos);
        assert(makerworld_resume_after_login_message().find(
                   "relancée toute seule") !=
               std::string::npos);
        assert(makerworld_resume_after_login_message().find(
                   "converti pour la U1 sur le plateau "
                   "Préparer") != std::string::npos);
        assert(makerworld_popup_message("about:blank", true)
                   .find("repartira toute seule") !=
               std::string::npos);
        assert(makerworld_popup_message("about:blank", false)
                   .find("bouton vert ensuite") !=
               std::string::npos);
        assert(makerworld_popup_message(
                   "https://makerworld.com/fr/models/1", true)
                   .find("fenêtre séparée") !=
               std::string::npos);
        assert(makerworld_popup_closed_pending_message()
                   .find("sans retoucher le bouton vert") !=
               std::string::npos);
    }

    // --- Rev38: "Open in Bambu Studio" slicer links ---
    // bambustudio://open?file=<https file> is unwrapped to
    // the file address and taken by the normal download
    // path; anything that is not already an accepted
    // download stays refused, Bambu Studio never opens.
    {
        const std::string f = "https://public-cdn.bblmw.com/a/m.3mf?k=1&s=2";
        assert(makerworld_unwrap_slicer_link("bambustudio://open?file=" + f) == f);
        assert(makerworld_unwrap_slicer_link(
                   "bambustudio://open?file=https%3A%2F%2Fpublic-cdn.bblmw.com%2Fa%2Fm.3mf&name=x") ==
               "https://public-cdn.bblmw.com/a/m.3mf");
        const std::string bad = "bambustudio://open?file=file:///c:/x.3mf";
        assert(makerworld_unwrap_slicer_link(bad) == bad);
        assert(makerworld_navigation(bad) == MakerWorldNav::Block);
        // Other spellings of the same handoff.
        assert(makerworld_unwrap_slicer_link(
                   "bambustudioopen://" + f) == f);
        assert(makerworld_unwrap_slicer_link(
                   "BambuStudio://open?file=" + f) == f);
        assert(makerworld_unwrap_slicer_link(
                   "bambustudio://open?name=x&file=" + f) == f);
        // Encoded signed address: decoded once, parameters kept.
        assert(makerworld_unwrap_slicer_link(
                   "bambustudio://open?file=https%3A%2F%2Fpublic-cdn.bblmw.com%2Fa%2Fm.3mf%3Fk%3D1%26s%3D2&name=x") ==
               f);
        // Not an accepted download: unchanged, then refused.
        for (const std::string& inner :
             {"https://makerworld.com/fr/models/1",
              "http://public-cdn.bblmw.com/a/m.3mf",
              "https://user:pass@public-cdn.bblmw.com/a/m.3mf",
              "javascript:alert(1)", ""}) {
            const std::string link =
                "bambustudio://open?file=" + inner;
            assert(makerworld_unwrap_slicer_link(link) == link);
            assert(makerworld_navigation(link) ==
                   MakerWorldNav::Block);
        }
        // Ordinary addresses are never rewritten.
        assert(makerworld_unwrap_slicer_link(f) == f);
        assert(makerworld_unwrap_slicer_link(
                   "https://makerworld.com/fr/") ==
               "https://makerworld.com/fr/");
        // Refused label: scheme + host only, no path/token.
        assert(makerworld_refused_label(
                   "bambustudio://open?file=https://x/m.3mf?k=secret") ==
               "bambustudio:open");
        assert(makerworld_refused_label(
                   "https://user:pass@example.com/a?k=secret") ==
               "https:example.com");
        assert(makerworld_refused_label("javascript:alert(1)") ==
               "javascript:");
    }
    // --- Rev39: sign-in / download, site does not answer --
    // Blank login popup watchdog, resume not consumed by an
    // intermediate load, retrieve script waits + presses.
    {
        // Popup blank: young = wait, old = load home/page in
        // the popup, still blank after fallback = give up.
        assert(makerworld_popup_watch("about:blank", 0, false) ==
               MakerWorldPopupWatch::Wait);
        assert(makerworld_popup_watch(
                   "about:blank",
                   kMakerWorldPopupBlankSeconds - 1, false) ==
               MakerWorldPopupWatch::Wait);
        assert(makerworld_popup_watch(
                   "about:blank", kMakerWorldPopupBlankSeconds,
                   false) == MakerWorldPopupWatch::LoadHome);
        assert(makerworld_popup_watch("", 60, false) ==
               MakerWorldPopupWatch::LoadHome);
        assert(makerworld_popup_watch(
                   "about:blank", kMakerWorldPopupBlankSeconds,
                   true) == MakerWorldPopupWatch::GiveUp);
        // A real page is never touched, however long sign-in
        // takes; fallback state does not matter there.
        assert(makerworld_popup_watch(
                   "https://bambulab.com/login", 3600, false) ==
               MakerWorldPopupWatch::Wait);
        assert(makerworld_popup_watch(
                   "https://makerworld.com/fr/", 3600, true) ==
               MakerWorldPopupWatch::Wait);
        assert(makerworld_popup_stuck_message().find(
                   "n'a pas répondu") != std::string::npos);
        assert(makerworld_popup_stuck_message().find(
                   "converti pour la U1 sur Préparer") !=
               std::string::npos);
        assert(makerworld_popup_giveup_message().find(
                   "ne répond pas") != std::string::npos);
        assert(makerworld_popup_giveup_message().find(
                   "bouton vert") != std::string::npos);
        // Resume decision: same model = resume, intermediate
        // loads wait (request kept), stale/resumed give up.
        const std::string model =
            "https://makerworld.com/fr/models/123-loup";
        assert(makerworld_resume_decision(model, model, 60,
                                          false) ==
               MakerWorldResume::Resume);
        assert(makerworld_resume_decision(
                   model, "https://makerworld.com/fr/", 60,
                   false) == MakerWorldResume::Wait);
        assert(makerworld_resume_decision(
                   model, "about:blank", 60, false) ==
               MakerWorldResume::Wait);
        assert(makerworld_resume_decision(
                   model, "https://bambulab.com/login", 60,
                   false) == MakerWorldResume::Wait);
        assert(makerworld_resume_decision(
                   model,
                   "https://makerworld.com/en/models/999-autre",
                   60, false) == MakerWorldResume::Wait);
        assert(makerworld_resume_decision(
                   model, model,
                   kMakerWorldPendingRetrieveSeconds + 1,
                   false) == MakerWorldResume::GiveUp);
        assert(makerworld_resume_decision(model, model, 60,
                                          true) ==
               MakerWorldResume::GiveUp);
        assert(makerworld_resume_decision(
                   "https://makerworld.com/fr/", model, 60,
                   false) == MakerWorldResume::GiveUp);
        // Wrapper kept consistent with the decision.
        assert(makerworld_pending_retrieve_resume(model, model,
                                                  60, false));
        assert(!makerworld_pending_retrieve_resume(
            model, "https://makerworld.com/fr/", 60, false));
        assert(makerworld_resume_wait_message().find(
                   "repartira toute seule") !=
               std::string::npos);
        // Retrieve watchdog covers script wait + menu wait.
        assert(kMakerWorldRetrieveWatchdogSeconds >
               kMakerWorldPageWatchdogSeconds);
    }
    std::cout << "makerworld rev39 simulation OK\n";
    return 0;
}
