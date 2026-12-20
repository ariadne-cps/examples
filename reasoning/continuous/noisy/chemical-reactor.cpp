/***************************************************************************
 *            chemical-reactor.cpp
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
#include "drawing/drawing_command_line_interface.hpp"

using namespace Ariadne;
#include "../../../evolution/continuous/noisy/chemical-reactor.hpp"
#include "noisy-stl-utilities.hpp"

int main(int argc, const char* argv[])
{
    if (not DrawingCommandLineInterface().acquire(argc, argv)) return -1;

    RealVariable xA("xA"), xB("xB"), xC("xC");
    // Check bounded reactant concentrations and eventual product formation.
    auto specification = G(predicate(xA<=1) && predicate(xB<=1), {0,10}) && F(predicate(xC>=1/10_q), {0,10});
    run_noisy_stl_system(CR(), specification);
    return 0;
}
