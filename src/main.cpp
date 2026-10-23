#include <QtWidgets>
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  QMainWindow w;
  w.setWindowTitle("Список покупок");
  w.resize(880, 620);
  auto menu = w.menuBar()->addMenu("Список");
  w.menuBar()->addMenu("Вид");w.menuBar()->addMenu("Данные");auto bar = w.addToolBar("Действия");
  bar->addAction(menu->addAction("Добавить"));

w.show();return app.exec();}
