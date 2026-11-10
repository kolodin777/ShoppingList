QT += widgets sql network concurrent
CONFIG += c++17
TARGET = ShoppingList
INCLUDEPATH += src
SOURCES += src/main.cpp
RESOURCES += resources/resources.qrc
SOURCES += src/storage/dbmanager.cpp src/windows/mainwindow.cpp
SOURCES += src/api/rateclient.cpp src/network/udpsync.cpp
