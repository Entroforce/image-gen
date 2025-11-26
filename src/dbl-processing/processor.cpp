#include <cmath>
#include <exception>
#include <fstream>
#include <iostream>
#include <condition_variable>


#include <dbl-processing/processor.h>
#include <math/interpolating.h>
#include <math/orientation.h>
#include <rendering/render.h>
#include <settings/settings.h>
#include <utils/conversions.h>
#include <utils/date.h>
#include <utils/dbl-internal.h>
#include <utils/coordinate_system.h>
#include <utils/barrier.h>


#define LOOP_OVER_ALL(i, j, k)                                                 \
  for (std::size_t k = 0; k < settings_.longitude_dimensions; ++k) {            \
    for (std::size_t j = 0; j < settings_.latitude_dimensions; ++j) {           \
      for (std::size_t i = 0; i < settings_.radius_dimensions; ++i) 

std::mutex DblProcessor::chart_mutex{};

namespace {

void CheckExpectedDblSize(utils::file::InFile& file, const settings::Settings& settings) {
  auto actual_size = file.GetFileSize();
  auto expected_size
      = settings.radius_dimensions * settings.longitude_dimensions * settings.latitude_dimensions * sizeof(double) * 8;

  if (actual_size == expected_size) {
    return;
  }

  std::ostringstream error_str;
  error_str << file.GetPath() << " dbl's actual size (" << actual_size << ") doesn't equal the expected one"
            << "(" << settings.radius_dimensions << " * "
                   << settings.longitude_dimensions << " * "
                   << settings.latitude_dimensions << " * "
                   << "sizeof(double) * 8 = "
                   << expected_size << ")"
            << std::endl;
  
  std::cout << error_str.str();
  throw std::runtime_error(error_str.str());
}

}

DblProcessor::DblProcessor(dbl::internal::Chart& chart,
                           dbl::internal::Chart& chart_stereo_a,
                           const utils::ephemeris::Ephemeris& earth_ephemeris,
                           const utils::ephemeris::Ephemeris& stereo_a_ephemeris,
                           VectorView<DblFile> files, const std::string& images_path,
                           dbl::internal::Matrix matrix, utils::Date date,
                           std::vector<std::size_t> days, Barrier &sync_point,
                           int simulation_start_hour, std::string lang)
  : settings_(settings::Settings::GetSettings())
  , chart_(chart)
  , chart_stereo_a_(chart_stereo_a)
  , images_path_(images_path)
  , files_(std::move(files))
  , matrix_(std::move(matrix))
  , date_(date)
  , days_(std::move(days))
  , sync_point_(sync_point)
  , simulation_start_hour_(simulation_start_hour)
  , earth_ephemeris(earth_ephemeris)
  , stereo_a_ephemeris(stereo_a_ephemeris)
  , lang(lang) {}

void DblProcessor::Process() {
  ReadChart();
  sync_point_.arrive_and_wait();

  std::size_t file_index = files_.first();
  for (const auto &file : files_) {
    std::cout << "reading " << file.full_path << std::endl;
    ReadFileToMatrix(file.full_path);

    double alpha;
    auto earth = utils::cordinate_system::EquatorialCartesianEarthToSolarSpherical(earth_ephemeris.get(date_), alpha);
    auto stereo_a = utils::cordinate_system::EquatorialCartesianStereoAEarthToSolarSpherical(stereo_a_ephemeris.get(date_), alpha);
    auto circles = interpolating::InterpolateCircles(matrix_, earth);
    auto segments = interpolating::InterpolateSegments(matrix_, earth);

    if ((file_index % settings_.render_every) == 0) {
      rendering::Renderer renderer{
        std::move(circles), std::move(segments), chart_, chart_stereo_a_, earth, stereo_a,
        date_, days_, file.number - settings_.dbls_start, simulation_start_hour_, lang};
      renderer.Render(images_path_);
    }

    date_.AddMinutes(settings_.minutes_increment);
    ++file_index;
  }
}

void DblProcessor::ReadChart() {
  dbl::internal::Value min{100000, 100000};
  dbl::internal::Value max{-100000, -100000};

  double alpha;
  auto earth_spherical = utils::cordinate_system::EquatorialCartesianEarthToSolarSpherical(earth_ephemeris.get(date_), alpha);
  auto stereo_a_spherical = utils::cordinate_system::EquatorialCartesianStereoAEarthToSolarSpherical(stereo_a_ephemeris.get(date_), alpha);

  auto current_date = date_;
  for (std::size_t file_index = files_.first(); file_index < files_.last(); ++file_index) {
    std::cout << "chart for " << files_[file_index].full_path << ", date " << current_date.ToString() << "..." << std::endl;
    utils::file::InFile file{files_[file_index].full_path};

    auto [min_rho, max_rho] = ReadRho(file);
    auto [min_velocity, max_velocity] = ReadVelocity(file);

    std::vector<coordinates::SphericalCoordinate> twopoints;
    twopoints.push_back(earth_spherical);
    twopoints.push_back(stereo_a_spherical);

    auto interpolated = interpolating::TrilinearInterpolation(twopoints, matrix_, settings_);

    chart_.data[file_index] = interpolated[0];
    chart_stereo_a_.data[file_index] = interpolated[1];

    current_date.AddMinutes(settings_.minutes_increment);;
    earth_spherical = utils::cordinate_system::EquatorialCartesianEarthToSolarSpherical(earth_ephemeris.get(current_date), alpha);
    stereo_a_spherical = utils::cordinate_system::EquatorialCartesianStereoAEarthToSolarSpherical(stereo_a_ephemeris.get(current_date), alpha);

    printf("EARTH: r=%lf, colat=%lf, long=%lf\n", earth_spherical.radial, earth_spherical.colatitude, earth_spherical.longitude);
    printf("STE-A: r=%lf, colat=%lf, long=%lf\n", stereo_a_spherical.radial, stereo_a_spherical.colatitude, stereo_a_spherical.longitude);
  }
 
  std::lock_guard lg{chart_mutex};
  chart_.min.rho = std::min(min.rho, chart_.min.rho);
  chart_.min.velocity = std::min(min.velocity, chart_.min.velocity);
  chart_.max.rho = std::max(max.rho, chart_.max.rho);
  chart_.max.velocity = std::max(max.velocity, chart_.max.velocity);

  chart_stereo_a_.min.rho = std::min(min.rho, chart_stereo_a_.min.rho);
  chart_stereo_a_.min.velocity = std::min(min.velocity, chart_stereo_a_.min.velocity);
  chart_stereo_a_.max.rho = std::max(max.rho, chart_stereo_a_.max.rho);
  chart_stereo_a_.max.velocity = std::max(max.velocity, chart_stereo_a_.max.velocity);
  
}

void DblProcessor::ReadFileToMatrix(const std::string &path) {
  utils::file::InFile file{path};

  // check that the config settings match the actual data
  CheckExpectedDblSize(file, settings_);

  ReadRho(file);
  ReadVelocity(file);
}

DblProcessor::MinMax DblProcessor::ReadRho(utils::file::InFile &file) {
  double min{100000}, max{-100000};
  LOOP_OVER_ALL(i, j, k) {
    file.Read(reinterpret_cast<char *>(&matrix_[k][j][i].value.rho),
              sizeof(matrix_[k][j][i].value.rho));
    auto cartesian = conversions::SphericalToCartesian(
        orientation::GetSphericalCellCenter(i, j, k));
    matrix_[k][j][i].value.rho = matrix_[k][j][i].value.rho *
        (std::pow(cartesian.x, 2) + std::pow(cartesian.y, 2) +
         std::pow(cartesian.z, 2));

    min = std::min(min, matrix_[k][j][i].value.rho);
    max = std::max(max, matrix_[k][j][i].value.rho);
  }}}

  return {min, max};
}

DblProcessor::MinMax DblProcessor::ReadVelocity(utils::file::InFile &file) {
  double min{100000}, max{-100000};
  // VX1
  LOOP_OVER_ALL(i, j, k) {
    file.Read(reinterpret_cast<char *>(&matrix_[k][j][i].value.velocity),
              sizeof(matrix_[k][j][i].value.velocity));
    matrix_[k][j][i].value.velocity =
        std::pow(matrix_[k][j][i].value.velocity, 2);
  }}}

  double helper_velocity = 0;

  // VX2
  LOOP_OVER_ALL(i, j, k) {
    file.Read(reinterpret_cast<char *>(&helper_velocity),
              sizeof(helper_velocity));
    matrix_[k][j][i].value.velocity += std::pow(helper_velocity, 2);
  }}}

  // VX3
  LOOP_OVER_ALL(i, j, k) {
    file.Read(reinterpret_cast<char *>(&helper_velocity),
              sizeof(helper_velocity));
    matrix_[k][j][i].value.velocity += std::pow(helper_velocity, 2);
    matrix_[k][j][i].value.velocity =
        std::sqrt(matrix_[k][j][i].value.velocity) * 149597870.7L / 86400.0L;
    
    min = std::min(min, matrix_[k][j][i].value.velocity);
    max = std::max(max, matrix_[k][j][i].value.velocity);
  }}}

  return {min, max};
}

void ThreadProcessFiles(
    dbl::internal::Chart& chart,
    dbl::internal::Chart& chart_stereo_a,
    const utils::ephemeris::Ephemeris& earth_ephemeris,
    const utils::ephemeris::Ephemeris& stereo_a_ephemeris,
    VectorView<DblFile> files, const std::string& images_path,
    utils::Date date, std::vector<std::size_t> days, std::size_t thread_id, Barrier &sync_point,
    int simulation_start_hour, std::string lang) {
  const auto &settings = settings::Settings::GetSettings();
  auto matrix = dbl::internal::BuildEmptyMatrix(settings.radius_dimensions,
                                                settings.latitude_dimensions,
                                                settings.longitude_dimensions);
  DblProcessor processor{chart, chart_stereo_a,
                         earth_ephemeris, stereo_a_ephemeris,
                         std::move(files), images_path,
                         matrix, date, std::move(days), sync_point, simulation_start_hour, lang};
  processor.Process();
}
