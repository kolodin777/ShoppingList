#pragma once
#include "models/items.h"
class Summary : public QWidget {
public:
  int total = 0, done = 0;
  Summary() { setMinimumHeight(78); }
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(QColor("#91aba4"), 6));
    p.drawEllipse(6, 10, 54, 54);
    p.setPen(QPen(QColor("#13b88c"), 6, Qt::SolidLine, Qt::RoundCap));
    if (total)
      p.drawArc(6, 10, 54, 54, 1440, -5760 * done / total);
    p.setPen(palette().text().color());
    auto f = font();
    f.setPixelSize(21);
    f.setBold(true);
    p.setFont(f);
    p.drawText(80, 32,
               total ? (total == done
                            ? "Всё куплено!"
                            : QString("Осталось купить: %1").arg(total - done))
                     : "Список покупок");
    f.setPixelSize(14);
    f.setBold(false);
    p.setFont(f);
    p.drawText(80, 57,
               total ? QString("Куплено %1 из %2 позиций").arg(done).arg(total)
                     : "Нажмите «Добавить», чтобы начать");
  }
};
