#pragma once

#include "../../../evolution/continuous/noisy/noisy-utilities.hpp"
#include "reasoning/stl_orbit.hpp"

namespace Ariadne {

inline void run_noisy_stl_system(SystemType system, const STLFormula& specification) {
    run_noisy_system(system, [&](const Orbit<LabelledEnclosure>& orbit) {
        LOGGING_PRINTLN("STL satisfaction: " << satisfies(specification, orbit, Rational(0)));
        LOGGING_PRINTLN("STL robustness: " << robustness(specification, orbit, Rational(0)));
    });
}

}
