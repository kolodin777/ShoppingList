#include "rateclient.h"
void requestRate(QNetworkAccessManager &net,
                 std::function<void(double, QDate)> done) {
  QNetworkRequest request(QUrl("https://www.cbr-xml-daily.ru/daily_json.js"));
  request.setTransferTimeout(10000);

  auto reply = net.get(request);
  QObject::connect(reply, &QNetworkReply::finished, reply, [=] {
    auto obj = QJsonDocument::fromJson(reply->readAll()).object();
    auto usd = obj["Valute"].toObject()["USD"].toObject();
    double nominal = usd["Nominal"].toDouble(1);
    double value = usd["Value"].toDouble() / nominal;
    QDate date =
        QDate::fromString(obj["Date"].toString().left(10), Qt::ISODate);
    bool valid = reply->error() == QNetworkReply::NoError && date.isValid() &&
                 value >= 0.01 && value <= 999999;
    reply->deleteLater();
    done(valid ? value : 0, date);
  });
}
