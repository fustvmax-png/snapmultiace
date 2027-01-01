#pragma once
// SnapMultiACE rev41+rev42+rev43+rev45 pure print-cost logic (base rev40
// mixed nozzles, unchanged): the Imprimer page shows the
// estimated filament cost of the sliced plate from ONE
// remembered spool price and spool weight, exactly as Fabrice
// asked ("prix bobine poids"): cost = grams used x spool
// price / spool weight. Rev42: the tariffs themselves are
// set elsewhere (MultiACE tab bar "Tarifs bobine" + Help
// menu), same remembered config keys; the Imprimer page
// keeps only the cost line. Rev43 (Fabrice: "cout total
// seulement tarifs ailleurs"): that line is now the total
// cost alone ("Cout total : Y EUR", "--" when unknown), no
// grams on it; tariffs stay elsewhere, unchanged.
// Grams come from the slice result the page already computes
// (volumes x filament densities, model + support + wipe tower);
// nothing is invented when the grams are unknown, and no printer
// or multiACE setting is read or touched. Electricity is NOT
// included (not asked here; the U1 screen app has its own cost
// settings). Defaults match the screen app: 20 EUR for a 1000 g
// spool. No network, no GUI: testable offline.
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace multiace {

struct SpoolCostSettings {
    double price_eur = 20.0;      // price paid for one spool
    double spool_weight_g = 1000.0; // full spool weight (not remaining)
};

inline constexpr double kSpoolPriceMinEur = 0.0;
inline constexpr double kSpoolPriceMaxEur = 500.0;
inline constexpr double kSpoolWeightMinG = 50.0;
inline constexpr double kSpoolWeightMaxG = 10000.0;

inline double clamp_spool_price(double price_eur) {
    if (!std::isfinite(price_eur))
        return SpoolCostSettings{}.price_eur;
    if (price_eur < kSpoolPriceMinEur) return kSpoolPriceMinEur;
    if (price_eur > kSpoolPriceMaxEur) return kSpoolPriceMaxEur;
    return price_eur;
}

inline double clamp_spool_weight(double weight_g) {
    if (!std::isfinite(weight_g) || weight_g <= 0.0)
        return SpoolCostSettings{}.spool_weight_g;
    if (weight_g < kSpoolWeightMinG) return kSpoolWeightMinG;
    if (weight_g > kSpoolWeightMaxG) return kSpoolWeightMaxG;
    return weight_g;
}

inline SpoolCostSettings clamp_spool_cost(SpoolCostSettings settings) {
    settings.price_eur = clamp_spool_price(settings.price_eur);
    settings.spool_weight_g = clamp_spool_weight(settings.spool_weight_g);
    return settings;
}

// Remembered values in the app config are plain strings; a French
// decimal comma is accepted ("19,99"). Absent, unreadable or
// out-of-range input falls back to the default / clamp above,
// never to a crash or a division by zero.
inline std::optional<double> parse_cost_number(const std::string& text) {
    std::string cleaned;
    for (char c : text) {
        if (c == ' ' || c == '\t') continue;
        cleaned += (c == ',' ? '.' : c);
    }
    if (cleaned.empty()) return std::nullopt;
    try {
        size_t used = 0;
        const double value = std::stod(cleaned, &used);
        if (used != cleaned.size() || !std::isfinite(value))
            return std::nullopt;
        return value;
    } catch (...) {
        return std::nullopt;
    }
}

inline SpoolCostSettings spool_cost_from_config(
    const std::string& price_text, const std::string& weight_text) {
    SpoolCostSettings settings;
    if (auto price = parse_cost_number(price_text))
        settings.price_eur = *price;
    if (auto weight = parse_cost_number(weight_text))
        settings.spool_weight_g = *weight;
    return clamp_spool_cost(settings);
}

// Estimated filament cost of `grams` of material. Unknown grams
// (no slice estimate) = no cost shown, never an invented number.
// A 0 EUR spool price is a real user choice and costs 0.
inline std::optional<double> print_cost_eur(double grams,
                                            SpoolCostSettings settings) {
    if (!std::isfinite(grams) || grams <= 0.0)
        return std::nullopt;
    settings = clamp_spool_cost(settings);
    return grams * settings.price_eur / settings.spool_weight_g;
}

// Price per kilogram implied by the pair, for display / checks
// (20 EUR / 1000 g = 20 EUR/kg, 12 EUR / 500 g = 24 EUR/kg).
inline double spool_price_per_kg(SpoolCostSettings settings) {
    settings = clamp_spool_cost(settings);
    return settings.price_eur * 1000.0 / settings.spool_weight_g;
}


// ------------------------------------------------------------------
// Rev45 (Fabrice: total cost not shown): grams for the cost.
// The Imprimer page read filament_density from project_config,
// where it does not live (project_config carries colours /
// types / lane identities; densities live in the filament
// presets and only appear in the composed full config), so
// the density list was empty, grams stayed 0 and the line
// always showed "-- EUR". The GUI now passes the composed
// densities here, and falls back to the sliced G-code's own
// filament weight when volumes/densities cannot give grams.
// Nothing is invented: a positive volume without a density,
// or an unreadable G-code weight, stays unknown.
// ------------------------------------------------------------------

struct GramsEstimate {
    std::map<size_t, double> per_filament; // grams, by filament index
    double total = 0.0;
    bool known = false; // every positive volume had a density
};

// volumes are mm3 per filament/extruder index (slice result
// total_volumes_per_extruder, model + support + wipe tower,
// as the Imprimer page already used them), densities g/cm3
// per filament (composed full config): grams = mm3 x density
// x 0.001.
inline GramsEstimate grams_from_volumes(
    const std::map<size_t, double>& volumes_mm3,
    const std::vector<double>& densities)
{
    GramsEstimate out;
    bool any = false;
    for (const auto& [idx, volume] : volumes_mm3) {
        if (!std::isfinite(volume) || volume <= 0.0)
            continue;
        if (idx >= densities.size() || !std::isfinite(densities[idx]) ||
            densities[idx] <= 0.0)
            return GramsEstimate{}; // unknown, never partial
        const double grams = volume * densities[idx] * 0.001;
        out.per_filament[idx] = grams;
        out.total += grams;
        any = true;
    }
    out.known = any && out.total > 0.0;
    if (!out.known)
        return GramsEstimate{};
    return out;
}

// Total filament weight (g) as written by the slicer itself
// in the G-code comments, e.g.
//   ; total filament weight [g] = 45.20
//   ; total filament used [g] = 45.2
//   ; filament used [g] = 30.1, 15.1   (per filament: summed)
// A "total" line wins over a per-filament line. Length [mm]
// and volume [cm3] lines are ignored. No readable weight =
// nullopt, never an invented number.
inline std::optional<double> parse_gcode_total_grams(
    const std::string& text)
{
    std::optional<double> total_line;
    std::optional<double> per_filament_line;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        const size_t grams_at = line.find("[g]");
        if (grams_at == std::string::npos)
            continue;
        const bool is_total =
            line.find("total filament") != std::string::npos;
        const bool is_used =
            line.find("filament used") != std::string::npos ||
            line.find("filament weight") != std::string::npos;
        if (!is_total && !is_used)
            continue;
        const size_t sep = line.find_first_of("=:", grams_at);
        if (sep == std::string::npos)
            continue;
        double sum = 0.0;
        bool any = false;
        size_t at = sep + 1;
        while (at < line.size()) {
            const char* start = line.c_str() + at;
            char* next = nullptr;
            const double value = std::strtod(start, &next);
            if (next == start)
                break;
            if (std::isfinite(value) && value > 0.0) {
                sum += value;
                any = true;
            }
            at = size_t(next - line.c_str());
            while (at < line.size() &&
                   (line[at] == ' ' || line[at] == '\t' ||
                    line[at] == ','))
                ++at;
            if (at < line.size() &&
                !(line[at] >= '0' && line[at] <= '9') &&
                line[at] != '.')
                break;
        }
        if (!any || sum <= 0.0)
            continue;
        if (is_total) {
            if (!total_line)
                total_line = sum;
        } else if (!per_filament_line) {
            per_filament_line = sum;
        }
    }
    return total_line ? total_line : per_filament_line;
}

} // namespace multiace
