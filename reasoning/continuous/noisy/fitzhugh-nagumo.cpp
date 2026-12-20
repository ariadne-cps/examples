/***************************************************************************
 *            fitzhugh-nagumo.cpp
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

#include "../../../evolution/continuous/noisy/fitzhugh-nagumo.hpp"
#include "noisy-stl-utilities.hpp"

using namespace Ariadne;


int main()
{
    RealVariable x("x");
    // Check whether excitation is followed by a return below the resting threshold.
    auto specification = F(predicate(x>=1) && F(predicate(x<=0), {0,5}), {0,5});
    run_noisy_stl_system(FN(), specification);
}
