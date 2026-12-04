#pragma once
#include <QtNetwork>
#include <QtWidgets>
void requestRate(QNetworkAccessManager &net,
                 std::function<void(double, QDate)> done);
