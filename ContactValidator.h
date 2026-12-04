#pragma once
#include "Contact.h"
class ContactValidator {
public:
    // Проверяет данные и убирает лишние пробелы. При ошибке выбрасывает исключение.
    Contact normalize(Contact contact) const;
    static std::string trim(const std::string& value);
    static std::string normalizePhone(const std::string& value);
    static std::string foldCase(const std::string& value);
};
