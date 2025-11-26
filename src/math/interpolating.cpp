#include <math/interpolating.h>

#include <cmath>
#include <iostream>

#include <settings/settings.h>
#include <utils/coordinates.h>
#include <utils/dbl-internal.h>

namespace interpolating {

namespace {

constexpr double FACTOR = 7.0;

std::vector<coordinates::SphericalCoordinate>
GetPlanePoints(const coordinates::SphericalCoordinate &earth_spherical,
               const settings::Settings &settings) {
  std::vector<coordinates::SphericalCoordinate> points;

  auto factored_XN1 = settings.radius_dimensions * FACTOR;
  auto factored_XN3 = settings.longitude_dimensions * FACTOR;
  auto factored_radius_step = settings.radius_step / FACTOR;
  auto factored_longitude_step = settings.longitude_step / FACTOR;
  points.reserve(factored_XN1 * factored_XN3);

  for (std::size_t i = 0; i < factored_XN1; ++i) {
    for (std::size_t k = 0; k < factored_XN3; ++k) {
      coordinates::SphericalCoordinate point{
          settings.radius_start + i * factored_radius_step,
          earth_spherical.colatitude,
          settings.longitude_start + k * factored_longitude_step};

      points.push_back(point);
    }
  }

  return points;
}

std::vector<coordinates::SphericalCoordinate>
GetSegmentPoints(const coordinates::SphericalCoordinate &earth_spherical,
                 const settings::Settings &settings) {
  std::vector<coordinates::SphericalCoordinate> points;

  auto factored_XN1 = settings.radius_dimensions * FACTOR;
  auto factored_XN2 = settings.latitude_dimensions * FACTOR;
  auto factored_radius_step = settings.radius_step / FACTOR;
  auto factored_latitude_step = settings.latitude_step / FACTOR;
  points.reserve(factored_XN1 * factored_XN2);

  for (std::size_t i = 0; i < factored_XN1; ++i) {
    for (std::size_t j = 0; j < factored_XN2; ++j) {
      coordinates::SphericalCoordinate point{
          settings.radius_start + i * factored_radius_step,
          settings.latitude_start + j * factored_latitude_step,
          earth_spherical.longitude};

      points.push_back(point);
    }
  }

  return points;
}

int Check_ijk(int *i, int *j, int *k, const settings::Settings &settings) {
  if (*i < 0 || *i >= settings.radius_dimensions) {
    fprintf(stderr, "bad i = %d\n", *i);
    return 0;
  }
  if (*j < 0 || *j >= settings.latitude_dimensions) {
    fprintf(stderr, "bad j = %d\n", *j);
    return 0;
  }
  while (*k < 0)
    *k += settings.longitude_dimensions;
  while (*k >= settings.longitude_dimensions)
    *k -= settings.longitude_dimensions;
  return 1;
}

double GetCellRho(const dbl::internal::Matrix &matrix, int i, int j, int k) {
  const auto settings = settings::Settings::GetSettings();
  if (!Check_ijk(&i, &j, &k, settings))
    return 0;

  return matrix[k][j][i].value.rho;
}

double GetCellVelocity(const dbl::internal::Matrix &matrix, int i, int j,
                       int k) {
  const auto settings = settings::Settings::GetSettings();
  if (!Check_ijk(&i, &j, &k, settings))
    return 0;

  return matrix[k][j][i].value.velocity;
}


} // namespace

std::vector<dbl::internal::Value> TrilinearInterpolation(
    const std::vector<coordinates::SphericalCoordinate> &points,
    const dbl::internal::Matrix &matrix, const settings::Settings &settings) {
  std::vector<dbl::internal::Value> result;
  result.reserve(points.size());

  dbl::internal::Value value;
  for (const auto &point : points) {
    int i = std::min(
        int(settings.radius_dimensions - 1),
        (int)((point.radial - settings.radius_start) / settings.radius_step));
    int j = std::min(int(settings.latitude_dimensions - 1),
                     (int)((point.colatitude - settings.latitude_start) /
                           settings.latitude_step));
    if (point.longitude < 0)
      printf("bad longitude = %le\n", point.longitude);
    int k =
        (point.longitude - settings.longitude_start) / settings.longitude_step;

    auto corner = GetCornerByIndex(i, j, k, settings);
    double x = point.radial, y = point.colatitude, z = point.longitude;
    double x1 = corner.radial, x2 = corner.radial + settings.radius_step;
    double y1 = corner.colatitude,
           y2 = corner.colatitude + settings.latitude_step;
    double z1 = corner.longitude,
           z2 = corner.longitude + settings.longitude_step;

    int i1 = std::min(i + 1, int(settings.radius_dimensions - 1));
    int j1 = std::min(j + 1, int(settings.latitude_dimensions - 1));

    auto interpolated_rho = CommonTrilinearInterpolation(
      i, i1, j, j1, k, k + 1,
      x, x1, x2,
      y, y1, y2,
      z, z1, z2,
      [&matrix](int i, int j, int k) { return GetCellRho(matrix, i, j, k); });
    auto interpolated_velocity = CommonTrilinearInterpolation(
      i, i1, j, j1, k, k + 1,
      x, x1, x2,
      y, y1, y2,
      z, z1, z2,
      [&matrix](int i, int j, int k) { return GetCellVelocity(matrix, i, j, k); });


    value.rho = interpolated_rho;
    value.velocity = interpolated_velocity;
    result.push_back(value);
  }

  return result;
}

InterpolationResult
InterpolateCircles(const dbl::internal::Matrix &matrix,
                   const coordinates::SphericalCoordinate &earth_spherical) {
  const auto &settings = settings::Settings::GetSettings();
  auto points = GetPlanePoints(earth_spherical, settings);

  auto interpolated_values = TrilinearInterpolation(points, matrix, settings);
  return InterpolationResult{points, interpolated_values};
}

InterpolationResult
InterpolateSegments(const dbl::internal::Matrix &matrix,
                    const coordinates::SphericalCoordinate &earth_spherical) {
  const auto &settings = settings::Settings::GetSettings();
  auto points = GetSegmentPoints(earth_spherical, settings);

  auto interpolated_values = TrilinearInterpolation(points, matrix, settings);
  return InterpolationResult{points, interpolated_values};
}

double CommonTrilinearInterpolation(
    int i, int i1, int j, int j1, int k, int k1,
    double x, double x1, double x2,
    double y, double y1, double y2,
    double z, double z1, double z2,
    const std::function<double(int i, int j, int k)>& val_extractor) {
  const double denominator = (x2 - x1) * (y2 - y1) * (z2 - z1);
  double result =
      (x2 - x) * (y2 - y) * (z2 - z) * val_extractor(i, j, k) /
          denominator +
      (x2 - x) * (y - y1) * (z2 - z) * val_extractor(i, j1, k) /
          denominator +
      (x2 - x) * (y2 - y) * (z - z1) * val_extractor(i, j, k + 1) /
          denominator +
      (x2 - x) * (y - y1) * (z - z1) * val_extractor(i, j1, k + 1) /
          denominator +
      (x - x1) * (y2 - y) * (z2 - z) * val_extractor(i1, j, k) /
          denominator +
      (x - x1) * (y - y1) * (z2 - z) * val_extractor(i1, j1, k) /
          denominator +
      (x - x1) * (y2 - y) * (z - z1) * val_extractor(i1, j, k + 1) /
          denominator +
      (x - x1) * (y - y1) * (z - z1) * val_extractor(i1, j1, k + 1) /
          denominator;
  
  return result;
}

coordinates::SphericalCoordinate GetCornerByIndex(int i, int j, int k, const settings::Settings &settings) {
  auto radial = settings.radius_start + i * settings.radius_step;
  auto colatitude = settings.latitude_start + j * settings.latitude_step;
  auto longitude = settings.longitude_start + k * settings.longitude_step;

  return coordinates::SphericalCoordinate(radial, colatitude, longitude);
}

double interpolate_1d(double a, double b, double t) {
  return a * (1 - t) + b * t;
}

} // namespace interpolating
