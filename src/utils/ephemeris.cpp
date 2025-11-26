#include <utils/ephemeris.h>

#include <iostream>
#include <cmath>
#include <exception>

#include <utils/date.h>

namespace utils::ephemeris {

namespace {

coordinates::CartesianCoordinate get_coordinate_by_jd(const std::vector<EphemerisRow>& rows, double jd) {
    if (jd < rows[0].jd || jd > rows.back().jd)
        throw std::runtime_error("Date out of bounds");

    // interpolation probably not needed
    int rowidx = round((jd - rows[0].jd) / (rows[1].jd - rows[0].jd));

    if (rowidx < 0 || rowidx > rows.size())
        throw std::runtime_error("Index out of bounds (internal error?)");

    return rows[rowidx].coordinate;
}

}

coordinates::CartesianCoordinate Ephemeris::get(const utils::Date& date) const {
    int jd = utils::gregorian_calendar_to_jd(date.year, date.month_index + 1, date.day);
    double jdd = jd + (date.hour / 24.) + (date.minute / 24. / 60.) + (date.second / 86400) - 0.5;
    return get_coordinate_by_jd(rows, jdd);
}

Ephemeris Ephemeris::ReadStereoAFromFile(const std::string& path) {
    Ephemeris stereo_a;

    std::cout << "Reading Stereo A orbit from " << path << "..." << std::endl;
    
    std::ifstream file{path};
    EphemerisRow row;
    std::string skip;

    while (!file.eof())
    {
        file >> row.jd >> skip >> skip >> row.coordinate.x >> row.coordinate.y >> row.coordinate.z;
        stereo_a.rows.push_back(row);
    }

    return stereo_a;
}

Ephemeris Ephemeris::ReadEarthFromFile(const std::string& path) {
    Ephemeris earth_ephemeris;
    
    std::cout << "Reading Earth orbit from " << path << "..." << std::endl;

    std::ifstream file{path};
    EphemerisRow row;

    while (!file.eof())
    {
        int year, month, day, hour, minute; float second;
        coordinates::CartesianCoordinate coordinate;

        file >> year >> month >> day >> hour >> minute >> second
                >> row.coordinate.x >> row.coordinate.y >> row.coordinate.z;

        int jd = utils::gregorian_calendar_to_jd(year, month, day);
        double jdd = jd + (hour / 24.) + (minute / 24. / 60.) + (second / 86400) - 0.5;
        row.jd = jdd;

        earth_ephemeris.rows.push_back(row);
    }

    return earth_ephemeris;
}

}