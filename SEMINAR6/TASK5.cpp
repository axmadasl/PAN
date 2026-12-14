// =============================================================
// Семинар 6. Задача 5. Система валидации данных
//
//   Класс DataValidator проверяет, что измеренные параметры
//   лежат в допустимых диапазонах [min; max]. Диапазоны задаются
//   правилами addValidationRule("поле", min, max).
//
//   Каждая проверка (координаты, скорость, ускорение) даёт
//   результат «OK» или «ОШИБКА» с пояснением. Итоговая оценка —
//   доля успешных проверок в процентах.
//
//   Отчёт: validation_report.txt
// =============================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <clocale>

struct ValidationRule
{
    std::string field;
    double min;
    double max;
};

struct CheckResult
{
    std::string category;  // "Координаты", "Скорость", ...
    bool valid;
    std::string message;
};

class DataValidator
{
private:
    std::vector<ValidationRule> rules;
    std::vector<CheckResult> results;
    std::string reportFile;

    // Поиск правила по имени поля; nullptr — правила нет
    const ValidationRule* findRule(const std::string& field) const
    {
        for (const ValidationRule& r : rules)
        {
            if (r.field == field)
                return &r;
        }
        return nullptr;
    }

    std::string formatNumber(double value) const
    {
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(1) << value;
        return ss.str();
    }

    // Проверка одного значения. Пустая строка — значение в норме,
    // иначе — текст ошибки, например "высота 10000.0 превышает максимум 5000.0"
    std::string checkValue(const std::string& field, const std::string& label, double value) const
    {
        const ValidationRule* rule = findRule(field);
        if (rule == nullptr)
            return ""; // правила нет — ограничений нет

        if (value > rule->max)
            return label + " " + formatNumber(value) + " превышает максимум " + formatNumber(rule->max);
        if (value < rule->min)
            return label + " " + formatNumber(value) + " ниже минимума " + formatNumber(rule->min);
        return "";
    }

    bool addResult(const std::string& category, const std::string& errors, const std::string& okText)
    {
        CheckResult r;
        r.category = category;
        r.valid = errors.empty();
        r.message = r.valid ? "OK - " + okText : "ОШИБКА - " + errors;
        results.push_back(r);
        return r.valid;
    }

public:
    DataValidator(const std::string& reportFile = "validation_report.txt")
    {
        this->reportFile = reportFile;
    }

    // Добавить правило или обновить существующее
    void addValidationRule(const std::string& field, double min, double max)
    {
        for (ValidationRule& r : rules)
        {
            if (r.field == field)
            {
                r.min = min;
                r.max = max;
                return;
            }
        }
        rules.push_back({ field, min, max });
    }

    bool validateCoordinates(double x, double y, double z)
    {
        // Ошибки по всем трём координатам собираем в одну строку
        std::string errors;
        std::string ex = checkValue("x", "координата x", x);
        std::string ey = checkValue("y", "координата y", y);
        std::string ez = checkValue("z", "высота", z);

        for (const std::string& e : { ex, ey, ez })
        {
            if (e.empty())
                continue;
            if (!errors.empty())
                errors += "; ";
            errors += e;
        }

        return addResult("Координаты", errors,
            "(" + formatNumber(x) + ", " + formatNumber(y) + ", " + formatNumber(z) + ")");
    }

    bool validateSpeed(double speed)
    {
        return addResult("Скорость", checkValue("speed", "скорость", speed), formatNumber(speed));
    }

    bool validateAcceleration(double acceleration)
    {
        return addResult("Ускорение", checkValue("acceleration", "ускорение", acceleration), formatNumber(acceleration));
    }

    // Доля успешных проверок, %
    double getValidationScore()
    {
        if (results.empty())
            return 0.0;

        int validCount = 0;
        for (const CheckResult& r : results)
        {
            if (r.valid)
                validCount++;
        }
        return 100.0 * validCount / results.size();
    }

    void generateValidationReport()
    {
        // Отчёт собираем в строку, затем пишем и в файл, и на экран
        std::ostringstream report;
        report << "Отчет валидации:\n";
        for (const CheckResult& r : results)
            report << r.category << ": " << r.message << "\n";
        report << "Общий результат: " << std::fixed << std::setprecision(0)
               << getValidationScore() << "% данных валидны\n";

        std::ofstream fout(reportFile);
        if (!fout.is_open())
        {
            std::cerr << "Ошибка: не удалось открыть " << reportFile << "\n";
        }
        else
        {
            fout << report.str();
            fout.close();
        }

        std::cout << report.str();
    }
};

int main()
{
    setlocale(LC_ALL, "Russian");

    DataValidator validator("validation_report.txt");

    // Допустимые диапазоны
    validator.addValidationRule("x", -10000.0, 10000.0);         // м
    validator.addValidationRule("y", -10000.0, 10000.0);         // м
    validator.addValidationRule("z", 0.0, 5000.0);               // м, высота
    validator.addValidationRule("speed", 0.0, 300.0);            // м/с
    validator.addValidationRule("acceleration", -20.0, 20.0);    // м/с^2

    // Проверяемые данные
    validator.validateCoordinates(5000.5, 3000.2, 10000.0);  // z > 5000
    validator.validateSpeed(350.0);                          // > 300
    validator.validateAcceleration(25.0);                    // > 20

    validator.generateValidationReport();
    std::cout << "\nОтчёт сохранён в validation_report.txt\n";

    return 0;
}
