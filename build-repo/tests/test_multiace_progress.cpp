// Rev9 pure-core tests: direct-launch progress on the print page
// (stage labels/percent, cancel only before upload, monotonic bar,
// runner progress/result parsing, outcome decision). Offline only.
#include "../overlay/src/libslic3r/MultiAcePrint.hpp"
#include <cassert>
#include <iostream>
using namespace multiace;

int main() {
    // Stage order, labels Fabrice asked for, percent increasing.
    auto spools = print_progress(PrintStage::Spools);
    auto prepare = print_progress(PrintStage::Prepare);
    auto prefs = print_progress(PrintStage::Prefs);
    auto upload0 = print_progress(PrintStage::Upload, 0, 1000);
    auto upload_mid = print_progress(PrintStage::Upload, 500, 1000);
    auto upload_end = print_progress(PrintStage::Upload, 1000, 1000);
    auto starting = print_progress(PrintStage::Starting);
    auto done = print_progress(PrintStage::Done);
    assert(spools.label.find("bobines") != std::string::npos);
    assert(prepare.label.find("Préparation") != std::string::npos);
    assert(upload_mid.label.find("Envoi") != std::string::npos);
    assert(starting.label.find("Démarrage") != std::string::npos);
    assert(spools.percent < prepare.percent);
    assert(prepare.percent < prefs.percent);
    assert(prefs.percent < upload0.percent);
    assert(upload0.percent == 60 && upload_mid.percent == 78);
    assert(upload_end.percent == 95);
    assert(upload_end.percent < starting.percent);
    assert(starting.percent < done.percent && done.percent == 100);

    // Cancel only while nothing can have been sent yet.
    assert(spools.cancel_allowed && prepare.cancel_allowed);
    assert(prefs.cancel_allowed);
    assert(!upload0.cancel_allowed && !upload_mid.cancel_allowed);
    assert(!starting.cancel_allowed && !done.cancel_allowed);
    assert(!print_progress(PrintStage::Failed).cancel_allowed);
    assert(!print_progress(PrintStage::Cancelled).cancel_allowed);

    // Upload percent clamped, unknown bytes = start of upload slice.
    assert(print_progress(PrintStage::Upload, -1, -1).percent == 60);
    assert(print_progress(PrintStage::Upload, 99999, 1000).percent == 95);
    assert(print_progress(PrintStage::Upload, 10, 0).percent == 60);

    // Bar never goes backwards within one launch.
    assert(print_percent_monotonic(80, 60) == 80);
    assert(print_percent_monotonic(60, 80) == 80);
    assert(print_percent_monotonic(0, 140) == 100);
    assert(print_percent_monotonic(-5, -1) == 0);

    // Stage names from the runner, incl. legacy check/launch.
    assert(print_stage_from_name("spools") == PrintStage::Spools);
    assert(print_stage_from_name("check") == PrintStage::Spools);
    assert(print_stage_from_name("prepare") == PrintStage::Prepare);
    assert(print_stage_from_name("upload") == PrintStage::Upload);
    assert(print_stage_from_name("starting") == PrintStage::Starting);
    assert(print_stage_from_name("cancelled") == PrintStage::Cancelled);
    assert(print_stage_from_name("upload_unknown") == PrintStage::Failed);
    assert(print_stage_from_name("bogus") == PrintStage::Idle);

    // Progress file parsing (runner writes stage + real bytes).
    auto parsed = parse_progress_json(
        "{\"stage\": \"upload\", \"sent\": 250, \"total\": 1000}");
    assert(parsed && parsed->stage == PrintStage::Upload);
    assert(parsed->percent == 69 && !parsed->cancel_allowed);
    parsed = parse_progress_json("{\"stage\":\"prepare\"}");
    assert(parsed && parsed->percent == 35 && parsed->cancel_allowed);
    assert(!parse_progress_json(""));
    assert(!parse_progress_json("{\"stage\":\"bogus\"}"));
    assert(!parse_progress_json("not json"));

    // Result parsing: success closes, refusal before send offers the
    // Preflight secours, unknown outcome stops (no blind resend),
    // cancelled stays usable, missing result is unknown.
    auto ok = parse_direct_result(
        "{\"ok\": true, \"stage\": \"done\", \"error\": \"\", "
        "\"fallback_inbox\": false, \"print_started\": true}");
    assert(ok.present && ok.ok);
    assert(direct_outcome(ok) == DirectOutcome::SuccessClose);

    auto refused = parse_direct_result(
        "{\"ok\": false, \"stage\": \"check\", \"fallback_inbox\": true, "
        "\"error\": \"la U1 est occupée\"}");
    assert(refused.present && !refused.ok && refused.fallback_inbox);
    assert(refused.error == "la U1 est occupée");
    assert(direct_outcome(refused) == DirectOutcome::FailureFallback);

    auto unknown = parse_direct_result(
        "{\"ok\": false, \"stage\": \"upload_unknown\", "
        "\"fallback_inbox\": false, \"error\": \"envoi interrompu\"}");
    assert(direct_outcome(unknown) == DirectOutcome::FailureUnknownStop);

    auto cancelled = parse_direct_result(
        "{\"ok\": false, \"stage\": \"cancelled\", "
        "\"fallback_inbox\": true, \"error\": \"annulé\"}");
    assert(direct_outcome(cancelled) == DirectOutcome::CancelledStay);

    assert(direct_outcome(parse_direct_result("")) ==
           DirectOutcome::FailureUnknownStop);
    assert(!parse_direct_result("garbage").present);

    // Error text unescaped for display on the page (quotes, newline,
    // unicode escape), never raw JSON shown to the user.
    auto esc = parse_direct_result(
        "{\"ok\": false, \"stage\": \"prepare\", \"fallback_inbox\": true, "
        "\"error\": \"bobine \\\"vide\\\"\\nréessaie \\u00e9\"}");
    assert(esc.error == "bobine \"vide\"\nréessaie é");

    // Rev11 send-without-printing: same percents, waiting wording,
    // cancel rules unchanged, print wording untouched by default.
    auto waiting = print_progress(PrintStage::Waiting, -1, -1, true);
    assert(waiting.percent == 97 && !waiting.cancel_allowed);
    assert(waiting.label.find("file MultiACE (Print Hub)") !=
           std::string::npos); // rev16 queue registration
    assert(print_stage_from_name("waiting") == PrintStage::Waiting);
    auto done_wait = print_progress(PrintStage::Done, -1, -1, true);
    assert(done_wait.percent == 100);
    assert(done_wait.label.find("Envoyé sans imprimer") !=
           std::string::npos);
    assert(done_wait.label.find("file MultiACE (Print Hub)") !=
           std::string::npos);
    assert(print_progress(PrintStage::Done).label ==
           "Impression lancée.");
    assert(print_progress(PrintStage::Cancelled, -1, -1, true)
               .label.find("rien n'a été envoyé") !=
           std::string::npos);
    assert(print_progress(PrintStage::Cancelled)
               .label.find("rien n'a été lancé") != std::string::npos);
    assert(print_progress(PrintStage::Upload, 500, 1000, true)
               .percent == 78);
    assert(!print_progress(PrintStage::Upload, 500, 1000, true)
                .cancel_allowed);
    assert(print_progress(PrintStage::Prepare, -1, -1, true)
               .cancel_allowed);
    auto parsed_wait = parse_progress_json(
        "{\"stage\":\"waiting\"}", true);
    assert(parsed_wait && parsed_wait->stage == PrintStage::Waiting);
    assert(parsed_wait->percent == 97);
    auto parsed_done_wait = parse_progress_json(
        "{\"stage\":\"done\"}", true);
    assert(parsed_done_wait &&
           parsed_done_wait->label.find("sans imprimer") !=
               std::string::npos);

    // Rev11 result: waiting success closes the page, print_started
    // false, send_only/waiting parsed; direct result unchanged.
    auto wait_ok = parse_direct_result(
        "{\"ok\": true, \"stage\": \"done\", \"error\": \"\", "
        "\"fallback_inbox\": false, \"print_started\": false, "
        "\"send_only\": true, \"waiting\": true}");
    assert(wait_ok.present && wait_ok.ok && wait_ok.send_only);
    assert(wait_ok.waiting && !wait_ok.print_started);
    assert(direct_outcome(wait_ok) == DirectOutcome::SuccessClose);
    assert(ok.print_started && !ok.send_only && !ok.waiting);

    std::cout << "multiace progress tests OK\n";
    return 0;
}
