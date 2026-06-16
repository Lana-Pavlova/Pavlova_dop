

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <map>
#include <chrono>

using namespace std;

// Структура для хранения данных одного теста
struct TestCase {
    vector<pair<int, int>> wallet;
    int amount;
    string strategy;
};

// Структура для хранения результата
struct Result {
    vector<pair<int, int>> dispense;
};

// Функция для удаления всех пробелов из строки
string removeAllSpaces(const string& str) {
    string result;
    for (char c : str) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') {
            result += c;
        }
    }
    return result;
}

// Функция для парсинга JSON
vector<TestCase> parseInput(const string& filename) {
    vector<TestCase> tests;
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Ошибка: Не удалось открыть файл " << filename << endl;
        return tests;
    }

    string json, line;
    while (getline(file, line)) {
        json += line;
    }
    file.close();

    // Убираем все пробелы и переносы строк
    string clean = removeAllSpaces(json);

    // Ищем все тесты
    size_t pos = 0;
    while (pos < clean.length()) {
        size_t objStart = clean.find('{', pos);
        if (objStart == string::npos) break;

        size_t objEnd = clean.find('}', objStart);
        if (objEnd == string::npos) break;

        string obj = clean.substr(objStart, objEnd - objStart + 1);
        pos = objEnd + 1;

        TestCase test;

        // Ищем wallet
        size_t walletPos = obj.find("\"wallet\":[");
        if (walletPos != string::npos) {
            size_t arrStart = walletPos + 10;
            // Ищем закрывающую скобку массива wallet
            int bracketCount = 0;
            size_t arrEnd = arrStart;
            for (size_t i = arrStart; i < obj.length(); i++) {
                if (obj[i] == '[') bracketCount++;
                if (obj[i] == ']') {
                    if (bracketCount == 0) {
                        arrEnd = i;
                        break;
                    }
                    bracketCount--;
                }
            }

            if (arrEnd > arrStart) {
                string walletStr = obj.substr(arrStart, arrEnd - arrStart);

                // Ищем все пары [номинал,количество]
                size_t p = 0;
                while (p < walletStr.length()) {
                    size_t pairStart = walletStr.find('[', p);
                    if (pairStart == string::npos) break;

                    size_t pairEnd = pairStart;
                    bracketCount = 0;
                    for (size_t i = pairStart; i < walletStr.length(); i++) {
                        if (walletStr[i] == '[') bracketCount++;
                        if (walletStr[i] == ']') {
                            if (bracketCount == 1) {
                                pairEnd = i;
                                break;
                            }
                            bracketCount--;
                        }
                    }

                    if (pairEnd <= pairStart) break;

                    string pairStr = walletStr.substr(pairStart + 1, pairEnd - pairStart - 1);

                    size_t comma = pairStr.find(',');
                    if (comma != string::npos) {
                        try {
                            string denomStr = removeAllSpaces(pairStr.substr(0, comma));
                            string countStr = removeAllSpaces(pairStr.substr(comma + 1));

                            if (!denomStr.empty() && !countStr.empty()) {
                                int denom = stoi(denomStr);
                                int count = stoi(countStr);
                                test.wallet.push_back({ denom, count });
                            }
                        }
                        catch (const exception& e) {
                            // Пропускаем ошибочные пары
                        }
                    }
                    p = pairEnd + 1;
                }
            }
        }

        // Ищем amount
        size_t amountPos = obj.find("\"amount\":");
        if (amountPos != string::npos) {
            size_t numStart = amountPos + 9;
            size_t numEnd = obj.find(',', numStart);
            if (numEnd == string::npos) numEnd = obj.find('}', numStart);
            try {
                string amountStr = removeAllSpaces(obj.substr(numStart, numEnd - numStart));
                test.amount = stoi(amountStr);
            }
            catch (const exception& e) {
                // Пропускаем ошибочные значения
            }
        }

        // Ищем strategy
        size_t strategyPos = obj.find("\"strategy\":\"");
        if (strategyPos != string::npos) {
            size_t strStart = strategyPos + 12;
            size_t strEnd = obj.find('"', strStart);
            if (strEnd != string::npos) {
                test.strategy = obj.substr(strStart, strEnd - strStart);
            }
        }

        tests.push_back(test);
    }

    return tests;
}

// Функция для записи результата в JSON
void writeOutput(const string& filename, const vector<Result>& results) {
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "Ошибка: Не удалось создать файл " << filename << endl;
        return;
    }

    file << "[\n";
    for (size_t i = 0; i < results.size(); i++) {
        file << "{\n  \"dispense\": [";

        for (size_t j = 0; j < results[i].dispense.size(); j++) {
            file << "[" << results[i].dispense[j].first
                << ", " << results[i].dispense[j].second << "]";
            if (j < results[i].dispense.size() - 1) file << ", ";
        }

        file << "]\n";
        if (i < results.size() - 1) file << "},\n";
        else file << "}\n";
    }
    file << "]\n";
    file.close();
}

// Функция поиска решения с учетом стратегии
bool findSolution(vector<pair<int, int>>& wallet, int amount,
    vector<pair<int, int>>& result, int index, const string& strategy) {

    if (amount == 0) {
        return true;
    }

    if (amount < 0 || index >= wallet.size()) {
        return false;
    }

    int denom = wallet[index].first;
    int maxCount = wallet[index].second;

    // Для MAX: начинаем с максимального количества (от большего к меньшему)
    // Для MIN: начинаем с минимального количества (от меньшего к большему)
    if (strategy == "MAX") {
        for (int c = maxCount; c >= 0; c--) {
            int newAmount = amount - c * denom;
            if (newAmount < 0) continue;

            if (c > 0) {
                result.push_back({ denom, c });
            }

            if (findSolution(wallet, newAmount, result, index + 1, strategy)) {
                return true;
            }

            if (c > 0) {
                result.pop_back();
            }
        }
    }
    else {
        // MIN: сначала пробуем брать максимальное количество мелких купюр
        for (int c = 0; c <= maxCount; c++) {
            int newAmount = amount - c * denom;
            if (newAmount < 0) continue;

            if (c > 0) {
                result.push_back({ denom, c });
            }

            if (findSolution(wallet, newAmount, result, index + 1, strategy)) {
                return true;
            }

            if (c > 0) {
                result.pop_back();
            }
        }
    }

    return false;
}

// Основная функция решения одного теста
Result solveTestCase(const TestCase& test, int testNumber) {
    Result result;

    // Сортируем кошелек в зависимости от стратегии
    vector<pair<int, int>> wallet = test.wallet;
    if (test.strategy == "MAX") {
        sort(wallet.begin(), wallet.end(),
            [](auto& a, auto& b) { return a.first > b.first; });
    }
    else {
        sort(wallet.begin(), wallet.end(),
            [](auto& a, auto& b) { return a.first < b.first; });
    }

    vector<pair<int, int>> solution;
    if (findSolution(wallet, test.amount, solution, 0, test.strategy)) {
        result.dispense = solution;
    }

    return result;
}

int main() {
    setlocale(LC_ALL, "Russian");

#ifdef _WIN32
    system("chcp 65001 > nul");
#endif

    // Читаем входные данные
    vector<TestCase> tests = parseInput("input.json");

    // Решаем каждый тест
    vector<Result> results;
    for (size_t i = 0; i < tests.size(); i++) {
        results.push_back(solveTestCase(tests[i], i + 1));
    }

    // Записываем результат
    writeOutput("output.json", results);

    return 0;
}