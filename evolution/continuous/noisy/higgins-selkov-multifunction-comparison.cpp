/***************************************************************************
 *            higgins-selkov-multifunction-comparison.cpp
 *
 *  Copyright  2026 Luca Geretti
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
#include "drawing/drawing_command_line_interface.hpp"
#include "integration/multifunction_integrator.hpp"
#include "integration/selected_inclusion_integrator.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <iostream>
#include <optional>

using namespace Ariadne;

#include "higgins-selkov.hpp"

namespace {

using Result = Orbit<LabelledEnclosure>;
using GraphicsBox = LabelledEnclosure::EuclideanBoundingBoxType;

template<class Integrator>
std::optional<Result> run(const String& name, const OrdinaryDifferentialAlgebraicInclusion& system,
                          const RealVariablesBox& initial, const Real& duration, double step,
                          const Integrator& integrator) {
    std::cout << "\n" << name << ": evolving..." << std::endl;
    const auto start = std::chrono::steady_clock::now();
    try {
        ContinuousTimeEvolver<ValidatedTag> evolver(system, integrator);
        // Keep the same maximum step and default enclosure policies for both methods.
        evolver.configuration().set_maximum_step_size(step);
        auto orbit = evolver.orbit(initial, duration, Semantics::UPPER);
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();

        if (orbit.final().size() == 0u || orbit.reach().size() == 0u) {
            std::cerr << name << ": no complete orbit returned (" << seconds << " s)\n";
            return std::nullopt;
        }
        const auto final_box = orbit.final().bounding_box().euclidean_set();
        const double final_volume = volume(final_box).get_d();
        SizeType max_parameters = 0u;
        for (const auto& enclosure : orbit.reach()) {
            max_parameters = std::max(max_parameters, enclosure.number_of_parameters());
        }
        for (const auto& enclosure : orbit.final()) {
            max_parameters = std::max(max_parameters, enclosure.number_of_parameters());
        }

        // Evolution time excludes statistics and plotting.
        std::cout << name << "\n"
                  << "  elapsed time (s): " << seconds << "\n"
                  << "  reach enclosures: " << orbit.reach().size() << "\n"
                  << "  final enclosures: " << orbit.final().size() << "\n"
                  << "  peak enclosure parameters: " << max_parameters << "\n"
                  << "  final bounding box: " << final_box << "\n"
                  << "  final bounding-box volume: " << final_volume << "\n"
                  << "  score (inverse geometric mean width): "
                  << 1.0 / std::pow(final_volume, 1.0 / final_box.dimension()) << std::endl;
        return orbit;
    } catch (const std::exception& error) {
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        std::cerr << name << ": failed after " << seconds << " s: " << error.what() << std::endl;
        return std::nullopt;
    }
}

void extend_graphics_box(GraphicsBox& box, const Result& orbit) {
    for (const auto& enclosure : orbit.reach()) {
        box = hull(box, enclosure.euclidean_set().bounding_box());
    }
    for (const auto& enclosure : orbit.final()) {
        box = hull(box, enclosure.euclidean_set().bounding_box());
    }
}

void plot(const String& name, const Result& orbit, const Axes2d& axes) {
    LabelledFigure figure(axes);
    figure.draw(orbit);
    figure.write(name.c_str());
}

} // namespace

int main(int argc, const char* argv[]) {
    if (not DrawingCommandLineInterface().acquire(argc, argv)) return -1;

    const auto [name, dynamics, inputs, initial, duration, step] = HS();
    const OrdinaryDifferentialAlgebraicInclusion system(dynamics, inputs);

    // Reuse the numerical configuration of noisy-utilities.hpp for the
    // selected parametric method. The native first-order method has no
    // corresponding order or local error tolerance.
    const ThresholdSweeper<FloatDP> sweeper(DoublePrecision(), 1e-8);
    const TaylorPicardIntegrator backend(
        step_maximum_error = 1e-3,
        sweeper,
        lipschitz_tolerance = 0.5_x,
        minimum_temporal_order = 4,
        maximum_temporal_order = 12);
    const SelectedParametricMultifunctionIntegrator selected(
        backend, ConstantApproximation(), AffineApproximation());
    const TaylorMultifunctionIntegrator taylor;

    std::cout << "Higgins-Selkov: " << name << "\n"
              << "Evolution horizon: " << duration << "\n"
              << "Maximum step: " << step << "\n"
              << "Selected method: constant reach, affine endpoint" << std::endl;

    // Run the established method first, so its statistics are available
    // even if the native first-order method is expensive.
    const auto parametric = run("SelectedParametricMultifunctionIntegrator (constant + affine)",
                                system, initial, duration, step, selected);
    const auto native = run("TaylorMultifunctionIntegrator", system, initial, duration, step, taylor);

    // Use identical axes to make the two phase portraits comparable.
    if (parametric || native) {
        GraphicsBox graphics_box(system.dimension());
        if (parametric) extend_graphics_box(graphics_box, *parametric);
        if (native) extend_graphics_box(graphics_box, *native);
        const auto x = system.state_space()[0u];
        const auto y = system.state_space()[1u];
        const Axes2d axes(graphics_box[0u].lower_bound().get_d(), x, graphics_box[0u].upper_bound().get_d(),
                          graphics_box[1u].lower_bound().get_d(), y, graphics_box[1u].upper_bound().get_d());
        if (parametric) plot("HS-selected-constant-affine", *parametric, axes);
        if (native) plot("HS-taylor-multifunction", *native, axes);
    }
    return parametric && native ? 0 : 1;
}
