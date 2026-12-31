// Rev21 simulation: MakerWorld page under Snapmaker Cloud.
// Navigation decisions, download interception, safe file names,
// response classification (login wall never saved as a .3mf) and
// clear French errors. No account forced, public download only.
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

    std::cout << "makerworld rev21 simulation OK\n";
    return 0;
}
