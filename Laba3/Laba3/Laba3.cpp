#include <cassert>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

const int MAX_INIT_COUNT{ 20 };
const std::size_t MAX_COLLECTION_SIZE{ 30 };
const std::size_t MAX_NAME_BYTES{ 60 };
const int MIN_WATER{ 1 };
const int MAX_WATER{ 25 };
const int FILTER_LIMIT{ 12 };

// прибирає звичайні пробіли з початку і кінця рядка
std::string trimSpaces(const std::string& text) {
    const std::size_t first{ text.find_first_not_of(' ') };
    if (first == std::string::npos) {
        return "";
    }
    const std::size_t last{ text.find_last_not_of(' ') };
    return text.substr(first, last - first + 1);
}

bool isValidName(const std::string& trimmedName) {
    return !trimmedName.empty() && trimmedName.size() <= MAX_NAME_BYTES;
}

bool isValidWater(int liters) {
    return liters >= MIN_WATER && liters <= MAX_WATER;
}

// додає запис тільки після перевірки ліміту і обох полів
bool addMode(
    std::vector<std::string>& names,
    std::vector<int>& water,
    const std::string& rawName,
    int liters) {
    assert(names.size() == water.size());

    if (names.size() >= MAX_COLLECTION_SIZE) {
        return false;
    }

    const std::string cleanName{ trimSpaces(rawName) };
    if (!isValidName(cleanName) || !isValidWater(liters)) {
        return false;
    }

    names.push_back(cleanName);
    water.push_back(liters);
    assert(names.size() == water.size());
    return true;
}

// зчитує один запис і додає його у вектори
bool readMode(int number, std::vector<std::string>& names, std::vector<int>& water) {
    assert(names.size() == water.size());

    if (names.size() >= MAX_COLLECTION_SIZE) {
        std::cerr << "Collection limit (30) reached.\n";
        return false;
    }

    std::cout << "Mode " << number << ":\n";

    std::string cleanName;
    while (true) {
        std::cout << "  Name (1..60 UTF-8 bytes): ";
        std::string rawName;
        if (!std::getline(std::cin, rawName)) {
            std::cerr << "Input interrupted (EOF).\n";
            return false;
        }

        cleanName = trimSpaces(rawName);
        if (isValidName(cleanName)) {
            break;
        }
        std::cerr << "  Invalid name. Must be 1..60 bytes after trimming spaces.\n";
    }

    int liters{ 0 };
    while (true) {
        std::cout << "  Water (1..25 L): ";
        if (!(std::cin >> liters)) {
            if (std::cin.eof()) {
                std::cerr << "Input interrupted (EOF).\n";
            }
            else {
                std::cerr << "Format error: integer expected.\n";
            }
            return false;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (isValidWater(liters)) {
            break;
        }
        std::cerr << "  Out of range. Enter a value from 1 to 25.\n";
    }

    return addMode(names, water, cleanName, liters);
}

void printModes(const std::vector<std::string>& names, const std::vector<int>& water) {
    assert(names.size() == water.size());

    if (names.empty()) {
        std::cout << "Collection is empty.\n";
        return;
    }

    for (std::size_t i{ 0 }; i < names.size(); ++i) {
        std::cout << i + 1 << ". " << names[i] << " (" << water[i] << " L)\n";
    }
}

void searchModes(
    const std::vector<std::string>& names,
    const std::vector<int>& water,
    const std::string& query) {
    assert(names.size() == water.size());

    bool found{ false };
    for (std::size_t i{ 0 }; i < names.size(); ++i) {
        if (names[i].find(query) != std::string::npos) {
            std::cout << "  Found: " << names[i] << " (" << water[i] << " L)\n";
            found = true;
        }
    }

    if (!found) {
        std::cout << "  No matches.\n";
    }
}

void filterModes(const std::vector<std::string>& names, const std::vector<int>& water) {
    assert(names.size() == water.size());

    bool found{ false };
    for (std::size_t i{ 0 }; i < names.size(); ++i) {
        if (water[i] <= FILTER_LIMIT) {
            std::cout << "  Match: " << names[i] << " (" << water[i] << " L)\n";
            found = true;
        }
    }

    if (!found) {
        std::cout << "  No modes with water <= " << FILTER_LIMIT << " L.\n";
    }
}

void printStatistics(const std::vector<std::string>& names, const std::vector<int>& water) {
    assert(names.size() == water.size());

    if (water.empty()) {
        std::cout << "Count: 0\n";
        std::cout << "Sum: 0 L\n";
        std::cout << "Average, min, max: no data\n";
        return;
    }

    int sum{ 0 };
    std::size_t minIndex{ 0 };
    std::size_t maxIndex{ 0 };

    for (std::size_t i{ 0 }; i < water.size(); ++i) {
        sum += water[i];
        if (water[i] < water[minIndex]) {
            minIndex = i;
        }
        if (water[i] > water[maxIndex]) {
            maxIndex = i;
        }
    }

    const double average{ static_cast<double>(sum) / water.size() };
    std::cout << "Count: " << water.size() << '\n';
    std::cout << "Sum: " << sum << " L\n";
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Average: " << average << " L\n";
    std::cout << "Min: " << water[minIndex] << " L (" << names[minIndex] << ")\n";
    std::cout << "Max: " << water[maxIndex] << " L (" << names[maxIndex] << ")\n";
}

// сортування вибором за зростанням літрів
void sortModes(std::vector<std::string>& names, std::vector<int>& water) {
    assert(names.size() == water.size());

    for (std::size_t i{ 0 }; i + 1 < water.size(); ++i) {
        std::size_t minIndex{ i };
        for (std::size_t j{ i + 1 }; j < water.size(); ++j) {
            if (water[j] < water[minIndex]) {
                minIndex = j;
            }
        }
        if (minIndex != i) {
            std::swap(water[i], water[minIndex]);
            std::swap(names[i], names[minIndex]);
        }
    }
}

// перевірка допоміжних функцій і ліміту 30 записів
void runSelfChecks() {
    assert(trimSpaces("  Cotton  ") == "Cotton");
    assert(trimSpaces("   ") == "");
    assert(isValidName("Cotton"));
    assert(!isValidName(""));
    assert(isValidWater(1));
    assert(isValidWater(25));
    assert(!isValidWater(0));
    assert(!isValidWater(26));

    std::vector<std::string> testNames;
    std::vector<int> testWater;
    for (int i{ 0 }; i < 30; ++i) {
        assert(addMode(testNames, testWater, "Mode", 10));
    }
    assert(testNames.size() == 30);
    assert(!addMode(testNames, testWater, "Extra", 10));
    assert(testNames.size() == 30);
}

int main() {
    runSelfChecks();

    int n{ 0 };
    while (true) {
        std::cout << "Enter number of modes N (0..20): ";
        if (!(std::cin >> n)) {
            if (std::cin.eof()) {
                std::cerr << "Input interrupted (EOF).\n";
            }
            else {
                std::cerr << "Format error: integer expected.\n";
            }
            return 1;
        }
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

        if (n >= 0 && n <= MAX_INIT_COUNT) {
            break;
        }
        std::cerr << "N must be between 0 and 20.\n";
    }

    std::vector<std::string> names;
    std::vector<int> water;

    for (int i{ 1 }; i <= n; ++i) {
        if (!readMode(i, names, water)) {
            return 1;
        }
    }

    std::cout << "\nCatalog:\n";
    printModes(names, water);

    std::string query;
    while (true) {
        std::cout << "\nEnter search query: ";
        std::string rawQuery;
        if (!std::getline(std::cin, rawQuery)) {
            std::cerr << "Input interrupted (EOF).\n";
            return 1;
        }
        query = trimSpaces(rawQuery);
        if (!query.empty()) {
            break;
        }
        std::cerr << "Search query cannot be empty.\n";
    }

    std::cout << "Search results for \"" << query << "\":\n";
    searchModes(names, water, query);

    std::cout << "\nFilter (water <= 12 L):\n";
    filterModes(names, water);

    std::cout << "\nStatistics:\n";
    printStatistics(names, water);

    sortModes(names, water);
    std::cout << "\nSorted by water (ascending):\n";
    printModes(names, water);

    return 0;
}