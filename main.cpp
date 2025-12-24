#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#include <condition_variable>

#include <dbl-processing/processor.h>
#include <dbl-processing/reading.h>
#include <settings/settings.h>
#include <utils/dbl-internal.h>
#include <utils/date.h>
#include <utils/barrier.h>
#include <utils/ephemeris.h>

constexpr std::size_t HOURS_BY_DBL = 1;

void RunThreads(const std::vector<DblFile>& dbl_filenames, 
                const utils::ephemeris::Ephemeris& earth_ephemeris,
                const utils::ephemeris::Ephemeris& stereo_a_ephemeris,
                const std::string& images_path,
                std::size_t files_by_thread, const utils::Date& date, std::string lang) {
  std::vector<std::thread> threads;
  const auto &settings = settings::Settings::GetSettings();
  if (settings.cores == 0) return;

  dbl::internal::Chart chart, chart_stereo_a;
  chart.data.resize(dbl_filenames.size());
  chart_stereo_a.data.resize(dbl_filenames.size());

  std::vector<std::size_t> days;
  auto current_date = date;
  for (const auto& _ : dbl_filenames) {
    if (days.empty() || days.back() != current_date.day) days.push_back(current_date.day);
    current_date.AddMinutes(settings.minutes_increment);
  }

  auto on_completion = []() noexcept { return true; };

  Barrier sync_point(settings.cores, on_completion);

  auto thread_date = date;
  for (std::size_t i = 0; i < settings.cores - 1; ++i) {
    std::size_t files_start = i * files_by_thread;
    std::size_t files_end = (i + 1) * files_by_thread;
    std::thread thread{ThreadProcessFiles,
        std::ref(chart),
        std::ref(chart_stereo_a),
        std::cref(earth_ephemeris), std::cref(stereo_a_ephemeris),
        VectorView<DblFile>(dbl_filenames, files_start, files_end),
        std::cref(images_path),
        thread_date,
        days,
        i,
        std::ref(sync_point),
        date.hour, lang};

    threads.push_back(std::move(thread));
    thread_date.AddMinutes(files_by_thread * settings.minutes_increment);
  }

  std::size_t files_start = (settings.cores - 1) * files_by_thread;
  std::size_t files_end = dbl_filenames.size();
  ThreadProcessFiles(chart, chart_stereo_a,
                     std::cref(earth_ephemeris), std::cref(stereo_a_ephemeris),
                     VectorView<DblFile>(dbl_filenames, files_start, files_end),
                     images_path, thread_date, days, settings.cores - 1, sync_point,
                     date.hour, lang);

  for (auto& thread : threads) {
    thread.join();
  }
}

int main(int argc, char *argv[]) {
  auto ini_file_path = argv[1];
  auto dbl_files_path = std::string{argv[2]};
  auto images_path = std::string{argv[3]};
  auto date = utils::Date::FromString(argv[4], argv[5]);
  auto settings = settings::ParseSettings(ini_file_path);

  std::string lang;
  if(argc <= 6) {
    lang = "ru";
  } else {
    lang = std::string{argv[6]};
  }

  std::cout << "current date: " << date.ToString() << std::endl;

  auto dbl_filenames = GetTimeSortedDblFilenames(dbl_files_path);

  std::cout << "Reading Earth orbit from " << settings.earth_path << "..." << std::endl;
  auto earth_ephemeris = utils::ephemeris::Ephemeris::ReadEphFromFile(settings.earth_path);

  std::cout << "Reading Stereo-A orbit from " << settings.stereo_a_path << "..." << std::endl;
  auto stereo_a_ephemeris = utils::ephemeris::Ephemeris::ReadEphFromFile(settings.stereo_a_path);

  auto files_by_thread = dbl_filenames.size() / settings.cores;
  std::cout << "files_by_thread: " << files_by_thread << std::endl;
  RunThreads(dbl_filenames, earth_ephemeris, stereo_a_ephemeris, images_path, files_by_thread, date, lang);

  return 0;
}
