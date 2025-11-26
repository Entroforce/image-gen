#pragma once

#include <array>
#include <sstream>

#define DECLARE_DATE_PARAMETERS() int year, month_index, day, hour, minute; double second;

namespace utils {

struct Date {
  DECLARE_DATE_PARAMETERS();
  static constexpr std::array<int, 12> month_days = {31, 28, 31, 30, 31, 30,
                                                     31, 31, 30, 31, 30, 31};

  static Date FromString(const std::string &date_str, const std::string &time_str);
  Date(int year, int month_index, int day, int hour, int minute, double second);
  Date();

  std::string ToString() const;
  void AddMinutes(const int shift_minutes);

  bool operator==(const Date& other) const noexcept;

private:
  int GetMonthDays(int month_index) const;
};

int gregorian_calendar_to_jd(int y, int m, int d);

} // namespace utils
