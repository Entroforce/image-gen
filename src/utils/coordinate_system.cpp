#include <utils/coordinate_system.h>

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iomanip>

#include <utils/coordinates.h>
#include <utils/conversions.h>

namespace utils::cordinate_system {

namespace {

coordinates::CartesianCoordinate RotateEquatorialPosition(coordinates::CartesianCoordinate pos) {
  // multiplying by R_z(-16.13)
  double alpha = -16.13 * M_PI / 180.0;

  auto x1 =
      pos.x * std::cos(alpha) - pos.y * std::sin(alpha);
  auto y1 =
      pos.x * std::sin(alpha) + pos.y * std::cos(alpha);
  auto z1 = pos.z;

  // multiplying by R_x(-26.13)
  alpha = -26.13 * M_PI / 180.0;

  auto x2 = x1;
  auto y2 = y1 * std::cos(alpha) - z1 * std::sin(alpha);
  auto z2 = y1 * std::sin(alpha) + z1 * std::cos(alpha);

  return coordinates::CartesianCoordinate{x2, y2, z2};
}

}

coordinates::SphericalCoordinate EquatorialCartesianEarthToSolarSpherical(coordinates::CartesianCoordinate pos, double& alpha) {
  // Earth position w.r.t Sun
  coordinates::CartesianCoordinate earth_position{pos.x * -1, pos.y * -1,
                                     pos.z * -1};
  
  auto [rot_x, rot_y, rot_z] = RotateEquatorialPosition(earth_position);

  // Find alpha so that the rotation R_z(alpha) vanish the y coordinate
  alpha = std::atan2(-rot_y, rot_x);
  earth_position.x = rot_x * std::cos(alpha) - rot_y * std::sin(alpha);
  earth_position.y = rot_x * std::sin(alpha) + rot_y * std::cos(alpha);
  earth_position.z = rot_z;

  return conversions::CartesianToSpherical(earth_position);
}

coordinates::SphericalCoordinate EquatorialCartesianStereoAEarthToSolarSpherical(coordinates::CartesianCoordinate pos, double alpha) {
  auto [rot_x, rot_y, rot_z] = RotateEquatorialPosition(pos);

  pos.x = rot_x * std::cos(alpha) - rot_y * std::sin(alpha);
  pos.y = rot_x * std::sin(alpha) + rot_y * std::cos(alpha);
  pos.z = rot_z;

  return conversions::CartesianToSpherical(pos);
}

}

