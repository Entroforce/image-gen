#pragma once

#include <string>
#include <memory>

#include <utils/date.h>

namespace settings {

class Settings {
private:
  static std::shared_ptr<Settings> settings_;

  static void SetSettings(std::shared_ptr<Settings> settings);

public:
  friend const Settings &ParseSettings(const std::string &path);

  static const Settings &GetSettings();

  std::string font;
  std::string sun_positions_path;
  std::string stereo_a_path;
  std::size_t image_width;
  std::size_t image_height;
  std::size_t cores;

  std::size_t radius_dimensions;
  std::size_t latitude_dimensions;
  std::size_t longitude_dimensions;

  double radius_start, radius_end;
  double latitude_start, latitude_end;
  double longitude_start, longitude_end;

  double radius_step;
  double latitude_step;
  double longitude_step;

  std::size_t dbls_start;
  std::size_t dbls_end;
  std::size_t render_every;
  std::size_t chart_every;
  std::size_t minutes_increment;
};

const Settings &ParseSettings(const std::string &path);

} // namespace settings
