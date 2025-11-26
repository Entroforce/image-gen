#pragma once

#include <settings/settings.h>
#include <utils/coordinates.h>

namespace orientation {

coordinates::SphericalCoordinate
GetSphericalCellCenter(std::size_t i, std::size_t j, std::size_t k) {
  const auto &settings = settings::Settings::GetSettings();

  double radial = settings.radius_start +
                  (i + 0.5) * (settings.radius_end - settings.radius_start) /
                      (settings.radius_dimensions * 1.0L);
  double colatitude = settings.latitude_start +
                      (j + 0.5) *
                          (settings.latitude_end - settings.latitude_start) /
                          (settings.latitude_dimensions * 1.0L);
  double longitude = settings.longitude_start +
                     (k + 0.5) *
                         (settings.longitude_end - settings.longitude_start) /
                         (settings.longitude_dimensions * 1.0L);

  longitude -= M_PI;

  return coordinates::SphericalCoordinate(radial, colatitude, longitude);
}

} // namespace orientation
