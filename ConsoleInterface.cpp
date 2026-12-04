#include "ConsoleInterface.h"
#include <charconv>
#include <stdexcept>

namespace { struct EndOfInput {}; }
ConsoleInterface::ConsoleInterface(PhoneBook& book) : book_(book) {}
std::string ConsoleInterface::line(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string value;
    if (!std::getline(std::cin, value)) throw EndOfInput{};
    return ContactValidator::trim(value);
}
std::uint64_t ConsoleInterface::number(const std::string& prompt) {
    auto value = line(prompt);
    std::uint64_t result = 0;
    const auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || end != value.data() + value.size())
        throw std::invalid_argument("Введите целое неотрицательное число.");
    return result;
}
Contact ConsoleInterface::readContact(Contact c, bool editing) {
    if (editing) std::cout << "Enter — оставить значение; '-' — очистить поле. Обязательные поля очистить нельзя.\n";
    auto field = [&](const std::string& label, std::string& value) {
        auto text = line(label + (editing ? " [" + value + "]" : "") + ": ");
        if (editing && text.empty()) return;
        value = (editing && text == "-") ? "" : text;
    };
    field("Имя *", c.firstName); field("Фамилия *", c.lastName);
    field("Отчество", c.patronymic); field("Адрес", c.address);
    field("Дата рождения (ДД.ММ.ГГГГ)", c.birthDate); field("Email *", c.email);
    bool changePhones = !editing;
    if (editing) changePhones = line("Заменить список телефонов? (1 — да, Enter — оставить): ") == "1";
    if (changePhones) {
        auto count = number("Количество телефонов (не меньше 1): ");
        if (count == 0) throw std::invalid_argument("Нужен хотя бы один телефон.");
        c.phones.clear();
        for (std::uint64_t i = 0; i < count; ++i) {
            std::cout << "Телефон " << i + 1 << '\n';
            auto phone = line("Номер: ");
            auto type = number("Тип (1 — рабочий, 2 — домашний, 3 — служебный): ");
            if (type < 1 || type > 3) throw std::invalid_argument("Тип телефона должен быть от 1 до 3.");
            c.phones.push_back({phone, static_cast<PhoneType>(type - 1)});
        }
    }
    return c;
}
void ConsoleInterface::show(const std::vector<Contact>& contacts) {
    std::cout << "\nНайдено контактов: " << contacts.size() << '\n';
    for (const auto& c : contacts) {
        std::cout << "\nID: " << c.id << " | " << c.lastName << ' ' << c.firstName << ' ' << c.patronymic
                << "\nАдрес: " << c.address << "\nДата рождения: " << c.birthDate << "\nEmail: " << c.email << '\n';
        for (const auto& p : c.phones) {
            const char* type = p.type == PhoneType::Work ? "рабочий" : p.type == PhoneType::Home ? "домашний" : "служебный";
            std::cout << "Телефон (" << type << "): " << p.number << '\n';
        }
    }
}
ContactField ConsoleInterface::readField() {
    auto field = number("Поле: 1 — имя, 2 — фамилия, 3 — отчество, 4 — адрес, 5 — дата рождения, 6 — email, 7 — телефон: ");
    if (field < 1 || field > 7) throw std::invalid_argument("Поле должно быть от 1 до 7.");
    return static_cast<ContactField>(field - 1);
}
void ConsoleInterface::run() {
    std::cout << "Телефонный справочник. Изменения сохраняются автоматически.\n";
    try {
        while (true) {
            std::cout << "\n1 — Список\n2 — Добавить\n3 — Редактировать\n4 — Удалить\n5 — Поиск\n6 — Сортировка\n0 — Выход\n";
            try {
                auto action = number("Команда: ");
                if (action == 0) return;
                switch (action) {
                    case 1: show(book_.getContacts()); break;
                    case 2: {
                        auto c = readContact({}, false);
                        auto id = book_.addContact(c);
                        std::cout << "Контакт сохранён. ID: " << id << '\n';
                        break;
                    }
                    case 3: {
                        auto id = number("ID контакта: ");
                        auto c = readContact(book_.getContact(id), true);
                        book_.updateContact(id, c);
                        std::cout << "Изменения сохранены.\n";
                        break;
                    }
                    case 4: {
                        auto id = number("ID контакта: ");
                        show({book_.getContact(id)});
                        if (line("Удалить? (1 — да): ") == "1") {
                            book_.deleteContact(id); std::cout << "Контакт удалён.\n";
                        } else std::cout << "Удаление отменено.\n";
                        break;
                    }
                    case 5: {
                        std::cout << "Все заполненные условия применяются одновременно. Телефон указывайте полностью.\n";
                        std::vector<SearchCondition> conditions;
                        const char* labels[] = {"Имя", "Фамилия", "Отчество", "Адрес", "Дата рождения", "Email", "Телефон"};
                        for (int i = 0; i < 7; ++i) conditions.push_back({static_cast<ContactField>(i), line(std::string(labels[i]) + ": ")});
                        show(book_.searchContacts(conditions));
                        break;
                    }
                    case 6: {
                        auto field = readField();
                        auto direction = number("Направление (1 — по возрастанию, 2 — по убыванию): ");
                        if (direction != 1 && direction != 2) throw std::invalid_argument("Направление должно быть 1 или 2.");
                        auto contacts = book_.getContacts();
                        PhoneBook::sortContacts(contacts, field, direction == 1);
                        show(contacts);
                        break;
                    }
                    default: std::cout << "Неизвестная команда.\n";
                }
            } catch (const std::exception& e) { std::cout << "Ошибка: " << e.what() << '\n'; }
        }
    } catch (const EndOfInput&) { std::cout << "\nВвод завершён. Незавершённая операция отменена.\n"; }
}
