#include <QApplication>
#include <QSettings>
#include <QFileInfo>
#include <QDir>
#include <QMessageBox>
#include <QSqlDatabase>
#include <QSqlError>
#include "MainWindow.h"
int main(int argc, char* argv[]) {
    QApplication app(argc,argv);
    try {
        QString config = argc > 1 ? QString::fromLocal8Bit(argv[1]) : "config.ini";
        if (!QFileInfo::exists(config)) throw std::runtime_error("Не найден config.ini. Запускайте программу из папки проекта.");
        QSettings settings(config,QSettings::IniFormat);
        QString mode = settings.value("storage/type","file").toString();
        if (mode != "file" && mode != "postgres") throw std::runtime_error("storage/type должен быть file или postgres.");
        bool database = mode == "postgres";
        if (database) {
            auto db = QSqlDatabase::addDatabase("QPSQL");
            db.setHostName(settings.value("postgres/host","127.0.0.1").toString());
            db.setPort(settings.value("postgres/port",5432).toInt());
            db.setDatabaseName(settings.value("postgres/database","phonebook").toString());
            db.setUserName(settings.value("postgres/user","postgres").toString());
            db.setPassword(qEnvironmentVariable("PHONEBOOK_DB_PASSWORD"));
            db.setConnectOptions("connect_timeout=5");
            if (!db.open()) throw std::runtime_error(db.lastError().text().toStdString());
        }
        QString path = QFileInfo(config).absoluteDir().filePath(settings.value("storage/file","data/contacts.txt").toString());
#ifdef _WIN32
        PhoneBook book(std::filesystem::path(path.toStdWString()),database);
#else
        PhoneBook book(std::filesystem::path(path.toStdString()),database);
#endif
        MainWindow window(book,database ? "PostgreSQL" : "текстовый файл");
        window.show();
        return app.exec();
    } catch (const std::exception& e) {
        QMessageBox::critical(nullptr,"Ошибка запуска",QString::fromUtf8(e.what()));
        return 1;
    }
}
