#include "windows/mainwindow.h"
#include <QtSql>
#include <QtWidgets>

int main(int argc, char **argv) {
  QApplication app(argc, argv);
  const bool receiver = app.arguments().contains("--second");
  QTemporaryDir root;
  if (!root.isValid() || !app.arguments().contains("--demo"))
    return 1;
  QString folder = receiver ? app.arguments().last() : root.path();
  QProcess child;
  if (!receiver) {
    child.start(app.applicationFilePath(),
                QStringList{"--demo", "--second", folder});
    if (!child.waitForStarted())
      return 2;
  }
  bool sent = false, accepted = false;
  QTimer timer;
  QObject::connect(&timer, &QTimer::timeout, &app, [&] {
    auto modal = QApplication::activeModalWidget();
    if (receiver) {
      if (auto prompt = qobject_cast<QMessageBox *>(modal);
          prompt && !accepted && prompt->button(QMessageBox::Yes)) {
        accepted = true;
        prompt->button(QMessageBox::Yes)->click();
        return;
      }
      if (accepted && !modal) {
        QSqlQuery check("SELECT count(*),sum(amount),sum(amount*bought) FROM "
                        "shopping_summary");
        if (check.next() && check.value(0).toInt() == 4 &&
            check.value(1).toInt() == 81430 && check.value(2).toInt() == 30970)
          app.exit(0);
      }
    } else {
      if (!sent && modal) {
        auto button = modal->findChild<QPushButton *>("sendList");
        if (button && button->isEnabled()) {
          sent = true;
          button->click();
        }
      }
      if (child.state() == QProcess::NotRunning)
        app.exit(sent && child.exitStatus() == QProcess::NormalExit &&
                         child.exitCode() == 0
                     ? 0
                     : 3);
    }
  });
  timer.start(100);
  QTimer::singleShot(15000, &app, [&] { app.exit(4); });
  return runWindow(app, folder);
}
