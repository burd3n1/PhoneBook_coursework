#include "PhoneBook.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <stdexcept>

static void execute(QSqlQuery& query) {
    if (!query.exec()) throw std::runtime_error(query.lastError().text().toStdString());
}
static void sql(const QString& text) {
    QSqlQuery query;
    if (!query.exec(text)) throw std::runtime_error(query.lastError().text().toStdString());
}

PhoneBook::ContactStore PhoneBook::loadDatabase() {
    // В памяти хранится весь список. Не разрешаем второму экземпляру менять эту же БД.
    QSqlQuery lock("SELECT pg_try_advisory_lock(726184501)");
    if (!lock.next() || !lock.value(0).toBool())
        throw std::runtime_error("Эта база уже открыта другим экземпляром справочника.");
    sql("CREATE TABLE IF NOT EXISTS pb_state (id INTEGER PRIMARY KEY CHECK(id=1), next_id BIGINT NOT NULL)");
    sql("INSERT INTO pb_state VALUES (1,1) ON CONFLICT (id) DO NOTHING");
    sql("CREATE TABLE IF NOT EXISTS pb_contacts (id BIGINT PRIMARY KEY, first_name TEXT NOT NULL, last_name TEXT NOT NULL, patronymic TEXT NOT NULL, address TEXT NOT NULL, birth_date TEXT NOT NULL, email TEXT NOT NULL)");
    sql("CREATE TABLE IF NOT EXISTS pb_phones (contact_id BIGINT REFERENCES pb_contacts(id) ON DELETE CASCADE, position INTEGER NOT NULL, type INTEGER NOT NULL CHECK(type BETWEEN 0 AND 2), number TEXT NOT NULL, PRIMARY KEY(contact_id,position))");
    ContactStore store;
    QSqlQuery state("SELECT next_id FROM pb_state WHERE id=1");
    if (!state.next() || state.value(0).toLongLong() < 1) throw std::runtime_error("Некорректный следующий ID в базе.");
    store.nextId = state.value(0).toULongLong();
    QSqlQuery contacts;
    contacts.prepare("SELECT id,first_name,last_name,patronymic,address,birth_date,email FROM pb_contacts ORDER BY id");
    execute(contacts);
    while (contacts.next()) {
        Contact c;
        c.id = contacts.value(0).toULongLong();
        c.firstName = contacts.value(1).toString().toStdString();
        c.lastName = contacts.value(2).toString().toStdString();
        c.patronymic = contacts.value(3).toString().toStdString();
        c.address = contacts.value(4).toString().toStdString();
        c.birthDate = contacts.value(5).toString().toStdString();
        c.email = contacts.value(6).toString().toStdString();
        QSqlQuery phones;
        phones.prepare("SELECT type,number FROM pb_phones WHERE contact_id=? ORDER BY position");
        phones.addBindValue(QVariant::fromValue(static_cast<qulonglong>(c.id)));
        execute(phones);
        while (phones.next()) c.phones.push_back({phones.value(1).toString().toStdString(), static_cast<PhoneType>(phones.value(0).toInt())});
        store.contacts.push_back(c);
    }
    return store;
}

void PhoneBook::saveDatabase(const ContactStore& store) {
    auto db = QSqlDatabase::database();
    if (!db.transaction()) throw std::runtime_error(db.lastError().text().toStdString());
    try {
        // Транзакция сохраняет весь справочник целиком или не меняет ничего.
        sql("DELETE FROM pb_phones");
        sql("DELETE FROM pb_contacts");
        for (const Contact& c : store.contacts) {
            QSqlQuery query;
            query.prepare("INSERT INTO pb_contacts VALUES (?,?,?,?,?,?,?)");
            query.addBindValue(QVariant::fromValue(static_cast<qulonglong>(c.id)));
            for (const auto& text : {c.firstName,c.lastName,c.patronymic,c.address,c.birthDate,c.email})
                query.addBindValue(QString::fromStdString(text));
            execute(query);
            for (std::size_t i = 0; i < c.phones.size(); ++i) {
                QSqlQuery phone;
                phone.prepare("INSERT INTO pb_phones VALUES (?,?,?,?)");
                phone.addBindValue(QVariant::fromValue(static_cast<qulonglong>(c.id)));
                phone.addBindValue(static_cast<int>(i));
                phone.addBindValue(static_cast<int>(c.phones[i].type));
                phone.addBindValue(QString::fromStdString(c.phones[i].number));
                execute(phone);
            }
        }
        QSqlQuery state;
        state.prepare("UPDATE pb_state SET next_id=? WHERE id=1");
        state.addBindValue(QVariant::fromValue(static_cast<qulonglong>(store.nextId)));
        execute(state);
        if (!db.commit()) throw std::runtime_error(db.lastError().text().toStdString());
    } catch (...) { db.rollback(); throw; }
}
