#include <algorithm>
#include <filesystem>
#include <vector>

#include <dbl-processing/dbl-file.h>
#include <settings/settings.h>

std::vector<DblFile> GetTimeSortedDblFilenames(const std::string &path) {
  std::vector<DblFile> filenames;
  auto settings_ = settings::Settings::GetSettings();
  for (const auto &file : std::filesystem::directory_iterator{path}) {
    auto filename = file.path().filename().native();

    if (filename.rfind("data.", 0) != 0) {
      continue;
    }

    auto file_number_str =
        std::string{filename.data() + 5, filename.data() + 9};
    auto file_number = static_cast<std::size_t>(std::stoi(file_number_str));

    if (file_number < settings_.dbls_start || file_number > settings_.dbls_end){
      continue;
    }

    if (filename.rfind("dbl", 10) != 10) {
      continue;
    }

    filenames.push_back(DblFile{file.path().native(), filename, file_number});
  }

  std::sort(filenames.begin(), filenames.end(),
            [](const auto &a, const auto &b) { return a.number < b.number; });

  return filenames;
}
