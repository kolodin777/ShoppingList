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
  auto body = new QWidget(&w);
  w.setCentralWidget(body);
  auto layout = new QVBoxLayout(body);
  auto search = new QLineEdit;
  search->setPlaceholderText("Поиск товаров");
  layout->addWidget(search);
  auto table = new QTableView;
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  layout->addWidget(table);

w.show();return app.exec();}
