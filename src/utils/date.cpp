#include <utils/date.h>

#include <iomanip>
#include <iostream>
#include <tuple>

namespace utils {

Date Date::FromString(const std::string &date_str, const std::string &time_str) {
  DECLARE_DATE_PARAMETERS();
  std::istringstream date_stream(date_str);
  std::istringstream time_stream(time_str);

  date_stream >> year;
  date_stream.ignore(1);

  int month;
  date_stream >> month;
  month_index = month - 1;

  date_stream.ignore(1);
  date_stream >> day;

  time_stream >> hour;
  time_stream.ignore(1);
  time_stream >> minute;
  time_stream.ignore(1);
  time_stream >> second;

  return Date{year, month_index, day, hour, minute, second};
}

Date::Date(int year, int month_index, int day, int hour, int minute, double second)
    : year(year), month_index(month_index), day(day), hour(hour), minute(minute),
      second(second) {}

Date::Date() : year(0), month_index(0), day(0), hour(0), minute(0), second(0) {}

std::string Date::ToString() const {
  std::ostringstream date_string;
  date_string << year << "-" << std::setw(2) << std::setfill('0') << month_index + 1
              << "-" << std::setw(2) << std::setfill('0') << day << "T"
              << std::setw(2) << std::setfill('0') << hour << ":"
              << std::setw(2) << std::setfill('0') << minute << ":"
              << std::setw(2) << std::setfill('0') << second;
  return date_string.str();
}

int Date::GetMonthDays(int month_index) const {
  // if February and leap 
  if (month_index == 1 && (year % 4 == 0 && year % 100 != 0 || year % 400 == 0)) {
    return 29;
  }
  return month_days[month_index];
}

void Date::AddMinutes(const int shift_minutes) {
  double day_minutes = hour * 60 + minute + shift_minutes;
  
  // shift day, month, year
  int shift_days = day_minutes / (24 * 60);
  int current_month_days = GetMonthDays(month_index);

  if (day + shift_days > current_month_days) {
    day = day + shift_days - current_month_days;
    if (month_index == 11) {
      month_index = 0;
      ++year;
    } else {
      ++month_index;
    }
  } else {
    day = day + shift_days;
  }

  // shift hour
  if (minute + shift_minutes >= 60) {
    int shift_hours = (minute + shift_minutes) / 60;
    hour = (hour + shift_hours) % 24;
  }

  minute = (minute + shift_minutes) % 60;
}

bool Date::operator==(const Date& other) const noexcept {
  return std::tie(year, month_index, day, hour, minute, second) ==
         std::tie(other.year, other.month_index, other.day, other.hour, other.minute, other.second);
}

// Code borrowed from teh internetz
int gregorian_calendar_to_jd(int y, int m, int d)
{
    y+=8000;
	if(m<3) { y--; m+=12; }
	return (y*365) +(y/4) -(y/100) +(y/400) -1200820
        +(m*153+3)/5-92
        +d-1;
}

} // namespace utils
