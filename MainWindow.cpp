#include "MainWindow.h"
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

static QString text(const std::string& value) { return QString::fromStdString(value); }
static const QStringList fields = {"Имя", "Фамилия", "Отчество", "Адрес", "Дата рождения", "Email", "Телефон"};

MainWindow::MainWindow(PhoneBook& book, const QString& storage) : book_(book) {
    setWindowTitle("Телефонный справочник — " + storage);
    resize(1150, 680);
    auto central = new QWidget;
    setCentralWidget(central);
    auto layout = new QVBoxLayout(central);
    auto actions = new QHBoxLayout;
    for (const auto& label : {"Добавить", "Редактировать", "Удалить"}) {
        auto button = new QPushButton(label);
        actions->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, label] {
            if (QString(label) == "Удалить") deleteContact();
            else editContact(QString(label) == "Редактировать");
        });
    }
    layout->addLayout(actions);
    layout->addWidget(new QLabel("Поиск по нескольким полям: все заполненные условия применяются одновременно."));
    auto search = new QHBoxLayout;
    for (int i = 0; i < 7; ++i) {
        filters_[i] = new QLineEdit;
        filters_[i]->setPlaceholderText(fields[i]);
        search->addWidget(filters_[i]);
    }
    layout->addLayout(search);
    auto options = new QHBoxLayout;
    auto find = new QPushButton("Найти");
    auto clear = new QPushButton("Сбросить");
    sortField_ = new QComboBox;
    sortField_->addItems(fields);
    direction_ = new QComboBox;
    direction_->addItems({"По возрастанию", "По убыванию"});
    options->addWidget(find); options->addWidget(clear);
    options->addWidget(new QLabel("Сортировка:")); options->addWidget(sortField_); options->addWidget(direction_);
    layout->addLayout(options);
    table_ = new QTableWidget(0, 8);
    table_->setHorizontalHeaderLabels({"ID", "Имя", "Фамилия", "Отчество", "Адрес", "Дата рождения", "Email", "Телефоны"});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->setColumnWidth(0, 55);
    table_->setColumnWidth(6, 180);
    layout->addWidget(table_);
    connect(find, &QPushButton::clicked, this, [this] { refresh(); });
    connect(clear, &QPushButton::clicked, this, [this] { for (auto filter : filters_) filter->clear(); refresh(); });
    connect(sortField_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(direction_, &QComboBox::currentIndexChanged, this, [this] { refresh(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this] { editContact(true); });
    refresh();
}

void MainWindow::refresh() {
    try {
        std::vector<SearchCondition> conditions;
        for (int i = 0; i < 7; ++i) conditions.push_back({static_cast<ContactField>(i), filters_[i]->text().toStdString()});
        auto contacts = book_.searchContacts(conditions);
        PhoneBook::sortContacts(contacts, static_cast<ContactField>(sortField_->currentIndex()), direction_->currentIndex() == 0);
        table_->setRowCount(static_cast<int>(contacts.size()));
        for (int row = 0; row < static_cast<int>(contacts.size()); ++row) {
            const auto& c = contacts[row];
            QStringList phones;
            for (const auto& p : c.phones) {
                QString kind = p.type == PhoneType::Work ? "раб." : p.type == PhoneType::Home ? "дом." : "служ.";
                phones << kind + " " + text(p.number);
            }
            QStringList values = {QString::number(c.id),text(c.firstName),text(c.lastName),text(c.patronymic),text(c.address),text(c.birthDate),text(c.email),phones.join("\n")};
            for (int col = 0; col < 8; ++col) table_->setItem(row, col, new QTableWidgetItem(values[col]));
        }
        table_->resizeRowsToContents();
    } catch (const std::exception& e) { QMessageBox::warning(this, "Ошибка", text(e.what())); }
}

std::uint64_t MainWindow::selectedId() const {
    int row = table_->currentRow();
    if (row < 0) throw std::runtime_error("Сначала выберите контакт в таблице.");
    return table_->item(row, 0)->text().toULongLong();
}

void MainWindow::createFields(QVBoxLayout* layout, QLineEdit* inputs[], const Contact& contact) {
    auto form = new QFormLayout;
    std::string values[] = {contact.firstName,contact.lastName,contact.patronymic,contact.address,contact.birthDate,contact.email};
    for (int i = 0; i < 6; ++i) {
        inputs[i] = new QLineEdit(text(values[i]));
        form->addRow(fields[i] + ((i == 0 || i == 1 || i == 5) ? " *" : ""), inputs[i]);
    }
    inputs[4]->setPlaceholderText("ДД.ММ.ГГГГ (необязательно)");
    layout->addLayout(form);
}

QTableWidget* MainWindow::createPhones(QVBoxLayout* layout, QDialog* dialog, const Contact& contact) {
    layout->addWidget(new QLabel("Телефоны * (не меньше одного):"));
    auto phones = new QTableWidget(0, 2);
    phones->setHorizontalHeaderLabels({"Тип", "Номер"});
    phones->horizontalHeader()->setStretchLastSection(true);
    layout->addWidget(phones);
    auto addPhone = [phones](const PhoneNumber& p) {
        int row = phones->rowCount(); phones->insertRow(row);
        auto type = new QComboBox;
        type->addItems({"Рабочий", "Домашний", "Служебный"});
        type->setCurrentIndex(static_cast<int>(p.type));
        phones->setCellWidget(row, 0, type);
        phones->setItem(row, 1, new QTableWidgetItem(text(p.number)));
    };
    for (const auto& p : contact.phones) addPhone(p);
    if (contact.phones.empty()) addPhone({"", PhoneType::Home});
    auto phoneButtons = new QHBoxLayout;
    auto add = new QPushButton("Добавить телефон");
    auto remove = new QPushButton("Убрать выбранный телефон");
    phoneButtons->addWidget(add); phoneButtons->addWidget(remove);
    layout->addLayout(phoneButtons);
    connect(add, &QPushButton::clicked, dialog, [=] { addPhone({"",PhoneType::Home}); });
    connect(remove, &QPushButton::clicked, dialog, [=] { if (phones->currentRow() >= 0) phones->removeRow(phones->currentRow()); });
    return phones;
}

Contact MainWindow::readForm(QLineEdit* inputs[], QTableWidget* phones, std::uint64_t id) {
            Contact c;
            c.id = id;
            c.firstName=inputs[0]->text().toStdString(); c.lastName=inputs[1]->text().toStdString();
            c.patronymic=inputs[2]->text().toStdString(); c.address=inputs[3]->text().toStdString();
            c.birthDate=inputs[4]->text().toStdString(); c.email=inputs[5]->text().toStdString();
            c.phones.clear();
            for (int row=0; row<phones->rowCount(); ++row) {
                auto type = static_cast<QComboBox*>(phones->cellWidget(row,0));
                c.phones.push_back({phones->item(row,1)->text().toStdString(),static_cast<PhoneType>(type->currentIndex())});
            }
    return c;
}

void MainWindow::editContact(bool existing) {
    Contact contact;
    try { if (existing) contact = book_.getContact(selectedId()); }
    catch (const std::exception& e) { QMessageBox::warning(this,"Контакт",text(e.what())); return; }
    QDialog dialog(this);
    dialog.setWindowTitle(existing ? "Редактирование контакта" : "Новый контакт");
    dialog.resize(540, 560);
    auto layout = new QVBoxLayout(&dialog);
    QLineEdit* inputs[6];
    createFields(layout, inputs, contact);
    auto phones = createPhones(layout, &dialog, contact);
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    buttons->button(QDialogButtonBox::Save)->setText("Сохранить");
    buttons->button(QDialogButtonBox::Cancel)->setText("Отмена");
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        try {
            Contact c = readForm(inputs, phones, contact.id);
            if (existing) book_.updateContact(c.id,c); else book_.addContact(c);
            dialog.accept();
        } catch (const std::exception& e) { QMessageBox::warning(&dialog,"Проверьте данные",text(e.what())); }
    });
    if (dialog.exec() == QDialog::Accepted) refresh();
}

void MainWindow::deleteContact() {
    try {
        auto id = selectedId();
        if (QMessageBox::question(this,"Удаление","Удалить выбранный контакт?") != QMessageBox::Yes) return;
        book_.deleteContact(id); refresh();
    } catch (const std::exception& e) { QMessageBox::warning(this,"Ошибка",text(e.what())); }
}
