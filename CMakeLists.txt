cmake_minimum_required(VERSION 3.16)
project(CatShelter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Homebrew устанавливает пакеты в один из двух типичных префиксов.
find_path(MYSQL_INCLUDE_DIR mysql.h
    HINTS /opt/homebrew/opt/mysql-client /opt/homebrew/opt/mysql
          /usr/local/opt/mysql-client /usr/local/opt/mysql
    PATH_SUFFIXES include include/mysql)
find_library(MYSQL_CLIENT_LIBRARY
    NAMES mysqlclient
    HINTS /opt/homebrew/opt/mysql-client /opt/homebrew/opt/mysql
          /usr/local/opt/mysql-client /usr/local/opt/mysql
    PATH_SUFFIXES lib)

if(NOT MYSQL_INCLUDE_DIR OR NOT MYSQL_CLIENT_LIBRARY)
    message(FATAL_ERROR
        "Не найдена библиотека MySQL. Установите mysql-client через Homebrew; "
        "при необходимости задайте MYSQL_INCLUDE_DIR и MYSQL_CLIENT_LIBRARY.")
endif()

add_executable(cat_shelter main.cpp)
target_include_directories(cat_shelter PRIVATE "${MYSQL_INCLUDE_DIR}")
target_link_libraries(cat_shelter PRIVATE "${MYSQL_CLIENT_LIBRARY}")
