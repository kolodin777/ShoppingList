#include "rateclient.h"
void requestRate(QNetworkAccessManager &net, QLabel *label) {
  QNetworkRequest request(QUrl("https://www.cbr-xml-daily.ru/daily_json.js"));
  request.setTransferTimeout(10000);
  label->setText("Загрузка курса…");
  auto reply = net.get(request);
  QObject::connect(reply, &QNetworkReply::finished, label, [=] {
    auto obj = QJsonDocument::fromJson(reply->readAll()).object();
    auto usd = obj["Valute"].toObject()["USD"].toObject();
    double price = usd["Value"].toDouble();
    label->setText(price > 0 ? QString("1 USD = %1 ₽ · %2")
                                   .arg(price, 0, 'f', 2)
                                   .arg(obj["Date"].toString().left(10))
                             : "Курс недоступен");
    reply->deleteLater();
  });
}
