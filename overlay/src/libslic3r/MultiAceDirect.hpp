#pragma once
// Pure MultiACE direct-launch core for the durable Snapmaker Orca based
// slicer, step 3: print without the Preflight confirmation.
//
// How direct launch really works (proven Pro path, read in the local
// MultiACE U1 Pro 2.0.35 code): there is NO stock multiACE/Moonraker
// endpoint that prepares a file with our choices. The inbox only opens
// the web Preflight, the queue only registers an already prepared file,
// and the Snorca direct endpoints need its SSH Companion printer patch
// (excluded here: no printer patch, no multiACE setting touched).
// What the Pro does, and what step 3 does natively in the slicer, is:
// fetch the printer's own Preflight code read-only
// (GET /multiace/api/preflight/pysrc + /livedata), verify it statically,
// run its rewrite_pipeline locally with our assignment
// (remap_override in Multi, head_assignment in Head), prepend the
// launch options, verify the prepared file, send the launch prefs,
// then upload to Moonraker with print=true and verify print_started.
// The ACE load/unload/swap commands are written into the prepared file
// by the printer's own code, exactly as its web Preflight does, so the
// swaps stay automatic and follow the installed multiACE version.
// This header is the testable, network-free part of that sequence:
// assignment formats, launch guards, prepared-file checks, prefs mark.
#include "MultiAcePrint.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace multiace {

// --- Assignment formats understood by the printer code ------------------

// Multi: remap_override {"t": ace*4+slot}, only entries that differ
// from identity, exactly as the Pro forced_remap builds it. Every
// chosen lane must be a ready ACE spool; an empty lane refuses direct
// launch (the printer would have nothing to load). Rev13: the same
// spool may be the target of several filaments; the runner
// collapses those filaments onto the first of them before the
// printer code runs, so the code only ever sees an injective
// assignment over the representatives (the proven unused-filament
// shape), and no swap is generated between two colors that share
// one spool.
inline std::optional<std::string> remap_override_json(
    const std::vector<Lane>& lanes, const std::vector<int>& assignment,
    std::string* error = nullptr) {
    auto fail = [&](const std::string& e) -> std::optional<std::string> {
        if (error) *error = e;
        return std::nullopt;
    };
    std::string out = "{";
    bool first = true;
    for (size_t t = 0; t < assignment.size(); ++t) {
        const int j = assignment[t];
        if (j < 0 || j >= int(lanes.size()))
            return fail("voie choisie inconnue pour le filament " +
                        std::to_string(t + 1));
        const Lane& lane = lanes[j];
        if (lane.kind != LaneKind::Ace)
            return fail("mode Multi : le filament " + std::to_string(t + 1) +
                        " n'est pas sur une bobine ACE");
        if (!lane.ready)
            return fail("bobine vide choisie pour le filament " +
                        std::to_string(t + 1) + " (" + lane_label(lane) + ")");
        const int synth = lane.unit * kSlotsPerAce + lane.slot;
        if (synth == int(t)) continue;
        if (!first) out += ",";
        first = false;
        out += "\"" + std::to_string(t) + "\":" + std::to_string(synth);
    }
    out += "}";
    return out;
}

// Head target id, same shape the printer report uses
// ("slot-<ace>-<slot>" / "feeder-<head>"). The integration must still
// validate each id against the report targets built by the printer
// code before launching; an unknown id refuses direct launch.
inline std::string head_target_id(const Lane& lane) {
    if (lane.kind == LaneKind::Ace)
        return "slot-" + std::to_string(lane.unit) + "-" +
               std::to_string(lane.slot);
    return "feeder-" + std::to_string(lane.head);
}

// Head: head_assignment {"t": target_id} for plan "loadout"
// (Comme chargé), feeders included, manual choice wins because the
// assignment itself is the user's. Empty ACE lane refuses. Rev13:
// same spool / feeder for several filaments allowed, collapsed by
// the runner exactly as in Multi (above).
inline std::optional<std::string> head_assignment_json(
    const std::vector<Lane>& lanes, const std::vector<int>& assignment,
    std::string* error = nullptr) {
    auto fail = [&](const std::string& e) -> std::optional<std::string> {
        if (error) *error = e;
        return std::nullopt;
    };
    std::string out = "{";
    for (size_t t = 0; t < assignment.size(); ++t) {
        const int j = assignment[t];
        if (j < 0 || j >= int(lanes.size()))
            return fail("voie choisie inconnue pour le filament " +
                        std::to_string(t + 1));
        const Lane& lane = lanes[j];
        if (lane.kind == LaneKind::Ace && !lane.ready)
            return fail("bobine vide choisie pour le filament " +
                        std::to_string(t + 1) + " (" + lane_label(lane) + ")");
        if (lane.kind == LaneKind::External &&
            (lane.head < 0 || lane.head >= kHeads))
            return fail("feeder inconnu pour le filament " +
                        std::to_string(t + 1));
        if (t) out += ",";
        out += "\"" + std::to_string(t) + "\":\"" + head_target_id(lane) + "\"";
    }
    out += "}";
    return out;
}

// Normal (no ACE): identity = every filament on its own feeder
// head, no preparation needed (validated path, file sent as
// sliced). Rev13: the same feeder spool may also serve several
// filaments (and a feeder choice may differ from the filament
// index): the runner then rewrites the tool references of the
// prepared copy (T<t> and M104/M109 T<t>) onto the chosen head,
// refusing before upload on any tool reference it does not
// recognize. The original sliced file is never modified.
inline bool normal_identity_assignment(const std::vector<Lane>& lanes,
                                       const std::vector<int>& assignment) {
    for (size_t t = 0; t < assignment.size(); ++t) {
        const int j = assignment[t];
        if (j == -1) continue; // unused on this plate
        if (j < 0 || j >= int(lanes.size())) return false;
        const Lane& lane = lanes[j];
        if (lane.kind != LaneKind::External || lane.head != int(t))
            return false;
    }
    return true;
}

// Rev13 Normal guard used by the print page: every used filament
// points at a real feeder head (duplicates allowed); anything
// else refuses before anything is sent.
inline bool normal_feeder_assignment(const std::vector<Lane>& lanes,
                                     const std::vector<int>& assignment) {
    for (size_t t = 0; t < assignment.size(); ++t) {
        const int j = assignment[t];
        if (j == -1) continue; // unused on this plate
        if (j < 0 || j >= int(lanes.size())) return false;
        const Lane& lane = lanes[j];
        if (lane.kind != LaneKind::External ||
            lane.head < 0 || lane.head >= kHeads)
            return false;
    }
    return true;
}

// --- Printer code verification (mirror of the Pro static check) ---------

inline constexpr size_t kMaxPrinterSourceBytes = 4 * 1024 * 1024;

// Required functions/parameters of the printer Preflight code, present
// since multiACE 1.27b in the Pro check. Missing = refuse direct
// launch and fall back to the confirmation path, never guess.
struct PrinterCodeCheck {
    bool ok = false;
    bool remap = false;   // remap_override in rewrite_pipeline
    bool head = false;    // head_plan + head_assignment
    bool prefs = false;   // prepend_print_prefs
    bool used = false;    // used_ace_slots_file
    std::string error;
};

inline PrinterCodeCheck check_printer_code(const std::string& postprocess_src,
                                           const std::string& core_src,
                                           const std::string& swap_cost_src) {
    PrinterCodeCheck out;
    auto has = [](const std::string& s, const std::string& needle) {
        return s.find(needle) != std::string::npos;
    };
    if (postprocess_src.empty() || core_src.empty()) {
        out.error = "code Preflight de la U1 absent";
        return out;
    }
    if (postprocess_src.size() > kMaxPrinterSourceBytes ||
        core_src.size() > kMaxPrinterSourceBytes ||
        swap_cost_src.size() > kMaxPrinterSourceBytes) {
        out.error = "code Preflight de la U1 trop gros";
        return out;
    }
    if (!has(postprocess_src, "def match_colors_to_slots") ||
        !has(core_src, "def build_report")) {
        out.error = "code Preflight de la U1 non reconnu";
        return out;
    }
    for (const char* fn : {"def parse_meta", "def build_report",
                           "def rewrite_pipeline"}) {
        if (!has(core_src, fn)) {
            out.error = std::string("fonction absente dans le code de la U1 : ") + fn;
            return out;
        }
    }
    for (const char* param : {"slicer_colors", "slicer_types", "num_aces",
                              "live_slots", "head_ctx", "mode", "meta",
                              "src_path", "tmp_a", "tmp_b"}) {
        if (!has(core_src, param)) {
            out.error = std::string("paramètre absent dans le code de la U1 : ") + param;
            return out;
        }
    }
    out.remap = has(core_src, "remap_override");
    out.head = has(core_src, "head_plan") && has(core_src, "head_assignment");
    out.prefs = has(core_src, "def prepend_print_prefs");
    out.used = has(core_src, "def used_ace_slots_file");
    out.ok = true;
    return out;
}

// --- Prepared file verification (mirror of the Pro checks) --------------

inline bool has_multiace_mark(const std::string& head) {
    return head.find("; multiACE processed:") != std::string::npos ||
           head.find("; multiACE auto-load:") != std::string::npos;
}

// One G-code line classification for the ACE-need scan: a prepared file
// without the multiACE mark is refused only if it actually asks the
// ACEs (swap/load/cut commands or a virtual tool T4+).
enum class AceNeed { Mark, Ace, None };

inline AceNeed classify_gcode_line(const std::string& raw) {
    std::string line = raw;
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
        line.pop_back();
    if (line.rfind("; multiACE processed:", 0) == 0 ||
        line.rfind("; multiACE auto-load:", 0) == 0)
        return AceNeed::Mark;
    if (line.empty() || line[0] == ';' || line[0] == 'G' || line[0] == 'M' ||
        line[0] == ' ' || line[0] == '\t')
        return AceNeed::None;
    for (const char* cmd : {"ACE_SWAP_HEAD", "ACE_BG_SWAP", "ACE_LOAD_HEAD",
                            "ACE_CUT_HEAD"}) {
        const size_t n = std::string(cmd).size();
        if (line.rfind(cmd, 0) == 0 &&
            (line.size() == n || line[n] == ' ' || line[n] == '\t'))
            return AceNeed::Ace;
    }
    if (line[0] == 'T') {
        size_t i = 1;
        long tool = 0;
        bool digits = false;
        while (i < line.size() && std::isdigit((unsigned char)line[i])) {
            tool = tool * 10 + (line[i++] - '0');
            digits = true;
        }
        while (i < line.size() && (line[i] == ' ' || line[i] == '\t')) ++i;
        if (digits && tool >= kHeads &&
            (i == line.size() || line[i] == ';'))
            return AceNeed::Ace;
    }
    return AceNeed::None;
}

// Launch prefs mark written by the printer code at the file head:
// "SET_PRINT_PREFERENCES BED_LEVEL=1 FLOW_CALIBRATE=0 TIME_LAPSE_CAMERA=1".
// Returns the prefs to POST before launching, or nullopt without mark.
inline std::optional<PrintOptions> prefs_from_mark(const std::string& head) {
    const std::string key = "SET_PRINT_PREFERENCES ";
    const size_t pos = head.find(key);
    if (pos == std::string::npos) return std::nullopt;
    const size_t eol = head.find('\n', pos);
    const std::string line = head.substr(pos, eol - pos);
    auto val = [&](const std::string& name) {
        const size_t p = line.find(name + "=");
        return p != std::string::npos && p + name.size() + 1 < line.size() &&
               line[p + name.size() + 1] == '1';
    };
    PrintOptions o;
    o.bed_leveling = val("BED_LEVEL");
    o.dynamic_flow = val("FLOW_CALIBRATE");
    o.timelapse = val("TIME_LAPSE_CAMERA");
    return o;
}

// --- Launch sequence guard ----------------------------------------------
// One direct launch at a time, no double send, stale state refused,
// cancel only before upload, prefs refusal = nothing launched, and an
// unknown upload outcome is never retried blindly (check the printer
// state first). Fallback to the step 2 confirmation path is allowed
// only while nothing was uploaded.

enum class LaunchStage {
    Idle, Checking, Preparing, SendingPrefs, Uploading, Done, Failed
};

struct LaunchGuard {
    LaunchStage stage = LaunchStage::Idle;
    std::string nonce;
    std::string state_signature;
    bool uploaded = false;

    bool begin(const std::string& job_nonce, const std::string& signature) {
        if (stage != LaunchStage::Idle && stage != LaunchStage::Done &&
            stage != LaunchStage::Failed)
            return false; // already running: double click / double send
        if (job_nonce.empty() || job_nonce == nonce) return false;
        nonce = job_nonce;
        state_signature = signature;
        uploaded = false;
        stage = LaunchStage::Checking;
        return true;
    }
    // Spools changed since the attribution window: refuse, re-show.
    bool signature_fresh(const std::string& now) const {
        return !state_signature.empty() && now == state_signature;
    }
    bool to_preparing() {
        if (stage != LaunchStage::Checking) return false;
        stage = LaunchStage::Preparing;
        return true;
    }
    bool to_sending_prefs() {
        if (stage != LaunchStage::Preparing) return false;
        stage = LaunchStage::SendingPrefs;
        return true;
    }
    bool to_uploading() {
        if (stage != LaunchStage::Preparing &&
            stage != LaunchStage::SendingPrefs)
            return false;
        stage = LaunchStage::Uploading;
        return true;
    }
    void mark_uploaded() { uploaded = true; }
    bool cancel() { // only before the upload starts
        if (stage == LaunchStage::Uploading || uploaded) return false;
        stage = LaunchStage::Failed;
        return true;
    }
    bool can_fallback_to_confirmation() const { return !uploaded; }
    void finish(bool ok) { stage = ok ? LaunchStage::Done : LaunchStage::Failed; }
};

// Printer busy check from /multiace/api/state fields (mirror of Pro):
// printing/paused or a swap in progress refuses direct launch.
inline bool printer_busy(const std::string& printer_state, bool swap_in_progress) {
    std::string s = printer_state;
    for (char& c : s) c = char(std::tolower((unsigned char)c));
    return swap_in_progress || s == "printing" || s == "paused";
}

// Upload choice: big prepared files go compressed .ufp (Moonraker of
// the U1 unzips it, thumbnail entry included), small ones plain.
// Same 2 MiB threshold as the proven Pro path.
inline constexpr uint64_t kUfpMinBytes = 2ull << 20;
inline bool ufp_wanted(uint64_t size_bytes) { return size_bytes >= kUfpMinBytes; }

} // namespace multiace
