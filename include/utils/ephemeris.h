#pragma once

#include <vector>
#include <fstream>
#include <string>
#include <utils/coordinates.h>
#include <utils/conversions.h>
#include <utils/date.h>

namespace utils::ephemeris {

struct EphemerisRow {
  double jd;
  coordinates::CartesianCoordinate coordinate;
};

struct Ephemeris {
  std::vector<EphemerisRow> rows;

  coordinates::CartesianCoordinate get(const utils::Date& date) const;
  static Ephemeris ReadStereoAFromFile(const std::string& path);
  static Ephemeris ReadEarthFromFile(const std::string& path);
};

} 
