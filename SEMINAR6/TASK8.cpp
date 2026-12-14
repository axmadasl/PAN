#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <iomanip>
#include <clocale>

class FuelAnalyzer
{
private:
    std::vector<double> time_data;
    std::vector<double> fuel_data;
    std::vector<double> rpm_data;
    std::vector<int> anomalies;

    double getMedian()
    {
        std::vector<double> sorted = fuel_data;
        std::sort(sorted.begin(), sorted.end());
        int n = sorted.size();
        if (n % 2 == 1)
            return sorted[n / 2];
        return (sorted[n / 2 - 1] + sorted[n / 2]) / 2;
    }

public:
    bool loadData(const std::string& filename)
    {
        std::ifstream fin(filename);
        if (!fin.is_open())
        {
            std::cout << "Ошибка открытия файла " << filename << "\n";
            return false;
        }

        std::string line;
        std::getline(fin, line);
        while (std::getline(fin, line))
        {
            for (int i = 0; i < line.size(); i++)
            {
                if (line[i] == ',')
                    line[i] = ' ';
            }

            std::stringstream ss(line);
            double t, fuel, rpm;
            if (ss >> t >> fuel >> rpm)
            {
                time_data.push_back(t);
                fuel_data.push_back(fuel);
                rpm_data.push_back(rpm);
            }
        }
        fin.close();
        return true;
    }

    void detectAnomalies()
    {
        auto isAnomaly = [avg = getMedian(), threshold = 1.5](double consumption) {
            return consumption > avg * threshold;
        };

        anomalies.clear();
        for (int i = 0; i < fuel_data.size(); i++)
        {
            if (isAnomaly(fuel_data[i]))
            {
                anomalies.push_back(i);
                std::cout << "Аномалия: time=" << time_data[i] << ", расход=" << fuel_data[i]
                          << ", обороты=" << rpm_data[i] << "\n";
            }
        }
    }

    double calculateAverageConsumption()
    {
        double sum = 0;
        for (int i = 0; i < fuel_data.size(); i++)
            sum += fuel_data[i];
        return sum / fuel_data.size();
    }

    void generateReport(const std::string& filename)
    {
        std::ofstream fout(filename);
        fout << std::fixed << std::setprecision(1);
        fout << "Количество замеров: " << fuel_data.size() << "\n";
        fout << "Средний расход: " << calculateAverageConsumption() << "\n";
        fout << "Медиана расхода: " << getMedian() << "\n";
        fout << "Порог аномалии: " << getMedian() * 1.5 << "\n";
        fout << "Найдено аномалий: " << anomalies.size() << "\n";
        for (int i = 0; i < anomalies.size(); i++)
        {
            int k = anomalies[i];
            fout << "time=" << time_data[k] << ", fuel_consumption=" << fuel_data[k]
                 << ", engine_rpm=" << rpm_data[k] << "\n";
        }
        fout.close();
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    FuelAnalyzer analyzer;
    if (!analyzer.loadData("fuel_data.csv"))
        return 1;

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Средний расход: " << analyzer.calculateAverageConsumption() << "\n";
    analyzer.detectAnomalies();

    analyzer.generateReport("fuel_report.txt");
    std::cout << "Отчет записан в fuel_report.txt\n";

    return 0;
}
