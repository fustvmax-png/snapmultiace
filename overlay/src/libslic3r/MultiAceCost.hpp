#pragma once
// SnapMultiACE rev41+rev42+rev43 pure print-cost logic (base rev40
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
#include <optional>
#include <string>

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

} // namespace multiace
