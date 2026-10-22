#include <QtWidgets>
int main(int argc, char **argv) {
  QApplication app(argc, argv);
  QMainWindow w;
  w.setWindowTitle("Список покупок");
  w.resize(880, 620);

w.show();return app.exec();}
