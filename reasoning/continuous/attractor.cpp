/***************************************************************************
 *            attractor.cpp
 *
 *  Copyright  2017-20  Luca Geretti, Pieter Collins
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
#include "reasoning/stl_orbit.hpp"
#include "reasoning/labelled_augmented_paving_value_drawing.hpp"
#include "drawing/drawing_command_line_interface.hpp"

using namespace Ariadne;
#include "utility/stopwatch.hpp"

int main(int argc, const char* argv[])
{
    if (not DrawingCommandLineInterface().acquire(argc, argv)) return -1;

    RealVariable x("x"), y("y");
    OrdinaryDifferentialAlgebraicEquation system(List<DottedRealAssignment>{dot(x)=2*x-x*y,dot(y)=2*x*x-y});
    RealExpressionBoundedConstraintSet initial_set = {{0.9_dec<=x<=1,-2.2_dec<=y<=-2},{sqr(x)+sqr(y+2)<=1}};
    RealExpressionBoundedConstraintSet safe_set = {{-1<=x<=4,-4<=y<=6},{sqr(x-2)+sqr(y-1)<=22}};
    LOGGING_PRINTLN_VAR(system);
    LOGGING_PRINTLN_VAR(initial_set);
    LOGGING_PRINTLN_VAR(safe_set);

    auto initial_constraint_set = initial_set.euclidean_set(system.state_space());
    auto safe_constraint_set = safe_set.euclidean_set(system.state_space());
    LOGGING_PRINTLN_VAR(initial_constraint_set);
    LOGGING_PRINTLN_VAR(safe_constraint_set);

    Real evolution_time = 50;

    Stopwatch<Microseconds> sw;

    ContinuousTimeEvolver<ApproximateTag> simulator(system);
    simulator.configuration().set_step_size(0.1);
    simulator.configuration().set_sampling_counts(SamplingCounts{{x, 6u}, {y, 6u}});
    LOGGING_PRINTLN("Simulating...");
    auto orbit = simulator.orbit(initial_set,evolution_time);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");
    LabelledFigure g(Axes2d(-2.0,x,5.0,-4.0,y,6.0));
    g << orbit;
    g.write("attractor_simulation");

    GradedTaylorSeriesIntegrator affine_integrator(0.001);
    affine_integrator.set_minimum_spacial_order(1);
    affine_integrator.set_maximum_spacial_order(1);
    LOGGING_PRINTLN("Evolving with affine integrator...");
    ContinuousTimeEvolver<ValidatedTag> affine_evolver(system,affine_integrator);
    affine_evolver.configuration().set_maximum_step_size(0.1);
    sw.restart();
    auto affine_evolver_orbit = affine_evolver.orbit(initial_set,evolution_time,Semantics::UPPER);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");
    g.clear();
    g << affine_evolver_orbit;
    g.write("attractor_evolution_affine");

    GradedTaylorSeriesIntegrator nonlinear_integrator(0.001);
    LOGGING_PRINTLN("Evolving with nonlinear integrator...");
    ContinuousTimeEvolver<ValidatedTag> nonlinear_evolver(system,nonlinear_integrator);
    nonlinear_evolver.configuration().set_maximum_step_size(0.1);
    sw.restart();
    auto nonlinear_evolver_orbit = nonlinear_evolver.orbit(initial_set,evolution_time,Semantics::UPPER);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");
    g.clear();
    g << nonlinear_evolver_orbit;
    g.write("attractor_evolution_nonlinear");

    // Check finite-time safety and eventual entry into a neighbourhood of the positive equilibrium.
    auto specification = G(predicate(sqr(x-2)+sqr(y-1)<=22) && predicate(x>=-1) && predicate(x<=4) && predicate(y>=-4) && predicate(y<=6), {0,50}) && F(predicate(sqr(x-1)+sqr(y-2)<=1), {0,50});
    LOGGING_PRINTLN("STL satisfaction: " << satisfies(specification, nonlinear_evolver_orbit, Rational(0)));
    LOGGING_PRINTLN("STL robustness: " << robustness(specification, nonlinear_evolver_orbit, Rational(0)));

    ContinuousReachabilityAnalyser analyser(nonlinear_evolver);
    analyser.configuration().set_transient_time(0.75_dec);
    analyser.configuration().set_lock_to_grid_time(0.75_dec);
    analyser.configuration().set_maximum_grid_extent(5);

    LOGGING_PRINTLN("Computing safety...");
    sw.restart();
    auto safety = analyser.verify_safety(initial_constraint_set,safe_constraint_set);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");
    LOGGING_PRINTLN_VAR(safety.is_safe);
    g.clear();
    g << fill_colour(lightgrey);
    PavingDrawing::draw(g, safety.safe_set);
    g << fill_colour(orange);
    PavingDrawing::draw(g, safety.chain_reach_set);
    g.write("attractor_chain_reach");
    return 0;
}
