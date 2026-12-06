-- Схема учебного проекта «Учет кошек в приюте».
-- Скрипт можно повторно запускать: тестовые записи не дублируются.
CREATE DATABASE IF NOT EXISTS cat_shelter_db
  CHARACTER SET utf8mb4
  COLLATE utf8mb4_unicode_ci;

USE cat_shelter_db;

CREATE TABLE IF NOT EXISTS breeds (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    breed_name VARCHAR(100) NOT NULL,
    PRIMARY KEY (id),
    UNIQUE KEY uq_breeds_breed_name (breed_name)
) ENGINE=InnoDB;

CREATE TABLE IF NOT EXISTS cats (
    id INT UNSIGNED NOT NULL AUTO_INCREMENT,
    name VARCHAR(100) NOT NULL,
    age TINYINT UNSIGNED NOT NULL,
    status VARCHAR(40) NOT NULL,
    breed_id INT UNSIGNED NOT NULL,
    PRIMARY KEY (id),
    KEY idx_cats_breed_id (breed_id),
    CONSTRAINT fk_cats_breeds
      FOREIGN KEY (breed_id) REFERENCES breeds (id)
      ON UPDATE CASCADE
      ON DELETE RESTRICT
) ENGINE=InnoDB;

INSERT IGNORE INTO breeds (id, breed_name) VALUES
    (1, 'Британская короткошерстная'),
    (2, 'Сиамская'),
    (3, 'Мейн-кун'),
    (4, 'Беспородная');

INSERT IGNORE INTO cats (id, name, age, status, breed_id) VALUES
    (1, 'Пончик', 2, 'Ищет дом', 4),
    (2, 'Барсик Потапыч', 5, 'В котокафе', 1),
    (3, 'Шнурок', 1, 'Ищет дом', 2),
    (4, 'Профессор Мурчелло', 7, 'В котокафе', 3),
    (5, 'Капитан Коготь', 3, 'Ищет дом', 4);
