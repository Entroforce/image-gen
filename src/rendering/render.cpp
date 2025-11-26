#include <rendering/render.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <mutex>

#include <cairo/cairo.h>

#include "colormap/colormap.hpp"

#include <utils/coordinates.h>
#include <utils/conversions.h>

namespace rendering {

namespace {

struct SphericalObjectsCenters {
    size_t x, y;
    double angle1, angle2;
};

}

std::mutex chart_mutex;

Renderer::Renderer(interpolating::InterpolationResult circle,
                   interpolating::InterpolationResult segment,
                   const dbl::internal::Chart& chart,
                   const dbl::internal::Chart& chart_stereo_a,
                   const coordinates::SphericalCoordinate &earth_coordinate,
                   const coordinates::SphericalCoordinate &stereo_a_coordinate,
                   const utils::Date& date, std::vector<std::size_t> days,
                   std::size_t image_index, int simulation_start_hour, std::string lang)
    : settings_(settings::Settings::GetSettings()),
      surface_(cairo_image_surface_create(CAIRO_FORMAT_RGB24, settings_.image_width, settings_.image_height)),
      device_(cairo_create(surface_)),
      circle_points_(std::move(circle.points)),
      circle_values_(std::move(circle.values)),
      segment_points_(std::move(segment.points)),
      segment_values_(std::move(segment.values)),
      chart_(chart),
      chart_stereo_a_(chart_stereo_a),
      earth_coordinate_(earth_coordinate),
      stereo_a_coordinate_(stereo_a_coordinate), date_(date),
      days_(std::move(days)),
      image_index_(image_index),
      simulation_start_hour_(simulation_start_hour),
      lang(lang) {}

double Renderer::MapToCircle(double x, double from_min, double from_max, double to_min, double to_max) {
    return to_min + (x - from_min) * (to_max - to_min) / (from_max - from_min);
}

void Renderer::CircleVariableProcessing(
        const coordinates::CartesianCoordinate& point,
        double value,
        std::size_t plot_start_x, std::size_t plot_start_y,
        const colormap::map<colormap::color<colormap::space::rgb>>& palette,
        double shift_x, double shift_y) {

    // map x and y to [0, 2 * RADIUS]
    int
        pt_x = MapToCircle(point.x, -settings_.radius_end + shift_x, settings_.radius_end + shift_x, 0, 2 * RADIUS) + plot_start_x,
        pt_y = MapToCircle(point.y, -settings_.radius_end + shift_y, settings_.radius_end + shift_y, 0, 2 * RADIUS) + plot_start_y;

    cairo_surface_flush(surface_);
    unsigned char *current_row;
    int stride = cairo_image_surface_get_stride(surface_);
    current_row = &(cairo_image_surface_get_data(surface_)[stride * pt_y]);
    uint32_t *row = reinterpret_cast<uint32_t *>(current_row);

    uint32_t r = palette(value).getRed().getValue();
    uint32_t g = palette(value).getGreen().getValue();
    uint32_t b = palette(value).getBlue().getValue();
    row[pt_x] = (r << 16) | (g << 8) | b;
    cairo_surface_mark_dirty(surface_);
}


void Renderer::DrawCirclesContent() {
    auto rho_palette = colormap::palettes.at(colormap_name).rescale(MIN_RHO, MAX_RHO);
    auto velocity_palette = colormap::palettes.at(colormap_name).rescale(MIN_VELOCITY, MAX_VELOCITY);

    for (std::size_t i = 0; i < circle_points_.size(); ++i) {
        auto point = circle_points_[i]; point.longitude -= M_PI;
        auto cartesian = conversions::SphericalToCartesian(point);
        cartesian.y *= -1;

        CircleVariableProcessing(cartesian, circle_values_[i].rho,
                                 DENSITY_PLOT_START_X, DENSITY_PLOT_START_Y, rho_palette);
        CircleVariableProcessing(cartesian, circle_values_[i].velocity,
                                 VELOCITY_PLOT_START_X, VELOCITY_PLOT_START_Y, velocity_palette);
    }
}

void Renderer::DrawSegmentsContent() {
    auto rho_palette = colormap::palettes.at(colormap_name).rescale(MIN_RHO, MAX_RHO);
    auto velocity_palette = colormap::palettes.at(colormap_name).rescale(MIN_VELOCITY, MAX_VELOCITY);

    for (std::size_t i = 0; i < segment_points_.size(); ++i) {
        auto point = segment_points_[i]; point.longitude -= M_PI;
        auto cartesian = conversions::SphericalToCartesian(point);

        cartesian.y = cartesian.z;
        cartesian.y *= -1;
        CircleVariableProcessing(cartesian, segment_values_[i].rho,
                                 DENSITY_SEGMENT_PLOT_START_X, DENSITY_SEGMENT_PLOT_START_Y, rho_palette);
        CircleVariableProcessing(cartesian, segment_values_[i].velocity,
                                 VELOCITY_SEGMENT_PLOT_START_X, VELOCITY_SEGMENT_PLOT_START_Y, velocity_palette);
    }
}

void Renderer::DrawColorbars(
        int x_colorbars,
        int y_density, int y_velocity) {
    auto palette = colormap::palettes.at(colormap_name).rescale(0, COLORBAR_HEIGHT);

    cairo_surface_flush(surface_);

    unsigned char *current_row;
    int stride = cairo_image_surface_get_stride(surface_);

    for (auto y_colorbar: {y_density, y_velocity}) {
        current_row = &(cairo_image_surface_get_data(surface_)[stride * y_colorbar]);

        for (int i = 0; i < COLORBAR_HEIGHT; ++i) {
            auto color = palette(COLORBAR_HEIGHT - i - 1);

            uint32_t *row = reinterpret_cast<uint32_t *>(current_row);
            for (int j = 0; j < COLORBAR_WIDTH; ++j) {
                uint32_t r = color.getRed().getValue();
                uint32_t g = color.getGreen().getValue();
                uint32_t b = color.getBlue().getValue();
                row[x_colorbars + j] = (r << 16) | (g << 8) | b;
            }
            current_row += stride;
        }
    }

    cairo_surface_mark_dirty(surface_);
}

void Renderer::DrawBezierCurve(
        double x0, double y0,
        double x1, double y1,
        double x2, double y2,
        const std::array<double, 3>& rgb) {
    // B(t) = (1 - t)^2 * P0 + 2t * (1 - t) * P1 + t^2 * P2, t in [0, 1]
    double t = 0, step = 0.0001;
    cairo_set_source_rgb(device_, rgb[0], rgb[1], rgb[2]);
    cairo_move_to(device_, x0, y0);
    cairo_curve_to(device_, x0, y0, x1, y1, x2, y2);
    cairo_set_line_width(device_, 2.0);
    cairo_stroke(device_);
}

void Renderer::DrawChartsContent(const dbl::internal::Chart& chart,
                                 std::string filename,
                                 int x_charts,
                                 int y_density,
                                 int y_velocity,
                                 const std::array<double, 3>& rgb) {
    // x_charts -= 50;
    
    chart_mutex.lock();
    if (chart.data.empty() || chart.data.size() < 3) return;
    chart_mutex.unlock();

    FILE *fchart = fopen(filename.c_str(), "wt");
    chart_mutex.lock();
    for (int i = 0; i < chart.data.size(); i++)
    {
        fprintf(fchart, "%d %le %le\n", i, chart.data[i].rho, chart.data[i].velocity);
    }
    chart_mutex.unlock();
    fclose(fchart);
    
    chart_mutex.lock();
    auto space_between_hours = (CHART_WIDTH - 4) / (chart_.data.size() * 1.0);
    chart_mutex.unlock();

    // map Value to [0, height]
    dbl::internal::Value min{100000, 100000}, max{-100000, -100000};
    chart_mutex.lock();
    for (const auto& v : chart.data) {
        min.rho = std::min(min.rho, v.rho);
        max.rho = std::max(max.rho, v.rho);

        min.velocity = std::min(min.velocity, v.velocity);
        max.velocity = std::max(max.velocity, v.velocity);
    }
    chart_mutex.unlock();

    // std::cout << "min: " << min.rho << " " << min.velocity << "; max: " << max.rho << " " << max.velocity << std::endl;

    double chart_height = CHART_HEIGHT * 1.0;
    double scale_to_min = CHART_INNER_SHIFT_Y, scale_to_max = chart_height - CHART_INNER_SHIFT_Y;

    chart_mutex.lock();
    std::vector<double> rho_xs(chart.data.size()), velocity_xs(chart.data.size()),
                        rho_ys(chart.data.size()), velocity_ys(chart.data.size());
    for (std::size_t i = 0; i < chart.data.size(); ++i) {
        auto scaled_rho = scale_to_min + (scale_to_max - scale_to_min) * (chart.data[i].rho - min.rho) / (max.rho - min.rho);
        rho_xs[i] = x_charts + CHART_INNER_SHIFT_X + space_between_hours * i;
        rho_ys[i] = y_density + CHART_HEIGHT - scaled_rho;

        auto scaled_velocity = scale_to_min + (scale_to_max - scale_to_min) * (chart.data[i].velocity - min.velocity) / (max.velocity - min.velocity);
        velocity_xs[i] = x_charts + CHART_INNER_SHIFT_X + space_between_hours * i;
        velocity_ys[i] = y_velocity + CHART_HEIGHT - scaled_velocity;
    }
    chart_mutex.unlock();

    std::size_t i = 0;
    chart_mutex.lock();
    while (i < chart.data.size() - 2) {
        DrawBezierCurve(rho_xs[i], rho_ys[i],
                        rho_xs[i+1], rho_ys[i+1],
                        rho_xs[i+2], rho_ys[i+2],
                        rgb);
        DrawBezierCurve(velocity_xs[i], velocity_ys[i],
                        velocity_xs[i+1], velocity_ys[i+1],
                        velocity_xs[i+2], velocity_ys[i+2],
                        rgb);
        i += 2;
    }
    chart_mutex.unlock();
}

void Renderer::DrawChartAxis(
        int x_charts,
        int y_density,
        int y_velocity,
        int current_hour) {

    chart_mutex.lock();
    if (chart_.data.empty()) { return; }
    const auto space_between_hours = 1. * (CHART_WIDTH - 4) / (chart_.data.size());
    chart_mutex.unlock();


    cairo_set_source_rgb(device_, 1, 1, 0);
    cairo_rectangle(device_,
                    current_hour * space_between_hours + x_charts + CHART_INNER_SHIFT_X + 0.5,
                    y_density + 0.5,
                    1,
                    CHART_HEIGHT);
    cairo_rectangle(device_,
                    current_hour * space_between_hours + x_charts + CHART_INNER_SHIFT_X + 0.5,
                    y_velocity + 0.5,
                    1,
                    CHART_HEIGHT);
    cairo_stroke(device_);

    cairo_set_font_size(device_, 14.0);
    cairo_set_source_rgb(device_, 1.0, 1.0, 1.0);

    const auto space_between_days = space_between_hours * 24.0;
    const auto offset_wrt_simulation_start_hour = space_between_hours * simulation_start_hour_;

    // X
    for (std::size_t i = 0; i < days_.size(); ++i) {
        auto buffer = std::to_string(days_[i]);
        auto x = x_charts + i * space_between_days - offset_wrt_simulation_start_hour;
        if (x < x_charts - 10) {
            continue;
        }

        cairo_move_to(device_, x, y_density + CHART_HEIGHT + 16);
        cairo_show_text(device_, buffer.data());

        cairo_move_to(device_, x, y_velocity + CHART_HEIGHT + 16);
        cairo_show_text(device_, buffer.data());
    }

    // Y
    dbl::internal::Value min{100000, 100000}, max{-100000, -100000};
    chart_mutex.lock();
    for (const auto& v : chart_.data) {
        min.rho = std::min(min.rho, v.rho);
        max.rho = std::max(max.rho, v.rho);

        min.velocity = std::min(min.velocity, v.velocity);
        max.velocity = std::max(max.velocity, v.velocity);
    }
    chart_mutex.unlock();

    ShowText(std::to_string(static_cast<int>(std::floor(min.rho))), x_charts + CHART_WIDTH + 6, y_density + CHART_HEIGHT);
    ShowText(std::to_string(static_cast<int>(std::ceil(max.rho))), x_charts + CHART_WIDTH + 6, y_density + 10);
    ShowText(std::to_string(static_cast<int>(std::floor(min.velocity))), x_charts + CHART_WIDTH + 6, y_velocity + CHART_HEIGHT);
    ShowText(std::to_string(static_cast<int>(std::ceil(max.velocity))), x_charts + CHART_WIDTH + 6, y_velocity + 10);

}

void Renderer::DrawSphericalObject(const coordinates::SphericalCoordinate &coordinate, bool skip_segments, const std::array<double, 3>& rgb, double rad, bool is_earth) {
    double longitude_start = settings_.longitude_start;

    // maybe we really don't need to use earth.radial because it's always in
    auto cartesian_center = conversions::SphericalToCartesian(coordinates::SphericalCoordinate{
        coordinate.radial, coordinate.colatitude, coordinate.longitude - M_PI
    });

    auto cartesian0 = conversions::SphericalToCartesian(coordinates::SphericalCoordinate{
        0.0,
        coordinate.colatitude,
        longitude_start});
    cartesian0.x += cartesian_center.x;
    cartesian0.y += -cartesian_center.y;

    if (is_earth) {
        cartesian0.y = 0;
    }

    auto
        center_x  = MapToCircle(cartesian0.x,                       -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS),
        plot_y    = MapToCircle(cartesian0.y,                       -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS),
        segment_y = MapToCircle(cartesian0.y - cartesian_center.z,  -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS);

    std::vector<std::pair<double, double>> centers = {
        {center_x + DENSITY_PLOT_START_X,          plot_y + DENSITY_PLOT_START_Y},
        {center_x + DENSITY_SEGMENT_PLOT_START_X,  segment_y + DENSITY_SEGMENT_PLOT_START_Y},
        {center_x + VELOCITY_PLOT_START_X,         plot_y + VELOCITY_PLOT_START_Y},
        {center_x + VELOCITY_SEGMENT_PLOT_START_X, segment_y + VELOCITY_SEGMENT_PLOT_START_Y}
    };

    for (int i = 0; i < centers.size(); i++) {
        const auto& center = centers[i];
        if (skip_segments && (i % 2) == 1)
            continue;
        cairo_move_to(device_, center.first, center.second);
        cairo_set_source_rgb(device_, 0, 0, 0);
        cairo_arc(device_, center.first, center.second, rad, 0, 2 * M_PI);
        cairo_stroke_preserve(device_);
        cairo_set_source_rgb(device_, rgb[0], rgb[1], rgb[2]);
        cairo_fill(device_);
    }
}

void Renderer::DrawEarthEcliptic(const coordinates::SphericalCoordinate& earth_coordinate) {
    int earth_center_x = MapToCircle(1, -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS);

    auto solar_system_center = conversions::SphericalToCartesian(coordinates::SphericalCoordinate{
        0.0,  M_PI / 2, settings_.longitude_start});
    int
        solar_center_x = MapToCircle(solar_system_center.x, -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS),
        solar_center_y = MapToCircle(solar_system_center.y, -settings_.radius_end, settings_.radius_end, 0, 2 * RADIUS);

    auto rad = earth_center_x - solar_center_x;

    std::vector<SphericalObjectsCenters> centers = {
        {solar_center_x + DENSITY_PLOT_START_X,  solar_center_y + DENSITY_PLOT_START_Y, 0, 2 * M_PI},
        {solar_center_x + DENSITY_SEGMENT_PLOT_START_X, solar_center_y + DENSITY_SEGMENT_PLOT_START_Y, -M_PI / 3, M_PI / 3},
        {solar_center_x + VELOCITY_PLOT_START_X, solar_center_y + VELOCITY_PLOT_START_Y, 0, 2 * M_PI},
        {solar_center_x + VELOCITY_SEGMENT_PLOT_START_X, solar_center_y + VELOCITY_SEGMENT_PLOT_START_Y, -M_PI / 3, M_PI / 3},
    };

    auto old_line_width = cairo_get_line_width(device_);
    cairo_set_line_width(device_, EARTH_ECLIPTIC_LINE_WIDTH);
    for (const auto& center : centers) {
        // cairo_move_to(device_, center.x, center.y);
        cairo_set_source_rgb(device_, 0.05, 0.05, 0.05);
        cairo_arc(device_, center.x, center.y, rad, center.angle1, center.angle2);
        cairo_stroke_preserve(device_);
        cairo_new_path(device_);
    }

    cairo_set_line_width(device_, old_line_width);
}

void Renderer::Render(const std::string& images_path) {
    cairo_select_font_face(device_, settings_.font.c_str(), CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);

    // Background
    cairo_set_operator(device_, CAIRO_OPERATOR_SOURCE);
    cairo_set_source_rgb(device_, BACKGROUND_COLOR[0] / 255., BACKGROUND_COLOR[1] / 255., BACKGROUND_COLOR[2] / 255.);
    cairo_paint(device_);

    // Enable max hinting
    auto cfo = cairo_font_options_create();
    cairo_font_options_set_hint_style(cfo, CAIRO_HINT_STYLE_FULL);
    //cairo_font_options_set_antialias(cfo, CAIRO_ANTIALIAS_NONE);
    cairo_set_font_options(device_, cfo);
    
    // Date
    cairo_set_font_size(device_, 18);
    cairo_set_source_rgb(device_, 1.0, 1.0, 1.0);
    ShowText(date_.ToString(), settings_.image_width / 2 - 70, 28);

    // Colorbars
    cairo_set_font_size(device_, 14);

    if(lang == "ru"){
        ShowText("Нормированная плотность частиц (Nr²/см³)", 42, DENSITY_PLOT_START_Y + RADIUS + COLORBAR_HEIGHT / 2 + 70, -90. / 180 * M_PI);
        ShowText("Скорость частиц (км/с)", 42, VELOCITY_PLOT_START_Y + RADIUS + COLORBAR_HEIGHT / 2 + 17, -90. / 180 * M_PI);
    } else {
        ShowText("Plasma density (Nr²/cm³)", 42, DENSITY_PLOT_START_Y + RADIUS + COLORBAR_HEIGHT / 2 + 10, -90. / 180 * M_PI);
        ShowText("Radial velocity (km/s)", 42, VELOCITY_PLOT_START_Y + RADIUS + COLORBAR_HEIGHT / 2 + 13, -90. / 180 * M_PI);
    }

    int
      y_density = DENSITY_PLOT_START_Y,
      y_velocity = VELOCITY_PLOT_START_Y,
      y_density_stereo_a = y_density + 155,
      y_velocity_stereo_a = y_velocity + 155;

    cairo_rectangle(device_, COLORBAR_X, DENSITY_COLORBAR_Y, COLORBAR_WIDTH, COLORBAR_HEIGHT);
    cairo_rectangle(device_, COLORBAR_X, VELOCITY_COLORBAR_Y, COLORBAR_WIDTH, COLORBAR_HEIGHT);

    cairo_set_font_size(device_, 12);
    ShowText(std::to_string(int(MIN_RHO)), COLORBAR_X + COLORBAR_WIDTH + 10, DENSITY_COLORBAR_Y + COLORBAR_HEIGHT);
    ShowText(std::to_string(int(MIDDLE_RHO)),
             COLORBAR_X + COLORBAR_WIDTH + 10,
             DENSITY_COLORBAR_Y + COLORBAR_HEIGHT * (1 - MIDDLE_RHO_HEIGHT) + 5);
    ShowText(std::to_string(int(MAX_RHO)), COLORBAR_X + COLORBAR_WIDTH + 10, DENSITY_COLORBAR_Y + 7);
    
    ShowText(std::to_string(int(MIN_VELOCITY)), COLORBAR_X + COLORBAR_WIDTH + 10, VELOCITY_COLORBAR_Y + COLORBAR_HEIGHT);
    ShowText(std::to_string(int(MIDDLE_VELOCITY)),
             COLORBAR_X + COLORBAR_WIDTH + 10,
             VELOCITY_COLORBAR_Y + COLORBAR_HEIGHT * (1 - MIDDLE_VELOCITY_HEIGHT) + 5);
    ShowText(std::to_string(int(MAX_VELOCITY)), COLORBAR_X + COLORBAR_WIDTH + 10, VELOCITY_COLORBAR_Y + 7);

    // Tics
    cairo_set_source_rgb(device_, .8, .8, .8);
    cairo_set_line_width(device_, 1.0);

    cairo_rectangle(device_, COLORBAR_X, DENSITY_COLORBAR_Y, COLORBAR_WIDTH + 5, 1);
    cairo_rectangle(device_, COLORBAR_X, DENSITY_COLORBAR_Y + COLORBAR_HEIGHT * (1 - MIDDLE_RHO_HEIGHT), COLORBAR_WIDTH + 5, 1);
    cairo_rectangle(device_, COLORBAR_X, DENSITY_COLORBAR_Y + COLORBAR_HEIGHT, COLORBAR_WIDTH + 5, 1);

    cairo_rectangle(device_, COLORBAR_X, VELOCITY_COLORBAR_Y, COLORBAR_WIDTH + 5, 1);
    cairo_rectangle(device_, COLORBAR_X, VELOCITY_COLORBAR_Y + COLORBAR_HEIGHT * (1 - MIDDLE_VELOCITY_HEIGHT), COLORBAR_WIDTH + 5, 1);
    cairo_rectangle(device_, COLORBAR_X, VELOCITY_COLORBAR_Y + COLORBAR_HEIGHT, COLORBAR_WIDTH + 5, 1);

    cairo_stroke(device_);


    // Plots
    int x_plots = settings_.image_width - 280;

    cairo_set_source_rgb(device_, .8, .8, .8);
    cairo_set_line_width(device_, 1.0);
    cairo_rectangle(device_, x_plots + 0.5, y_density + 0.5, CHART_WIDTH, CHART_HEIGHT);
    cairo_rectangle(device_, x_plots + 0.5, y_velocity + 0.5, CHART_WIDTH, CHART_HEIGHT);
    cairo_rectangle(device_, x_plots + 0.5, y_density_stereo_a + 0.5, CHART_WIDTH, CHART_HEIGHT);
    cairo_rectangle(device_, x_plots + 0.5, y_velocity_stereo_a + 0.5, CHART_WIDTH, CHART_HEIGHT);
    cairo_stroke(device_);

    cairo_set_source_rgb(device_, 1.0, 1.0, 1.0);
    cairo_set_font_size(device_, 14);

    if(lang == "ru"){
        ShowText("Плотность частиц вблизи Земли", x_plots + 16, y_density - 10);
        ShowText("Скорость частиц вблизи Земли", x_plots + 20, y_velocity - 10);
        ShowText("Плотность частиц вблизи STEREO-A", x_plots + 2, y_density_stereo_a - 10);
        ShowText("Скорость частиц вблизи STEREO-A", x_plots + 6, y_velocity_stereo_a - 10);
    } else {
        ShowText("Plasma density near Earth", x_plots + 35, y_density - 10);
        ShowText("Radial velocity near Earth", x_plots + 35, y_velocity - 10);
        ShowText("Plasma density near STEREO-A", x_plots + 20, y_density_stereo_a - 10);
        ShowText("Radial velocity near STEREO-A", x_plots + 20, y_velocity_stereo_a - 10);
    }
    

    cairo_new_path(device_);

    DrawChartAxis(x_plots, y_density, y_velocity, image_index_);
    cairo_new_path(device_);

    DrawChartAxis(x_plots, y_density_stereo_a, y_velocity_stereo_a, image_index_);
    cairo_new_path(device_);
    
    DrawCirclesContent();
    DrawSegmentsContent();

    DrawColorbars(COLORBAR_X, DENSITY_COLORBAR_Y, VELOCITY_COLORBAR_Y);
    cairo_new_path(device_);

    DrawChartsContent(chart_, images_path + "chart.txt", x_plots, y_density, y_velocity, std::array<double, 3>{0.0, 1.0, 0.0});
    DrawChartsContent(chart_stereo_a_, images_path + "chart-stereo-a.txt", x_plots, y_density_stereo_a, y_velocity_stereo_a, STEREO_A_COLOR);
    
    DrawEarthEcliptic(earth_coordinate_);

    coordinates::SphericalCoordinate sun_coordinate{0.0, M_PI / 2, 0.0};
    DrawSphericalObject(earth_coordinate_, false, {0.0, 1.0, 0.0}, 5, true);
    DrawSphericalObject(stereo_a_coordinate_, true, STEREO_A_COLOR, 3, false);
    DrawSphericalObject(sun_coordinate, false, {1.0, 1.0, 0.0}, 7, false);

    std::string output_path = images_path + std::to_string(image_index_) + ".png";
    // std::cout << "write to png: " << output_path << std::endl;
    cairo_surface_write_to_png(surface_, output_path.data());
    cairo_destroy(device_);
    cairo_surface_destroy(surface_);
}

void Renderer::ShowText(std::string_view text, double x, double y, double rotate_degree) {
    cairo_move_to(device_, x, y);
    cairo_rotate(device_, rotate_degree);
    cairo_show_text(device_, text.data());
    cairo_rotate(device_, -rotate_degree);
}

} // namespace rendering
