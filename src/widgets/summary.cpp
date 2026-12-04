#include "summary.h"
Summary::Summary() { setMinimumHeight(78); }
void Summary::paintEvent(QPaintEvent *) {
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

void Budget::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  QLinearGradient bg(0, 0, width(), height());
  bg.setColorAt(0, QColor("#103e38"));
  bg.setColorAt(1, QColor("#086753"));
  p.setBrush(bg);
  p.setPen(Qt::NoPen);
  p.drawRoundedRect(rect(), 16, 16);
  auto draw = [&](int left, int right, QString label, qint64 amount,
                  bool primary) {
    int pad = width() > 650 ? 24 : 12;
    int space = right - left - 2 * pad;
    QFont f = font();
    f.setPixelSize(14);
    p.setFont(f);
    p.setPen(QColor("#c1e6d9"));
    p.drawText(left + pad, 28, label);
    f.setWeight(QFont::DemiBold);
    f.setPixelSize(primary ? 29 : 22);
    QString text = money(amount, dollars);
    while (f.pixelSize() > 11 &&
           QFontMetrics(f).horizontalAdvance(text) > space)
      f.setPixelSize(f.pixelSize() - 1);
    p.setFont(f);
    p.setPen(QColor(primary ? "#ffffff" : "#a1f2cf"));
    p.drawText(left + pad, 65,
               QFontMetrics(f).elidedText(text, Qt::ElideRight, space));
    if (left) {
      p.setPen(QColor(255, 255, 255, 50));
      p.drawLine(left, 20, left, height() - 20);
    }
  };
  int a = width() * 36 / 100, b = width() * 68 / 100;
  draw(0, a, "Итого по списку", total, true);
  draw(a, b, "Куплено", paid, false);
  draw(b, width(), "Осталось", total - paid, false);
  setToolTip("Итого " + money(total, dollars) + " · Куплено " +
             money(paid, dollars) + " · Осталось " +
             money(total - paid, dollars));
}
