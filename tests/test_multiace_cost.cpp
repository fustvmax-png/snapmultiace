// Rev41+rev42: print cost on the Imprimer page, tariffs set
// elsewhere (MultiACE tab + Help menu), from one remembered
// spool price + full spool weight (base rev40 mixed nozzles,
// unchanged). Pure logic only: cost = grams x price / weight,
// defaults 20 EUR / 1000 g, French decimal comma in the saved
// config, clamps instead of crashes or division by zero, and
// unknown grams = no cost, never an invented number.
#include "../overlay/src/libslic3r/MultiAceCost.hpp"
#include "../overlay/src/libslic3r/MultiAceDevice.hpp"

#include <cassert>
#include <cmath>
#include <cstdio>

using namespace multiace;

static bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }

int main()
{
    // Defaults: 20 EUR for a 1 kg spool, like the U1 screen app.
    const SpoolCostSettings def;
    assert(near(def.price_eur, 20.0));
    assert(near(def.spool_weight_g, 1000.0));
    assert(near(spool_price_per_kg(def), 20.0));

    // The plate cost itself: grams x price / spool weight.
    assert(print_cost_eur(100.0, def) &&
           near(*print_cost_eur(100.0, def), 2.0));
    assert(print_cost_eur(45.2, def) &&
           near(*print_cost_eur(45.2, def), 0.904));
    // A 500 g spool at 12 EUR = 24 EUR/kg: 100 g costs 2.40 EUR.
    const SpoolCostSettings small{12.0, 500.0};
    assert(near(spool_price_per_kg(small), 24.0));
    assert(print_cost_eur(100.0, small) &&
           near(*print_cost_eur(100.0, small), 2.4));
    // A 250 g spool at 9.99 EUR, a 3 kg spool at 45 EUR.
    assert(print_cost_eur(250.0, {9.99, 250.0}) &&
           near(*print_cost_eur(250.0, {9.99, 250.0}), 9.99));
    assert(print_cost_eur(1000.0, {45.0, 3000.0}) &&
           near(*print_cost_eur(1000.0, {45.0, 3000.0}), 15.0));
    // More material than one spool still just scales.
    assert(print_cost_eur(1500.0, def) &&
           near(*print_cost_eur(1500.0, def), 30.0));
    // A free spool (price 0, a real choice) costs 0, shown as 0.
    assert(print_cost_eur(100.0, {0.0, 1000.0}) &&
           near(*print_cost_eur(100.0, {0.0, 1000.0}), 0.0));

    // Unknown grams: no cost invented.
    assert(!print_cost_eur(0.0, def));
    assert(!print_cost_eur(-5.0, def));
    assert(!print_cost_eur(std::nan(""), def));

    // Clamps: never a crash, never a division by zero.
    assert(near(clamp_spool_price(-1.0), 0.0));
    assert(near(clamp_spool_price(9999.0), kSpoolPriceMaxEur));
    assert(near(clamp_spool_price(std::nan("")), 20.0));
    assert(near(clamp_spool_weight(0.0), 1000.0));
    assert(near(clamp_spool_weight(-250.0), 1000.0));
    assert(near(clamp_spool_weight(10.0), kSpoolWeightMinG));
    assert(near(clamp_spool_weight(99999.0), kSpoolWeightMaxG));
    assert(print_cost_eur(100.0, {20.0, 0.0}) &&
           near(*print_cost_eur(100.0, {20.0, 0.0}), 2.0));

    // Remembered config strings: plain, French comma, spaces,
    // absent and garbage all land on a sane pair.
    auto cfg = spool_cost_from_config("19.99", "750");
    assert(near(cfg.price_eur, 19.99) && near(cfg.spool_weight_g, 750.0));
    cfg = spool_cost_from_config("19,99", "1 000");
    assert(near(cfg.price_eur, 19.99) && near(cfg.spool_weight_g, 1000.0));
    cfg = spool_cost_from_config("", "");
    assert(near(cfg.price_eur, 20.0) && near(cfg.spool_weight_g, 1000.0));
    cfg = spool_cost_from_config("abc", "12x");
    assert(near(cfg.price_eur, 20.0) && near(cfg.spool_weight_g, 1000.0));
    cfg = spool_cost_from_config("-3", "0");
    assert(near(cfg.price_eur, 0.0) && near(cfg.spool_weight_g, 1000.0));
    assert(!parse_cost_number(""));
    assert(!parse_cost_number("1.2.3"));
    assert(parse_cost_number(" 24,50 ") &&
           near(*parse_cost_number(" 24,50 "), 24.5));

    // Layout rev42: no cost row on the print page anymore
    // (tariffs elsewhere), the laptop fits from rev40 are
    // kept (8 colors 886x461 with a
    // readable thumbnail, 16 colors 1069x558, no scrolling).
    const auto print8 = print_compact_plan(886, 461 - 36, 8);
    assert(print8.fits && print8.thumb >= 100 && print8.columns == 4);
    assert(print_compact_plan(1069, 558 - 36, 16).fits);
    assert(print_compact_plan(1069, 558 - 36, 8).fits);
    assert(print_compact_plan(1069, 558 - 36, 4).fits);

    std::printf("multiace cost tests OK\n");
    return 0;
}
