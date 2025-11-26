cmake_minimum_required(VERSION 3.1)

project(image-gen)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pthread -O3 -Werror")

find_package(Freetype REQUIRED)

include_directories(include)
include_directories(third-party)

file(GLOB SOURCES main.cpp
                  src/dbl-processing/processor.cpp
                  src/dbl-processing/reading.cpp
                  src/math/interpolating.cpp
                  src/rendering/render.cpp
                  src/settings/settings.cpp
                  src/utils/dbl-internal.cpp
                  src/utils/coordinate_system.cpp
                  src/utils/date.cpp
                  src/utils/file.cpp
                  src/utils/logger.h
                  src/utils/ephemeris.cpp
                  
                  third-party/ini-reader/ini-reader.cpp
                  third-party/ini-reader/ini.cpp)
file(GLOB HEADERS include/dbl-processing/dbl-file.h
                  include/dbl-processing/processor.h
                  include/dbl-processing/reading.h
                  include/math/interpolating.h
                  include/rendering/render.h
                  include/settings/settings.h
                  include/utils/dbl-internal.h
                  include/utils/coordinate_system.h
                  include/utils/conversions.h
                  include/utils/coordinates.h
                  include/utils/date.h
                  include/utils/file.h
                  include/utils/vector_view.hpp
                  include/utils/logger.h
                  include/utils/ephemeris.h
                  
                  third-party/ini-reader/ini-reader.h
                  third-party/ini-reader/ini.h)

add_executable(image-gen ${SOURCES} ${HEADERS})
target_link_libraries(image-gen PUBLIC cairo)
