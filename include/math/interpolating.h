#pragma once

#include <vector>
#include <functional>

#include <utils/coordinates.h>
#include <utils/dbl-internal.h>
#include <settings/settings.h>

namespace interpolating {

struct InterpolationResult {
  std::vector<coordinates::SphericalCoordinate> points;
  std::vector<dbl::internal::Value> values;
};

InterpolationResult
InterpolateCircles(const dbl::internal::Matrix &matrix,
                   const coordinates::SphericalCoordinate &earth_spherical);

InterpolationResult
InterpolateSegments(const dbl::internal::Matrix &matrix,
                    const coordinates::SphericalCoordinate &earth_spherical);

double CommonTrilinearInterpolation(
    int i, int i1, int j, int j1, int k, int k1,
    double x, double x1, double x2,
    double y, double y1, double y2,
    double z, double z1, double z2,
    const std::function<double(int i, int j, int k)>& val_extractor);

std::vector<dbl::internal::Value> TrilinearInterpolation(
    const std::vector<coordinates::SphericalCoordinate> &points,
    const dbl::internal::Matrix &matrix, const settings::Settings &settings);
  
coordinates::SphericalCoordinate GetCornerByIndex(int i, int j, int k, const settings::Settings &settings);

double interpolate_1d(double a, double b, double t);

} // namespace interpolating
