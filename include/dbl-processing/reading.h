#pragma once

#include <string>
#include <vector>

#include <dbl-processing/dbl-file.h>

std::vector<DblFile> GetTimeSortedDblFilenames(const std::string &path);
