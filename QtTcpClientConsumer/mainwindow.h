#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTcpSocket>
#include <QTimer>
#include <QStringList>
#include <QDebug>

namespace Ui {
class MainWindow;
}

class Plotter;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

public slots:
    void tcpConnect();
    void tcpDisconnect();
    void updateList();
    void startGet();
    void stopGet();
    void getData();

private:
    QStringList sendCommand(const QString &cmd);
    void plotMachine(const QString &ip, Plotter *plot);

    Ui::MainWindow *ui;
    QTcpSocket *socket;
    QTimer *timer;
};

#endif // MAINWINDOW_H
