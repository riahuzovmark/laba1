#include <cassert>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

struct LaundryMode {
    std::string name;
    int water{ 0 };
};

const std::size_t MAX_RECORDS{ 30 };
const std::size_t MAX_NAME_BYTES{ 60 };
const int MIN_WATER{ 1 };
const int MAX_WATER{ 25 };
const std::string DATA_FILE{ "variant19_laundry.txt" };

// прибирає один кінцевий \r (для файлів Windows CRLF)
std::string stripTrailingCR(const std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        return line.substr(0, line.size() - 1);
    }
    return line;
}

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
    if (trimmedName.empty() || trimmedName.size() > MAX_NAME_BYTES) {
        return false;
    }
    if (trimmedName.find('\r') != std::string::npos ||
        trimmedName.find('\n') != std::string::npos) {
        return false;
    }
    return true;
}

bool isValidWater(int liters) {
    return liters >= MIN_WATER && liters <= MAX_WATER;
}

bool isValidRecord(const LaundryMode& mode) {
    return isValidName(mode.name) && isValidWater(mode.water);
}

// зчитує рівно одне ціле число з рядка (відхиляє текст, дроби і переповнення)
bool parseInteger(const std::string& line, int& outValue) {
    std::istringstream iss(line);
    int value{ 0 };
    if (!(iss >> value)) {
        return false;
    }
    char extra{ '\0' };
    if (iss >> extra) {
        return false;
    }
    outValue = value;
    return true;
}

void printMenu() {
    std::cout << "\n0 - Exit (without saving)\n"
        << "1 - Add mode\n"
        << "2 - View catalog\n"
        << "3 - Search by name\n"
        << "4 - Edit mode\n"
        << "5 - Load from file\n"
        << "6 - Save to file\n"
        << "Enter your choice: ";
}

void printCatalog(const std::vector<LaundryMode>& modes) {
    if (modes.empty()) {
        std::cout << "Catalog is empty.\n";
        return;
    }
    for (std::size_t i{ 0 }; i < modes.size(); ++i) {
        std::cout << i + 1 << ". " << modes[i].name
            << " - water: " << modes[i].water << " L\n";
    }
}

// повертає false тільки якщо стався EOF (треба завершити програму)
bool addModeInteractive(std::vector<LaundryMode>& modes) {
    if (modes.size() >= MAX_RECORDS) {
        std::cout << "Catalog limit (30) reached. Cannot add more.\n";
        return true;
    }

    std::cout << "Enter mode name (1..60 UTF-8 bytes): ";
    std::string rawName;
    if (!std::getline(std::cin, rawName)) {
        return false;
    }
    const std::string cleanName{ trimSpaces(stripTrailingCR(rawName)) };
    if (!isValidName(cleanName)) {
        std::cout << "Invalid name. Operation cancelled.\n";
        return true;
    }

    std::cout << "Enter water amount (1..25 L): ";
    std::string waterLine;
    if (!std::getline(std::cin, waterLine)) {
        return false;
    }
    int liters{ 0 };
    if (!parseInteger(stripTrailingCR(waterLine), liters) || !isValidWater(liters)) {
        std::cout << "Invalid water value (expected integer 1..25). Operation cancelled.\n";
        return true;
    }

    LaundryMode candidate{ cleanName, liters };
    modes.push_back(candidate);
    std::cout << "Mode added.\n";
    return true;
}

bool searchModesInteractive(const std::vector<LaundryMode>& modes) {
    std::cout << "Enter search query: ";
    std::string rawQuery;
    if (!std::getline(std::cin, rawQuery)) {
        return false;
    }
    const std::string query{ trimSpaces(stripTrailingCR(rawQuery)) };
    if (query.empty()) {
        std::cout << "Search query cannot be empty.\n";
        return true;
    }

    bool found{ false };
    for (std::size_t i{ 0 }; i < modes.size(); ++i) {
        if (modes[i].name.find(query) != std::string::npos) {
            std::cout << i + 1 << ". " << modes[i].name
                << " - water: " << modes[i].water << " L\n";
            found = true;
        }
    }
    if (!found) {
        std::cout << "No matches found.\n";
    }
    return true;
}

bool editModeInteractive(std::vector<LaundryMode>& modes) {
    if (modes.empty()) {
        std::cout << "Catalog is empty. Nothing to edit.\n";
        return true;
    }

    std::cout << "Enter mode number to edit (1.." << modes.size() << "): ";
    std::string numLine;
    if (!std::getline(std::cin, numLine)) {
        return false;
    }
    int number{ 0 };
    if (!parseInteger(stripTrailingCR(numLine), number) ||
        number < 1 || static_cast<std::size_t>(number) > modes.size()) {
        std::cout << "Invalid mode number. Nothing changed.\n";
        return true;
    }

    std::cout << "Enter new mode name (1..60 UTF-8 bytes): ";
    std::string rawName;
    if (!std::getline(std::cin, rawName)) {
        return false;
    }
    const std::string cleanName{ trimSpaces(stripTrailingCR(rawName)) };
    if (!isValidName(cleanName)) {
        std::cout << "Invalid name. Nothing changed.\n";
        return true;
    }

    std::cout << "Enter new water amount (1..25 L): ";
    std::string waterLine;
    if (!std::getline(std::cin, waterLine)) {
        return false;
    }
    int liters{ 0 };
    if (!parseInteger(stripTrailingCR(waterLine), liters) || !isValidWater(liters)) {
        std::cout << "Invalid water value (expected integer 1..25). Nothing changed.\n";
        return true;
    }

    LaundryMode candidate{ cleanName, liters };
    modes[static_cast<std::size_t>(number - 1)] = candidate;
    std::cout << "Mode " << number << " updated successfully.\n";
    return true;
}

bool loadModesFromFile(const std::string& filename, std::vector<LaundryMode>& modes) {
    std::ifstream in(filename);
    if (!in.is_open()) {
        std::cout << "Error: cannot open file \"" << filename << "\" for reading.\n";
        return false;
    }

    std::string countLine;
    if (!std::getline(in, countLine)) {
        std::cout << "Error: file is empty or unreadable.\n";
        return false;
    }

    int count{ 0 };
    if (!parseInteger(stripTrailingCR(countLine), count) ||
        count < 0 || static_cast<std::size_t>(count) > MAX_RECORDS) {
        std::cout << "Error: invalid record count in file.\n";
        return false;
    }

    std::vector<LaundryMode> temp;
    for (int i{ 0 }; i < count; ++i) {
        std::string rawName;
        std::string waterLine;
        if (!std::getline(in, rawName) || !std::getline(in, waterLine)) {
            std::cout << "Error: incomplete record in file.\n";
            return false;
        }

        const std::string cleanName{ trimSpaces(stripTrailingCR(rawName)) };
        int liters{ 0 };
        if (!isValidName(cleanName) ||
            !parseInteger(stripTrailingCR(waterLine), liters) ||
            !isValidWater(liters)) {
            std::cout << "Error: invalid record data in file.\n";
            return false;
        }

        temp.push_back(LaundryMode{ cleanName, liters });
    }

    // після записів дозволені лише порожні рядки
    std::string extraLine;
    while (std::getline(in, extraLine)) {
        if (!trimSpaces(stripTrailingCR(extraLine)).empty()) {
            std::cout << "Error: unexpected extra data at end of file.\n";
            return false;
        }
    }

    if (in.bad()) {
        std::cout << "Error: stream read failure.\n";
        return false;
    }

    modes = temp;
    std::cout << "Loaded " << modes.size() << " mode(s) from \"" << filename << "\".\n";
    return true;
}

bool saveModesToFile(const std::string& filename, const std::vector<LaundryMode>& modes) {
    if (modes.size() > MAX_RECORDS) {
        std::cout << "Error: too many records to save.\n";
        return false;
    }
    for (std::size_t i{ 0 }; i < modes.size(); ++i) {
        if (!isValidRecord(modes[i])) {
            std::cout << "Error: invalid record in memory. Save cancelled.\n";
            return false;
        }
    }

    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cout << "Error: cannot open file \"" << filename << "\" for writing.\n";
        return false;
    }

    out << modes.size() << '\n';
    for (std::size_t i{ 0 }; i < modes.size(); ++i) {
        out << modes[i].name << '\n';
        out << modes[i].water << '\n';
    }

    out.close();
    if (!out) {
        std::cout << "Error: failed while writing file. Please check the file.\n";
        return false;
    }

    std::cout << "Saved " << modes.size() << " mode(s) to \"" << filename << "\".\n";
    return true;
}

void runSelfChecks() {
    assert(trimSpaces("  Quick wash  ") == "Quick wash");
    assert(trimSpaces("   ") == "");
    assert(isValidName("Quick wash"));
    assert(!isValidName(""));
    assert(!isValidName("Bad\nName"));
    assert(!isValidName("Bad\rName"));

    int parsed{ 0 };
    assert(parseInteger(" 12 ", parsed) && parsed == 12);
    assert(!parseInteger("12abc", parsed));
    assert(!parseInteger("7.5", parsed));
    assert(!parseInteger("99999999999999999999", parsed));
}

int main() {
    runSelfChecks();

    std::vector<LaundryMode> modes;

    while (true) {
        printMenu();
        std::string cmdLine;
        if (!std::getline(std::cin, cmdLine)) {
            std::cout << "\nEOF reached. Exiting without saving.\n";
            break;
        }

        int choice{ -1 };
        if (!parseInteger(stripTrailingCR(cmdLine), choice) || choice < 0 || choice > 6) {
            std::cout << "Invalid command. Enter one number from 0 to 6.\n";
            continue;
        }

        if (choice == 0) {
            std::cout << "Exiting without saving.\n";
            break;
        }
        else if (choice == 1) {
            if (!addModeInteractive(modes)) {
                std::cout << "\nEOF reached. Exiting without saving.\n";
                break;
            }
        }
        else if (choice == 2) {
            printCatalog(modes);
        }
        else if (choice == 3) {
            if (!searchModesInteractive(modes)) {
                std::cout << "\nEOF reached. Exiting without saving.\n";
                break;
            }
        }
        else if (choice == 4) {
            if (!editModeInteractive(modes)) {
                std::cout << "\nEOF reached. Exiting without saving.\n";
                break;
            }
        }
        else if (choice == 5) {
            loadModesFromFile(DATA_FILE, modes);
        }
        else if (choice == 6) {
            saveModesToFile(DATA_FILE, modes);
        }
    }

    return 0;
}