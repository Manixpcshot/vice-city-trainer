#pragma once

namespace luciaLooks {
struct Choice { const char* label; const char* model; };
inline constexpr Choice mandy{"Mandy", "cs_mandy"};
inline constexpr Choice clubDancer{"Club Dancer", "s_f_x_pg_stripclubdancers_00"};
inline constexpr Choice choices[] = {
    clubDancer,
    {"Nine1Nine Dancer", "s_f_y_aa_dancernine1nine_00"},
    {"Nine1Nine Bartender", "s_f_y_aa_bartendernine1nine_00"},
};
}
