#include "PhoneBook.h"
#include <charconv>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

// Каждое поле хранится на отдельной строке, поэтому пробелы внутри не теряются.
static std::string readLine(std::ifstream& input) {
    std::string line;
    if (!std::getline(input, line))
        throw std::runtime_error("Файл оборван или не удалось прочитать строку.");
    // Позволяет читать файл Windows на macOS и наоборот.
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

static std::uint64_t readNumber(std::ifstream& input) {
    std::string line = readLine(input);
    std::uint64_t number = 0;
    auto result = std::from_chars(line.data(), line.data() + line.size(), number);
    if (result.ec != std::errc{} || result.ptr != line.data() + line.size())
        throw std::runtime_error("В файле ожидалось целое неотрицательное число.");
    return number;
}

PhoneBook::ContactStore PhoneBook::load() {
    if (!std::filesystem::exists(path_)) return {};
    std::ifstream input(path_);
    if (!input) throw std::runtime_error("Не удалось открыть файл контактов.");

    if (readLine(input) != "PHONEBOOK 1")
        throw std::runtime_error("Неизвестный формат файла контактов.");
    ContactStore store;
    store.nextId = readNumber(input);
    std::uint64_t count = readNumber(input);

    for (std::uint64_t i = 0; i < count; i++) {
        Contact contact;
        contact.id = readNumber(input);
        contact.firstName = readLine(input);
        contact.lastName = readLine(input);
        contact.patronymic = readLine(input);
        contact.address = readLine(input);
        contact.birthDate = readLine(input);
        contact.email = readLine(input);
        std::uint64_t phoneCount = readNumber(input);
        for (std::uint64_t j = 0; j < phoneCount; j++) {
            std::uint64_t type = readNumber(input);
            if (type < 1 || type > 3)
                throw std::runtime_error("В файле указан неизвестный тип телефона.");
            PhoneNumber phone;
            phone.type = static_cast<PhoneType>(type - 1);
            phone.number = readLine(input);
            contact.phones.push_back(phone);
        }
        store.contacts.push_back(contact);
    }
    // Лишние строки могут означать неверное количество записей в начале файла.
    std::string extra;
    if (std::getline(input, extra))
        throw std::runtime_error("В конце файла есть лишние строки.");
    if (!input.eof()) throw std::runtime_error("Ошибка чтения файла.");
    return store;
}

void PhoneBook::save(const ContactStore& store) {
    if (!path_.parent_path().empty())
        std::filesystem::create_directories(path_.parent_path());
    std::filesystem::path temporary = path_;
    temporary += ".tmp";
    try {
        std::ofstream output(temporary);
        if (!output) throw std::runtime_error("Не удалось создать файл для сохранения.");

        output << "PHONEBOOK 1\n";
        output << store.nextId << '\n';
        output << store.contacts.size() << '\n';
        for (const Contact& contact : store.contacts) {
            output << contact.id << '\n';
            output << contact.firstName << '\n';
            output << contact.lastName << '\n';
            output << contact.patronymic << '\n';
            output << contact.address << '\n';
            output << contact.birthDate << '\n';
            output << contact.email << '\n';
            output << contact.phones.size() << '\n';
            for (const PhoneNumber& phone : contact.phones) {
                output << static_cast<int>(phone.type) + 1 << '\n';
                output << phone.number << '\n';
            }
        }
        output.close();
        if (!output) throw std::runtime_error("Не удалось записать все данные.");

        // Заменяем основной файл только после успешной записи временного.
#ifdef _WIN32
        if (!MoveFileExW(temporary.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            throw std::runtime_error("Не удалось заменить файл контактов.");
#else
        std::filesystem::rename(temporary, path_);
#endif
    } catch (...) {
        std::error_code ignored;
        std::filesystem::remove(temporary, ignored);
        throw;
    }
}
