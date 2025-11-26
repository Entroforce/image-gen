plot = open("data/plot.txt", "r")
sun_positions = open("data/sun_positions.txt", "w")

month_days = [31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31]

# skip useless lines
for _ in range(12):
    plot.readline()

while True:
    position = [s for s in plot.readline().strip().split(" ") if len(s)]
    if len(position) == 0: break

    year, month, day, hour, minute, seconds, x, y, z = position
    
    if minute == "59" and seconds == "60.":
        minute, seconds = "0", "0."
        hour = str((int(hour) + 1) % 24)
        if hour == "0":
            day = str(int(day) + 1)
            if int(day) > month_days[int(month) - 1]:
                month = str((int(month) + 1) % 12 + 1)
                if month == "1":
                    year = str(int(year) + 1)

    # print(13 + _, year, month, day, hour, minute, seconds, x, y, z)
    sun_positions.write(" ".join([year, month, day, hour, minute, seconds, x, y, z]))
    sun_positions.write("\n")
