#include <utils/file.h>

#include <iostream>
#include <cstring>

namespace utils::file {

InFile::InFile(const std::string &path)
    : file_(std::ifstream{path, std::ios::binary})
    , path(path) {
  if (file_.fail()) {
    file_.close();
    throw FileOpenFailed("couldn't open file " + path + ": " + std::strerror(errno));
  }
}

InFile::InFile(InFile &&file) : file_(std::move(file.file_)) {}

InFile &InFile::operator=(InFile &&file) {
  file_ = std::move(file.file_);
  return *this;
}

InFile::~InFile() { file_.close(); }

void InFile::Read(char *dest, std::size_t count) { file_.read(dest, count); }

size_t InFile::GetFileSize() {
  auto old_position = file_.tellg();
  file_.seekg(0, std::ios_base::end);
  size_t length = file_.tellg();
  file_.seekg(old_position, std::ios_base::beg);
  return length;
}

const std::string& InFile::GetPath() const {
  return path;
}

} // namespace utils::file
