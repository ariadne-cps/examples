/***************************************************************************
 *            noisy-utilities.hpp
 *
 *  Copyright  2008-18 Luca Geretti
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne.
 *
 *  Ariadne is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "ariadne.hpp"
#include "utility/stopwatch.hpp"
#include <functional>

namespace Ariadne {

typedef Tuple<String,DottedRealAssignments,RealVariablesBox,RealVariablesBox,Real,double> SystemType;
typedef Real ContinuousTimeType;
using NoisyOrbitObserver = std::function<void(const Orbit<LabelledEnclosure>&)>;


void run_noisy_system(String name, DottedRealAssignments const& dynamics, RealVariablesBox const& inputs, RealVariablesBox const& initial, ContinuousTimeType evolution_time, double step, const NoisyOrbitObserver& observer = {});
void run_noisy_system(SystemType system, const NoisyOrbitObserver& observer = {});

inline ApproximateDouble score(ListSet<LabelledEnclosure> const& bbx) {
    return 1.0/std::pow(volume(bbx.bounding_box().euclidean_set()).get_d(),1.0/bbx.bounding_box().dimension());
}

void run_single(String name, OrdinaryDifferentialAlgebraicInclusion const& ivf, RealVariablesBox const& initial, Real evolution_time, ApproximateDouble step, const InputApproximation& reach, const InputApproximation& endpoint, const SingleFlowIntegratorBase& integrator, const NoisyOrbitObserver& observer) {
    LOGGING_SCOPE_CREATE;
    ContinuousTimeEvolver<ValidatedTag> evolver(ivf, integrator, reach, endpoint);
    evolver.configuration().set_maximum_step_size(step);

    Stopwatch<Milliseconds> sw;
    LOGGING_PRINTLN("Evolving...");
    auto orbit = evolver.orbit(initial,evolution_time,Semantics::UPPER);
    LOGGING_PRINTLN("Done.")
    sw.click();

    LOGGING_PRINTLN("Score: " << score(orbit.final()) << ", time: " << sw.elapsed_seconds() << " s");

    if (observer) observer(orbit);

    LOGGING_PRINTLN("Plotting...");
    auto n = ivf.dimension();
    LabelledEnclosure::EuclideanBoundingBoxType graphics_box(n);
    for (auto set: orbit.reach()) {
        graphics_box = hull(graphics_box,set.euclidean_set().bounding_box());
    }
    for (SizeType xi = 0; xi < n; ++xi) {
        auto x = ivf.state_space()[xi];
        for (SizeType yi = xi+1; yi < n; ++yi) {
            auto y = ivf.state_space()[yi];
            LabelledFigure fig(Axes2d(graphics_box[xi].lower_bound().get_d(),x,graphics_box[xi].upper_bound().get_d(),
                                      graphics_box[yi].lower_bound().get_d(),y,graphics_box[yi].upper_bound().get_d()));
            fig.draw(orbit);
            char num_char[64] = "";
            if (n > 2) snprintf(num_char,64,"[%s,%s]",x.name().c_str(),y.name().c_str());
            fig.write((name+num_char).c_str());
        }
    }
    LOGGING_PRINTLN("Done.")
}

void run_noisy_system(String name, const DottedRealAssignments& dynamics, const RealVariablesBox& inputs,
              const RealVariablesBox& initial, Real evolution_time, double step, const NoisyOrbitObserver& observer) {

    OrdinaryDifferentialAlgebraicInclusion ivf(dynamics, inputs);

    double sw_threshold = 1e-8;
    ThresholdSweeper<FloatDP> sweeper(DoublePrecision(),sw_threshold);

    TaylorPicardIntegrator integrator(
            step_maximum_error=1e-3,
            sweeper,
            lipschitz_tolerance=0.5_x,
            minimum_temporal_order=4,
            maximum_temporal_order=12);

    // The new validated API selects reach and endpoint methods explicitly.
    // Run each former endpoint candidate separately; use a rigorous tube method.
    // Reconditioning now follows the validated evolver's enclosure policy.
    run_single(name+"-zero",ivf,initial,evolution_time,step,ConstantApproximation(),ZeroApproximation(),integrator,observer);
    run_single(name+"-constant",ivf,initial,evolution_time,step,ConstantApproximation(),ConstantApproximation(),integrator,observer);
    run_single(name+"-affine",ivf,initial,evolution_time,step,ConstantApproximation(),AffineApproximation(),integrator,observer);
    run_single(name+"-sinusoidal",ivf,initial,evolution_time,step,ConstantApproximation(),SinusoidalApproximation(),integrator,observer);
    run_single(name+"-piecewise",ivf,initial,evolution_time,step,ConstantApproximation(),PiecewiseApproximation(),integrator,observer);
}

void run_noisy_system(SystemType system, const NoisyOrbitObserver& observer) {
    run_noisy_system(std::get<0>(system),std::get<1>(system),std::get<2>(system),std::get<3>(system),std::get<4>(system),std::get<5>(system),observer);
}

}
