#pragma once

#include <string>
#include <vector>
#include <atomic>
#include <mutex>

#include <dbl-processing/dbl-file.h>
#include <settings/settings.h>
#include <utils/date.h>
#include <utils/dbl-internal.h>
#include <utils/file.h>
#include <utils/vector_view.hpp>
#include <utils/barrier.h>
#include <utils/coordinate_system.h>
#include <utils/ephemeris.h>


class DblProcessor {
public:
  using MinMax = std::pair<double, double>;

  DblProcessor(dbl::internal::Chart& chart,
               dbl::internal::Chart& chart_stereo_a,
               const utils::ephemeris::Ephemeris& earth_ephemeris,
               const utils::ephemeris::Ephemeris& stereo_a_ephemeris,
               VectorView<DblFile> files,
               const std::string& images_path, dbl::internal::Matrix data,
               utils::Date date, std::vector<std::size_t> days, Barrier &sync_point,
               int simulation_start_hour, std::string lang);

  void Process();

private:
  void ReadChart();
  void ReadFileToMatrix(const std::string &path);
  MinMax ReadRho(utils::file::InFile &file);
  MinMax ReadVelocity(utils::file::InFile &file);

  const settings::Settings& settings_;
  dbl::internal::Chart& chart_;
  dbl::internal::Chart& chart_stereo_a_;
  std::string images_path_;
  VectorView<DblFile> files_;
  dbl::internal::Matrix matrix_;
  utils::Date date_;
  std::vector<std::size_t> days_;
  Barrier &sync_point_;
  const int simulation_start_hour_;
  std::string lang;

  static std::mutex chart_mutex;
  
  const utils::ephemeris::Ephemeris& earth_ephemeris;
  const utils::ephemeris::Ephemeris& stereo_a_ephemeris;
};

void ThreadProcessFiles(
    dbl::internal::Chart& chart,
    dbl::internal::Chart& chart_stereo_a,
    const utils::ephemeris::Ephemeris& earth_ephemeris,
    const utils::ephemeris::Ephemeris& stereo_a_ephemeris,
    VectorView<DblFile> files, const std::string& images_path,
    utils::Date date, std::vector<std::size_t> days, std::size_t thread_id, Barrier &sync_point,
    int simulation_start_hour, std::string lang);
