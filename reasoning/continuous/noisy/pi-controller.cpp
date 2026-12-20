/***************************************************************************
 *            pi-controller.cpp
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
#include "../../../evolution/continuous/noisy/pi-controller.hpp"
#include "noisy-stl-utilities.hpp"

int main(int argc, const char* argv[])
{
    if (not DrawingCommandLineInterface().acquire(argc, argv)) return -1;

    RealVariable v("v");
    // Check settling near the reference velocity without excessive overshoot.
    auto specification = F(G(predicate(v>=19) && predicate(v<=21), {0,1}), {0,4}) && G(predicate(v<=22), {0,5});
    run_noisy_stl_system(PI(), specification);
    return 0;
}
