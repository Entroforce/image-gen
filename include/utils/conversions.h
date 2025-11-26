#pragma once

#include <cmath>

#include <utils/coordinates.h>

namespace conversions {

inline coordinates::CartesianCoordinate
SphericalToCartesian(const coordinates::SphericalCoordinate &spherical) {
  return coordinates::CartesianCoordinate{
      spherical.radial * std::sin(spherical.colatitude) *
          std::cos(spherical.longitude),
      spherical.radial * std::sin(spherical.colatitude) *
          std::sin(spherical.longitude),
      spherical.radial * std::cos(spherical.colatitude)};
}

inline coordinates::SphericalCoordinate
CartesianToSpherical(const coordinates::CartesianCoordinate &cartesian) {
  double radial =
      std::sqrt(std::pow(cartesian.x, 2) + std::pow(cartesian.y, 2) +
                std::pow(cartesian.z, 2));
  return coordinates::SphericalCoordinate{
      radial,
      std::acos(cartesian.z / radial),            // [0, pi]
      std::atan2(cartesian.y, cartesian.x) + M_PI // [-pi, pi] + pi = [0, 2pi]
  };
}

} // namespace conversions
