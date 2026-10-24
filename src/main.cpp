#include <QtWidgets>
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  QMainWindow w;
  w.setWindowTitle("Список покупок");
  w.resize(880, 620);
  auto menu = w.menuBar()->addMenu("Список");
  w.menuBar()->addMenu("Вид");w.menuBar()->addMenu("Данные");auto bar = w.addToolBar("Действия");
  bar->addAction(menu->addAction("Добавить"));
  auto clock = new QLabel(&w);
  w.statusBar()->addPermanentWidget(clock);
  QTimer timer;
  QObject::connect(&timer, &QTimer::timeout, [=] {
    clock->setText(QTime::currentTime().toString("HH:mm"));
  });
  timer.start(1000);

w.show();return app.exec();}
