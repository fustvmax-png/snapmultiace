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
    // First opening, home still loading from about:blank.
    btn = makerworld_nav_buttons(true, true, "about:blank",
                                 false, false, false, false, false);
    assert(!btn.back && !btn.forward && btn.reload && btn.home);
    // On the home page: native history points at about:blank,
    // Retour and Accueil stay off, Recharger on.
    btn = makerworld_nav_buttons(true, true,
                                 "https://makerworld.com/fr/",
                                 true, false, false, false, false);
    assert(!btn.back && !btn.forward && btn.reload && !btn.home);
    // On a model page reached by SPA: Retour + Accueil on.
    btn = makerworld_nav_buttons(
        true, true, "https://makerworld.com/fr/models/123-loup",
        false, false, true, false, false);
    assert(btn.back && !btn.forward && btn.reload && btn.home);
    // Back on home with a forward page: Avancer on, Accueil off,
    // Retour on only through our history (previous real page).
    btn = makerworld_nav_buttons(true, true,
                                 "https://makerworld.com/fr/",
                                 true, true, true, true, false);
    assert(btn.back && btn.forward && btn.reload && !btn.home);

    std::cout << "makerworld rev23 simulation OK\n";
    return 0;
}
