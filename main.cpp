#include <mysql.h>

#include <cstdlib>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

class MysqlConnection {
public:
    MysqlConnection() : connection_(mysql_init(nullptr)) {
        if (connection_ == nullptr) {
            throw std::runtime_error("Не удалось создать объект подключения MySQL.");
        }
        const char* host = std::getenv("MYSQL_HOST");
        const char* password = std::getenv("MYSQL_PASSWORD");
        const char* database = std::getenv("MYSQL_DATABASE");
        if (mysql_real_connect(connection_, host == nullptr ? "127.0.0.1" : host,
                              "root", password == nullptr ? "" : password,
                              database == nullptr ? "cat_shelter_db" : database,
                              3306, nullptr, 0) == nullptr) {
            const std::string message = mysql_error(connection_);
            mysql_close(connection_);
            connection_ = nullptr;
            throw std::runtime_error("Не удалось подключиться к MySQL: " + message);
        }
        mysql_set_character_set(connection_, "utf8mb4");
    }

    ~MysqlConnection() {
        if (connection_ != nullptr) mysql_close(connection_);
    }

    MysqlConnection(const MysqlConnection&) = delete;
    MysqlConnection& operator=(const MysqlConnection&) = delete;

    MYSQL* get() const { return connection_; }

private:
    MYSQL* connection_;
};

void checkQuery(MYSQL* connection, const char* query) {
    if (mysql_query(connection, query) != 0) {
        throw std::runtime_error(mysql_error(connection));
    }
}

void showCats(MYSQL* connection) {
    checkQuery(connection,
        "SELECT c.id, c.name, c.age, c.status, b.breed_name "
        "FROM cats AS c JOIN breeds AS b ON b.id = c.breed_id ORDER BY c.id");
    MYSQL_RES* result = mysql_store_result(connection);
    if (result == nullptr) throw std::runtime_error(mysql_error(connection));

    std::cout << "\n--- Кошки приюта ---\n";
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr) {
        std::cout << "ID: " << row[0] << " | Кличка: " << row[1]
                  << " | Возраст: " << row[2] << " | Статус: " << row[3]
                  << " | Порода: " << row[4] << '\n';
    }
    if (mysql_num_rows(result) == 0) std::cout << "Записей пока нет.\n";
    mysql_free_result(result);
}

bool readUnsigned(const std::string& prompt, unsigned int& value) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return false;
    try {
        std::size_t parsed = 0;
        const unsigned long number = std::stoul(line, &parsed);
        if (parsed != line.size() || number == 0 || number > 255) {
            std::cout << "Введите целое число от 1 до 255.\n";
            return false;
        }
        value = static_cast<unsigned int>(number);
        return true;
    } catch (...) {
        std::cout << "Введите целое число от 1 до 255.\n";
        return false;
    }
}

bool addCat(MYSQL* connection) {
    std::string name;
    std::string status;
    unsigned int age = 0;
    unsigned int breedId = 0;

    std::cout << "Кличка: ";
    if (!std::getline(std::cin, name) || name.empty()) {
        std::cout << "Кличка не должна быть пустой.\n";
        return false;
    }
    if (!readUnsigned("Возраст (полных лет, 1–255): ", age)) return false;
    std::cout << "Статус (например, «Ищет дом» или «В котокафе»): ";
    if (!std::getline(std::cin, status) || status.empty()) {
        std::cout << "Статус не должен быть пустым.\n";
        return false;
    }
    if (!readUnsigned("ID породы (смотрите список пород в статистике): ", breedId)) return false;

    MYSQL_STMT* statement = mysql_stmt_init(connection);
    if (statement == nullptr) throw std::runtime_error(mysql_error(connection));
    const char* sql = "INSERT INTO cats (name, age, status, breed_id) VALUES (?, ?, ?, ?)";
    if (mysql_stmt_prepare(statement, sql, static_cast<unsigned long>(std::char_traits<char>::length(sql))) != 0) {
        const std::string error = mysql_stmt_error(statement);
        mysql_stmt_close(statement);
        throw std::runtime_error(error);
    }

    MYSQL_BIND parameters[4]{};
    unsigned long nameLength = static_cast<unsigned long>(name.size());
    unsigned long statusLength = static_cast<unsigned long>(status.size());
    unsigned char ageValue = static_cast<unsigned char>(age);
    unsigned int breedValue = breedId;
    parameters[0].buffer_type = MYSQL_TYPE_STRING;
    parameters[0].buffer = name.data();
    parameters[0].buffer_length = nameLength;
    parameters[0].length = &nameLength;
    parameters[1].buffer_type = MYSQL_TYPE_TINY;
    parameters[1].buffer = &ageValue;
    parameters[2].buffer_type = MYSQL_TYPE_STRING;
    parameters[2].buffer = status.data();
    parameters[2].buffer_length = statusLength;
    parameters[2].length = &statusLength;
    parameters[3].buffer_type = MYSQL_TYPE_LONG;
    parameters[3].buffer = &breedValue;

    bool success = false;
    if (mysql_stmt_bind_param(statement, parameters) != 0) {
        const std::string error = mysql_stmt_error(statement);
        mysql_stmt_close(statement);
        throw std::runtime_error(error);
    }
    if (mysql_stmt_execute(statement) != 0) {
        const std::string error = mysql_stmt_error(statement);
        mysql_stmt_close(statement);
        std::cout << "Не удалось добавить кошку: " << error
                  << " (проверьте, что ID породы существует).\n";
        return false;
    }
    std::cout << "Кошка добавлена. Новый ID: " << mysql_stmt_insert_id(statement) << '\n';
    success = true;
    mysql_stmt_close(statement);
    return success;
}

void deleteCat(MYSQL* connection) {
    unsigned int id = 0;
    if (!readUnsigned("ID кошки для удаления: ", id)) return;
    const std::string query = "DELETE FROM cats WHERE id = " + std::to_string(id);
    checkQuery(connection, query.c_str());
    if (mysql_affected_rows(connection) == 0) std::cout << "Кошка с таким ID не найдена.\n";
    else std::cout << "Запись удалена. Пусть у питомца всё будет хорошо!\n";
}

void showBreedStats(MYSQL* connection) {
    checkQuery(connection,
        "SELECT b.breed_name, COUNT(c.id) AS cats_count "
        "FROM breeds AS b LEFT JOIN cats AS c ON c.breed_id = b.id "
        "GROUP BY b.id, b.breed_name ORDER BY b.breed_name");
    MYSQL_RES* result = mysql_store_result(connection);
    if (result == nullptr) throw std::runtime_error(mysql_error(connection));
    std::cout << "\n--- Количество кошек по породам ---\n";
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result)) != nullptr)
        std::cout << row[0] << ": " << row[1] << '\n';
    mysql_free_result(result);
}

}  // namespace

int main() {
    try {
        MysqlConnection database;
        std::cout << "Подключение к cat_shelter_db установлено.\n";
        while (true) {
            std::cout << "\n=== Учет кошек в приюте ===\n"
                      << "1. Показать всех кошек\n"
                      << "2. Добавить кошку\n"
                      << "3. Удалить кошку по ID\n"
                      << "4. Статистика по породам\n"
                      << "0. Выход\n"
                      << "Ваш выбор: ";
            std::string choice;
            if (!std::getline(std::cin, choice)) break;
            try {
                if (choice == "1") showCats(database.get());
                else if (choice == "2") addCat(database.get());
                else if (choice == "3") deleteCat(database.get());
                else if (choice == "4") showBreedStats(database.get());
                else if (choice == "0") break;
                else std::cout << "Выберите пункт от 0 до 4.\n";
            } catch (const std::exception& error) {
                std::cerr << "Ошибка операции: " << error.what() << '\n';
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n'
                  << "Убедитесь, что MySQL запущен и база загружена.\n";
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
