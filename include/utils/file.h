#pragma once

#include <fstream>
#include <string>

namespace utils::file {

class FileOpenFailed : public std::runtime_error {
  using std::runtime_error::runtime_error;
};

class InFile {
public:
  InFile(const std::string &path);

  InFile(const InFile &) = delete;
  InFile(InFile &&file);

  InFile &operator=(const InFile &) = delete;
  InFile &operator=(InFile &&);

  ~InFile();

  void Read(char *dest, std::size_t count);

  size_t GetFileSize();
  const std::string& GetPath() const;

private:
  std::ifstream file_;
  std::string path;
};

} // namespace utils::file
