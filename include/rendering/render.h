#pragma once

#include <algorithm>

#include <cairo/cairo.h>

#include "../../third-party/colormap/colormap.hpp"

#include <math/interpolating.h>
#include <settings/settings.h>
#include <utils/coordinates.h>
#include <utils/dbl-internal.h>
#include <utils/date.h>

namespace rendering {

// NewValue = (((OldValue - OldMin) * (NewMax - NewMin)) / (OldMax - OldMin)) + NewMin
constexpr double MIN_RHO = 0;
constexpr double MIDDLE_RHO = 25;
constexpr double MAX_RHO = 60;

constexpr double MIN_VELOCITY = 200;
constexpr double MIDDLE_VELOCITY = 900;
constexpr double MAX_VELOCITY = 1600;

constexpr double MIDDLE_RHO_HEIGHT = (MIDDLE_RHO - MIN_RHO) / (MAX_RHO - MIN_RHO);
constexpr double MIDDLE_VELOCITY_HEIGHT = (MIDDLE_VELOCITY - MIN_VELOCITY) / (MAX_VELOCITY - MIN_VELOCITY);

constexpr float RADIUS = 140;

constexpr std::size_t COLORBAR_WIDTH = 10;
constexpr std::size_t COLORBAR_HEIGHT = 130;

constexpr std::size_t SPACE_BETWEEN_CIRCLES = 56;
constexpr std::size_t SPACE_BETWEEN_CIRCLE_SEGMENT = 70;
constexpr std::size_t DENSITY_PLOT_START_X = 126;
constexpr std::size_t DENSITY_PLOT_START_Y = 42;
constexpr std::size_t VELOCITY_PLOT_START_X = DENSITY_PLOT_START_X;
constexpr std::size_t VELOCITY_PLOT_START_Y  = DENSITY_PLOT_START_Y + RADIUS * 2 + SPACE_BETWEEN_CIRCLES;

constexpr std::size_t DENSITY_SEGMENT_PLOT_START_X = DENSITY_PLOT_START_X + RADIUS + SPACE_BETWEEN_CIRCLE_SEGMENT;
constexpr std::size_t DENSITY_SEGMENT_PLOT_START_Y = DENSITY_PLOT_START_Y;
constexpr std::size_t VELOCITY_SEGMENT_PLOT_START_X = DENSITY_SEGMENT_PLOT_START_X;
constexpr std::size_t VELOCITY_SEGMENT_PLOT_START_Y = DENSITY_SEGMENT_PLOT_START_Y + RADIUS * 2 + SPACE_BETWEEN_CIRCLES;

constexpr std::size_t COLORBAR_X = 56;
constexpr std::size_t DENSITY_COLORBAR_Y = DENSITY_PLOT_START_Y + RADIUS - COLORBAR_HEIGHT / 2;
constexpr std::size_t VELOCITY_COLORBAR_Y = VELOCITY_PLOT_START_Y + RADIUS - COLORBAR_HEIGHT / 2 + 11;

constexpr std::size_t CHART_WIDTH = 231;
constexpr std::size_t CHART_HEIGHT = 105;
constexpr std::size_t CHART_INNER_SHIFT_X = 3;
constexpr std::size_t CHART_INNER_SHIFT_Y = 5;

constexpr double EARTH_ECLIPTIC_LINE_WIDTH = 0.5;

constexpr auto colormap_name = "solarwind";
constexpr unsigned char BACKGROUND_COLOR[4] = {4, 10, 34, 255};

constexpr std::array<double, 3> STEREO_A_COLOR{0.7568627450980392, 0.2627450980392157, 0.3254901960784314};

class Renderer {
public:
  Renderer(interpolating::InterpolationResult circle,
           interpolating::InterpolationResult segment,
           const dbl::internal::Chart& chart,
           const dbl::internal::Chart& chart_stereo_a,
           const coordinates::SphericalCoordinate &earth_coordinate,
           const coordinates::SphericalCoordinate &stereo_a_coordinate,
           const utils::Date& date, std::vector<std::size_t> days,
           std::size_t image_index, int simulation_start_hour, std::string lang);

  void Render(const std::string& images_path);

private:
  void DrawSphericalObject(const coordinates::SphericalCoordinate &coordinate, bool skip_segments, const std::array<double, 3>& rgb, double rad, bool is_earth);
  void DrawEarthEcliptic(const coordinates::SphericalCoordinate& earth_coordinate);

  double MapToCircle(double x, double from_min, double from_max, double to_min,
                     double to_max);

  void CircleVariableProcessing(
      const coordinates::CartesianCoordinate &point,
      double value, std::size_t plot_start_x, std::size_t plot_start_y,
      const colormap::map<colormap::color<colormap::space::rgb>> &palette,
      double shift_x = 0, double shift_y = 0);

  void DrawCirclesContent();

  void DrawSegmentsContent();

  void DrawColorbars(int x_colorbars,
        int y_density, int y_velocity);
  void DrawBezierCurve(
        double x0, double y0,
        double x1, double y1,
        double x2, double y2,
        const std::array<double, 3>& rgb);
  
  void DrawChartAxis(
        int x_charts,
        int y_density,
        int y_velocity,
        int current_hour);
  
  void DrawChartsContent(const dbl::internal::Chart&chart,
                         std::string filename,                         
                         int x_charts,
                         int y_density,
                         int y_velocity,
                         const std::array<double, 3>& rgb);

  void ShowText(std::string_view text, double x, double y, double rotate_degree = 0);

  const settings::Settings &settings_;

  cairo_surface_t* surface_;
  cairo_t* device_;

  std::vector<coordinates::SphericalCoordinate> circle_points_;
  std::vector<coordinates::SphericalCoordinate> segment_points_;
  std::vector<dbl::internal::Value> circle_values_;
  std::vector<dbl::internal::Value> segment_values_;
  const dbl::internal::Chart& chart_;
  const dbl::internal::Chart& chart_stereo_a_;
  coordinates::SphericalCoordinate earth_coordinate_;
  coordinates::SphericalCoordinate stereo_a_coordinate_;
  const utils::Date date_;
  std::vector<std::size_t> days_;
  std::size_t image_index_;
  int simulation_start_hour_;
  std::string lang;
};

} // namespace rendering
