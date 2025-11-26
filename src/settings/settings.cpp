#include <settings/settings.h>

#include <cassert>
#include <exception>
#include <fstream>

#include "../../third-party/ini-reader/ini-reader.h"

namespace settings {

#define ASSERT(expr) \
    do {  \
        if (!(expr)) {  \
            throw std::runtime_error("Assertion failed: " #expr); \
        } \
    } while (0) \

std::shared_ptr<Settings> Settings::settings_;

void Settings::SetSettings(std::shared_ptr<Settings> settings) {
  settings_ = std::move(settings);
}

const Settings &Settings::GetSettings() {
  if (!settings_)
    throw std::runtime_error("no settings object was set");
  return *settings_;
}

const Settings &ParseSettings(const std::string &path) {
  INIReader reader(path);
  if (reader.ParseError() < 0) {
    throw std::runtime_error("unable to open settings file " + path);
  }

  auto settings = std::make_shared<Settings>();
  settings->font = reader.Get("service", "font", "pt sans");
  settings->sun_positions_path = reader.Get("service", "sun_positions_path", "");
  settings->stereo_a_path = reader.Get("service", "stereo_a_path", "");
  settings->image_width = reader.GetUnsigned("service", "image_width", 1360);
  settings->image_height = reader.GetUnsigned("service", "image_height", 1000);
  settings->cores = reader.GetUnsigned("service", "cores", 1);

  settings->radius_dimensions = reader.GetUnsigned("dimensions", "radius", -1);
  settings->latitude_dimensions =
      reader.GetUnsigned("dimensions", "latitude", -1);
  settings->longitude_dimensions =
      reader.GetUnsigned("dimensions", "longitude", -1);
  ASSERT(settings->radius_dimensions > 0 && settings->latitude_dimensions > 0 &&
         settings->longitude_dimensions > 0);

  settings->radius_start = reader.GetReal("bounds", "radius_start", 0);
  settings->radius_end = reader.GetReal("bounds", "radius_end", 0);
  ASSERT(settings->radius_end > settings->radius_start);

  settings->latitude_start = reader.GetReal("bounds", "latitude_start", 0);
  settings->latitude_end = reader.GetReal("bounds", "latitude_end", 0);
  ASSERT(settings->latitude_end > settings->latitude_start);

  settings->longitude_start = reader.GetReal("bounds", "longitude_start", 0);
  settings->longitude_end = reader.GetReal("bounds", "longitude_end", 0);
  ASSERT(settings->longitude_end > settings->longitude_start);

  settings->dbls_start = reader.GetUnsigned("dbls", "dbls_start", 10);
  settings->dbls_end = reader.GetUnsigned("dbls", "dbls_end", 131);
  ASSERT(settings->dbls_end > settings->dbls_start);

  settings->render_every = reader.GetUnsigned("dbls", "render_every", 1);
  settings->chart_every = reader.GetUnsigned("dbls", "chart_every", 1);
  settings->minutes_increment = reader.GetUnsigned("dbls", "minutes_increment", 60);

  settings->radius_step = (settings->radius_end - settings->radius_start) /
                          settings->radius_dimensions;
  settings->latitude_step =
      (settings->latitude_end - settings->latitude_start) /
      settings->latitude_dimensions;
  settings->longitude_step =
      (settings->longitude_end - settings->longitude_start) /
      settings->longitude_dimensions;

  Settings::SetSettings(std::move(settings));
  return Settings::GetSettings();
}

} // namespace settings
