#pragma once

namespace coordinates {

class SphericalCoordinate {
public:
  SphericalCoordinate(double radial, double colatitude, double longitude)
      : radial(radial), colatitude(colatitude), longitude(longitude) {}

  double radial;
  double colatitude;
  double longitude;
};

class CartesianCoordinate {
public:
  CartesianCoordinate(double x, double y, double z) : x(x), y(y), z(z) {}
  CartesianCoordinate() : CartesianCoordinate(0, 0, 0) {}

  double x;
  double y;
  double z;
};

} // namespace coordinates
