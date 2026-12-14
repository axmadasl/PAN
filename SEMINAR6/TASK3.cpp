#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

struct TelemetryData
{
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger
{
private:
    std::string prefix;
    int fileNumber;
    int recordsInFile;
    int maxRecords;
    std::ofstream fout;

    std::string getFileName(int number)
    {
        if (number < 10)
            return prefix + "_00" + std::to_string(number) + ".bin";
        if (number < 100)
            return prefix + "_0" + std::to_string(number) + ".bin";
        return prefix + "_" + std::to_string(number) + ".bin";
    }

public:
    TelemetryLogger(const std::string& prefix, int maxRecords)
    {
        this->prefix = prefix;
        this->maxRecords = maxRecords;
        fileNumber = 1;
        recordsInFile = 0;
        fout.open(getFileName(fileNumber), std::ios::binary);
    }

    ~TelemetryLogger()
    {
        fout.close();
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel)
    {
        rotateFileIfNeeded();
        if (!fout.is_open())
            return false;

        TelemetryData data;
        data.time = time;
        data.altitude = altitude;
        data.speed = speed;
        data.heading = heading;
        data.fuel = fuel;

        fout.write((char*)&data, sizeof(TelemetryData));
        fout.flush();
        recordsInFile++;
        return true;
    }

    void rotateFileIfNeeded()
    {
        if (recordsInFile >= maxRecords)
        {
            fout.close();
            fileNumber++;
            recordsInFile = 0;
            fout.open(getFileName(fileNumber), std::ios::binary);
            std::cout << "Новый файл: " << getFileName(fileNumber) << "\n";
        }
    }

    std::vector<TelemetryData> readLogFile(const std::string& filename)
    {
        std::vector<TelemetryData> records;
        std::ifstream fin(filename, std::ios::binary);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return records;
        }

        TelemetryData data;
        while (fin.read((char*)&data, sizeof(TelemetryData)))
            records.push_back(data);

        fin.close();
        return records;
    }

    void printLogSummary()
    {
        int total = 0;
        double maxAltitude = 0;
        double maxSpeed = 0;
        double startFuel = 0;
        double endFuel = 0;

        for (int n = 1; n <= fileNumber; n++)
        {
            std::vector<TelemetryData> records = readLogFile(getFileName(n));
            for (int i = 0; i < records.size(); i++)
            {
                if (total == 0)
                    startFuel = records[i].fuel;
                endFuel = records[i].fuel;
                if (records[i].altitude > maxAltitude)
                    maxAltitude = records[i].altitude;
                if (records[i].speed > maxSpeed)
                    maxSpeed = records[i].speed;
                total++;
            }
        }

        std::cout << std::fixed << std::setprecision(1);
        std::cout << "Файлов: " << fileNumber << "\n";
        std::cout << "Записей: " << total << "\n";
        std::cout << "Максимальная высота: " << maxAltitude << " м\n";
        std::cout << "Максимальная скорость: " << maxSpeed << " м/с\n";
        std::cout << "Израсходовано топлива: " << startFuel - endFuel << "\n";
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    TelemetryLogger logger("telemetry", 100);
    logger.logData(0.0, 100.0, 25.0, 45.0, 80.0);
    logger.logData(1.0, 105.0, 27.0, 46.0, 79.5);
    logger.logData(2.0, 110.0, 29.0, 47.0, 79.0);

    std::vector<TelemetryData> records = logger.readLogFile("telemetry_001.bin");
    std::cout << "Прочитано из telemetry_001.bin:\n";
    std::cout << std::fixed << std::setprecision(1);
    for (int i = 0; i < records.size(); i++)
    {
        std::cout << "Time: " << records[i].time << ", Altitude: " << records[i].altitude
                  << ", Speed: " << records[i].speed << ", Heading: " << records[i].heading
                  << ", Fuel: " << records[i].fuel << "\n";
    }

    std::cout << "\n";
    logger.printLogSummary();

    return 0;
}
