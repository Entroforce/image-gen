#pragma once

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

#include <utils/coordinates.h>

namespace utils::cordinate_system {

coordinates::SphericalCoordinate EquatorialCartesianEarthToSolarSpherical(coordinates::CartesianCoordinate pos, double& alpha);
coordinates::SphericalCoordinate EquatorialCartesianStereoAEarthToSolarSpherical(coordinates::CartesianCoordinate pos, double alpha);

}  // namespace utils::cordinate_system
