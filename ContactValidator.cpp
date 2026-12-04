#include "ContactValidator.h"
#include <ctime>
#include <regex>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <codecvt>
#include <locale>
#endif

namespace {
std::wstring wide(const std::string& s) {
#ifdef _WIN32
    if (s.empty()) return {};
    auto length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (length == 0) throw std::invalid_argument("Текст должен быть в кодировке UTF-8.");
    std::wstring result(length, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), result.data(), length);
    return result;
#else
    try { return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.from_bytes(s); }
    catch (...) { throw std::invalid_argument("Текст должен быть в кодировке UTF-8."); }
#endif
}
std::string utf8(const std::wstring& text) {
#ifdef _WIN32
    if (text.empty()) return {};
    auto length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (length == 0) throw std::invalid_argument("Некорректный текст Unicode.");
    std::string result(length, '\0');
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), result.data(), length, nullptr, nullptr);
    return result;
#else
    return std::wstring_convert<std::codecvt_utf8<wchar_t>>{}.to_bytes(text);
#endif
}
void checkName(const std::string& s, const std::string& label, bool required) {
    static const std::wregex pattern(L"^[A-Za-zА-Яа-яЁё]([A-Za-zА-Яа-яЁё0-9 -]*[A-Za-zА-Яа-яЁё0-9])?$");
    if (s.empty() && !required) return;
    if (!std::regex_match(wide(s), pattern))
        throw std::invalid_argument(label + ": нужны буквы, цифры, пробелы или дефис; начало — буква, конец — не дефис.");
}
void checkDate(const std::string& s) {
    if (s.empty()) return;
    static const std::regex pattern(R"(^([0-9]{2})\.([0-9]{2})\.([0-9]{4})$)");
    std::smatch parts;
    if (!std::regex_match(s, parts, pattern))
        throw std::invalid_argument("Дата рождения: используйте ДД.ММ.ГГГГ.");
    int day = std::stoi(parts[1]);
    int month = std::stoi(parts[2]);
    int year = std::stoi(parts[3]);
    int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool leapYear = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (leapYear) daysInMonth[1] = 29;
    if (year < 1 || month < 1 || month > 12 || day < 1 || day > daysInMonth[month - 1])
        throw std::invalid_argument("Такой даты рождения не существует.");
    auto now = std::time(nullptr);
    const auto* local = std::localtime(&now);
    if (!local) throw std::runtime_error("Не удалось определить текущую дату.");
    // Сравниваем даты как числа ГГГГММДД.
    int date = year * 10000 + month * 100 + day;
    int today = (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday;
    if (date >= today)
        throw std::invalid_argument("Дата рождения должна существовать и быть раньше сегодняшней даты.");
}
}
std::string ContactValidator::trim(const std::string& s) {
    auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}
std::string ContactValidator::foldCase(const std::string& s) {
    auto text = wide(s);
    for (auto& ch : text) {
        if (ch >= L'A' && ch <= L'Z') ch += L'a' - L'A';
        else if (ch >= L'А' && ch <= L'Я') ch += L'а' - L'А';
        else if (ch == L'Ё') ch = L'ё';
    }
    return utf8(text);
}
std::string ContactValidator::normalizePhone(const std::string& input) {
    auto s = trim(input);
    static const std::regex pattern(R"(^(\+7|8)([0-9]{10}|\([0-9]{3}\)([0-9]{7}|[0-9]{3}-[0-9]{2}-[0-9]{2}))$)");
    if (!std::regex_match(s, pattern))
        throw std::invalid_argument("Телефон: используйте +78121234567, 88121234567 или вариант со скобками и дефисами из задания.");
    std::string digits;
    for (char ch : s) if (ch >= '0' && ch <= '9') digits += ch;
    return "+7" + digits.substr(1);
}
Contact ContactValidator::normalize(Contact c) const {
    c.firstName = trim(c.firstName); c.lastName = trim(c.lastName);
    c.patronymic = trim(c.patronymic); c.address = trim(c.address);
    c.birthDate = trim(c.birthDate); c.email = trim(c.email);
    checkName(c.firstName, "Имя", true); checkName(c.lastName, "Фамилия", true);
    checkName(c.patronymic, "Отчество", false);
    static const std::wregex addressPattern(L"^[^\\x00-\\x1f\\x7f]*$");
    if (!std::regex_match(wide(c.address), addressPattern))
        throw std::invalid_argument("Адрес не должен содержать управляющие символы.");
    checkDate(c.birthDate);
    static const std::regex emailPattern(R"(^([A-Za-z0-9]+(?:\.[A-Za-z0-9]+)*)[ \t]*@[ \t]*([A-Za-z0-9]+(\.[A-Za-z0-9]+)*)$)");
    std::smatch email;
    if (!std::regex_match(c.email, email, emailPattern))
        throw std::invalid_argument("Email: используйте латинские буквы, цифры и точки; точка не может быть первой, последней или повторяться подряд.");
    c.email = email[1].str() + "@" + foldCase(email[2].str());
    if (c.phones.empty()) throw std::invalid_argument("Нужен хотя бы один телефон.");
    for (auto& phone : c.phones) {
        if (phone.type != PhoneType::Work && phone.type != PhoneType::Home && phone.type != PhoneType::Service)
            throw std::invalid_argument("Неизвестный тип телефона.");
        phone.number = normalizePhone(phone.number);
    }
    return c;
}
