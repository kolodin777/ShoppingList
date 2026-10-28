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
QFormLayout form;QLineEdit name,category;QSpinBox count;count.setMinimum(1);form.addRow("Товар",&name);form.addRow("Категория",&category);form.addRow("Количество",&count);QPushButton add("Добавить");form.addRow(&add);layout->insertLayout(0,&form);QStandardItemModel model;model.setHorizontalHeaderLabels({"Товар","Категория","Количество"});table->setModel(&model);auto insert=[&](QString n,QString c,int q){model.appendRow({new QStandardItem(n),new QStandardItem(c),new QStandardItem(QString::number(q))});};
insert("Молоко","Молочные продукты",1);
insert("Кефир","Молочные продукты",2);
insert("Яблоки","Фрукты",3);
insert("Бананы","Фрукты",1);
insert("Хлеб","Выпечка",2);
insert("Булочки","Выпечка",3);

w.show();return app.exec();}
