#include "summary.h"
Summary::Summary() { setMinimumHeight(78); }
void Summary::paintEvent(QPaintEvent *) {
  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);
  p.setPen(QPen(QColor("#91aba4"), 6));
  p.drawEllipse(6, 10, 54, 54);
  p.setPen(QPen(QColor("#13b88c"), 6, Qt::SolidLine, Qt::RoundCap));
  constexpr int unitsPerDegree = 16; // QPainter measures angles in sixteenths.
  if (m_total)
    p.drawArc(6, 10, 54, 54, 90 * unitsPerDegree,
              int(-360LL * unitsPerDegree * m_done / m_total));
  p.setPen(palette().text().color());
  auto f = font();
  f.setPixelSize(21);
  f.setBold(true);
  p.setFont(f);
  p.drawText(80, 32,
             m_total ? (m_total == m_done
                          ? "Всё куплено!"
                          : QString("Осталось купить: %1").arg(m_total - m_done))
                   : "Список покупок");
  f.setPixelSize(14);
  f.setBold(false);
  p.setFont(f);
  QString caption = m_total ? QString("Куплено %1 из %2 позиций").arg(m_done).arg(m_total)
                          : "Нажмите «Добавить», чтобы начать";
  if (!m_category.isEmpty())
    caption += " · " + m_category;
  p.drawText(80, 57, p.fontMetrics().elidedText(caption, Qt::ElideRight,
                                               qMax(0, width() - 84)));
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
  const bool scoped = !m_category.isEmpty();
  const QString title = scoped ? "Итого по категории «" + m_category + "»"
                               : "Итого по списку";
  const QString comparison = "Весь список  " + money(m_listTotal, m_dollars);
  auto draw = [&](int left, int right, QString label, qint64 amount,
                  bool primary) {
    int pad = width() > 650 ? 24 : 12;
    int space = right - left - 2 * pad;
    QFont f = font();
    f.setPixelSize(14);
    p.setFont(f);
    p.setPen(QColor("#c1e6d9"));
    const int offset = scoped && !primary ? 8 : 0;
    p.drawText(left + pad, 28 + offset,
               p.fontMetrics().elidedText(label, Qt::ElideRight, space));
    f.setWeight(QFont::DemiBold);
    f.setPixelSize(primary ? 29 : 22);
    QString text = money(amount, m_dollars);
    while (f.pixelSize() > 11 &&
           QFontMetrics(f).horizontalAdvance(text) > space)
      f.setPixelSize(f.pixelSize() - 1);
    p.setFont(f);
    p.setPen(QColor(primary ? "#ffffff" : "#a1f2cf"));
    p.drawText(left + pad, 65 + offset,
               QFontMetrics(f).elidedText(text, Qt::ElideRight, space));
    if (primary && scoped) {
      f.setPixelSize(13);
      f.setWeight(QFont::Normal);
      p.setFont(f);
      p.setPen(QColor("#c1e6d9"));
      p.drawText(left + pad, 89,
                 p.fontMetrics().elidedText(comparison, Qt::ElideRight, space));
    }
    if (left) {
      p.setPen(QColor(255, 255, 255, 50));
      p.drawLine(left, 20, left, height() - 20);
    }
  };
  int a = width() * (scoped ? 42 : 36) / 100;
  int b = (width() + a) / 2;
  draw(0, a, title, m_total, true);
  draw(a, b, "Куплено", m_paid, false);
  draw(b, width(), "Осталось", m_total - m_paid, false);
  setToolTip(title + " " + money(m_total, m_dollars) + " · Куплено " +
             money(m_paid, m_dollars) + " · Осталось " +
             money(m_total - m_paid, m_dollars) + (scoped ? "\n" + comparison : QString()));
}
