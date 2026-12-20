/***************************************************************************
 *            vanderpol.cpp
 *
 *  Copyright  2017-20  Luca Geretti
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

#include "utility/stopwatch.hpp"
#include "ariadne.hpp"
#include "reasoning/stl_orbit.hpp"
#include "drawing/drawing_command_line_interface.hpp"

using namespace Ariadne;

int main(int argc, const char* argv[])
{
    if (not DrawingCommandLineInterface().acquire(argc, argv)) return -1;

    LOGGING_PRINTLN("van der Pol oscillator");

    RealConstant mu("mu",1);
    RealVariable x("x"), y("y");

    OrdinaryDifferentialAlgebraicEquation dynamics({dot(x)=y, dot(y)= mu*y*(1-sqr(x))-x});

    ContinuousTimeEvolver<ApproximateTag> simulator(dynamics);
    simulator.configuration().set_step_size(0.02);

    StepMaximumError max_err=1e-6;

    GradedTaylorSeriesIntegrator integrator(max_err);
    integrator.set_affine_preconditioning(AffinePreconditioningStrategy::QR, ExactDouble(1e-6));

    ContinuousTimeEvolver<ValidatedTag> evolver(dynamics,integrator);
    evolver.configuration().set_maximum_enclosure_radius(1.0);
    evolver.configuration().set_maximum_step_size(0.02);
    evolver.configuration().set_maximum_spacial_error(1e-6);
    LOGGING_PRINTLN(evolver.configuration());

    Real x0 = 1.40_dec;
    Real y0 = 2.40_dec;
    Real eps_x0 = 0.15_dec;
    Real eps_y0 = 0.05_dec;

    RealExpressionBoundedConstraintSet initial_set({x0-eps_x0<=x<=x0+eps_x0,y0-eps_y0<=y<=y0+eps_y0});

    LOGGING_PRINTLN("Initial set: " << initial_set);
    Real evolution_time = 7;

    Stopwatch<Milliseconds> sw;
    LOGGING_PRINTLN("Computing simulation...");
    auto simulation = simulator.orbit(initial_set,evolution_time);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");

    LOGGING_PRINTLN("Plotting...");;
    LabelledFigure fig(Axes2d(-2.5,x,2.5,-3.0,y,3.0));
    fig.draw(simulation);
    fig.write("vanderpol_simulation");

    sw.restart();
    LOGGING_PRINTLN("Computing evolution... ");
    auto evolution = evolver.orbit(initial_set,evolution_time,Semantics::UPPER);
    sw.click();
    LOGGING_PRINTLN_AT(1,"Done in " << sw.elapsed_seconds() << " seconds.");

    // Check recurring visits to positive and negative oscillation thresholds.
    auto specification = G(F(predicate(x>=1), {0,6}) && F(predicate(x<=-1), {0,6}), {0,1});
    LOGGING_PRINTLN("STL satisfaction: " << satisfies(specification, evolution, Rational(0)));
    LOGGING_PRINTLN("STL robustness: " << robustness(specification, evolution, Rational(0)));

    LOGGING_PRINTLN("Plotting...");
    fig.clear();
    fig.draw(evolution);
    fig.write("vanderpol_evolution");
    return 0;
}
