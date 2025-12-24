# Solar wind animation tool

## Authors


- Samvel Arutyunyan
- Alexander Kodukov
- Dmitry Pavlov
- Maksim Subbotin

## Build

```
mkdir -p build && cd build && cmake .. && make
```

## Run

```
/path/to/image-gen [settings] [input dir] [output dir] [date] [time] [language]
```

where

- `[settings]` is the path to `settings.ini` or similar file
- `[input dir]` is the path to directory with PLUTO .dbl files (see [here](https://github.com/Entroforce/pluto-solarwind) about how to obtain them)
- `[output dir]` is the path to the directory where PNG files will be stored
- `[date]` is the date of the first frame (YYYY-MM-DD)
- `[time]` is the time of the first frame (HH:MM:SS)
- `[language]` (optional) specifies the language used in the generated charts and can be set to *ru* (Russian) or *en* (English), defaulting to Russian.


## Copyright

Copyright (C) 2025 Samvel Arutyunyan, Alexander Kodukov, Dmitry Pavlov, Maksim Subbotin

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.
