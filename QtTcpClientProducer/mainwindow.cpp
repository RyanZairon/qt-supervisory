#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QDateTime>
#include <QRandomGenerator>

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    socket = new QTcpSocket(this);
    timer = new QTimer(this);

    // estado inicial: só pode conectar
    ui->pushButtonStart->setEnabled(false);
    ui->pushButtonStop->setEnabled(false);

    connect(ui->pushButtonConnect, &QPushButton::clicked,
            this, &MainWindow::tcpConnect);
    connect(ui->pushButtonStart, &QPushButton::clicked,
            this, &MainWindow::startSending);
    connect(ui->pushButtonStop, &QPushButton::clicked,
            this, &MainWindow::stopSending);
    connect(timer, &QTimer::timeout,
            this, &MainWindow::putData);
}

void MainWindow::tcpConnect()
{
    // se já havia conexão, fecha antes de reconectar
    stopSending();
    socket->abort();

    QString ip = ui->lineEditIP->text();
    socket->connectToHost(ip, 1234);

    if (socket->waitForConnected(3000)) {
        ui->textEditLog->append("Conectado a " + ip);
        ui->pushButtonStart->setEnabled(true);
    } else {
        ui->textEditLog->append("Falha ao conectar a " + ip);
        ui->pushButtonStart->setEnabled(false);
    }
}

void MainWindow::startSending()
{
    int min = ui->spinBoxMin->value();
    int max = ui->spinBoxMax->value();
    if (min > max) {
        ui->textEditLog->append("Erro: o mínimo é maior que o máximo.");
        return;
    }

    timer->start(ui->spinBoxInterval->value() * 1000);
    ui->pushButtonStart->setEnabled(false);
    ui->pushButtonStop->setEnabled(true);
    ui->textEditLog->append("Envio iniciado.");
}

void MainWindow::stopSending()
{
    if (!timer->isActive())
        return;

    timer->stop();
    ui->pushButtonStop->setEnabled(false);
    ui->pushButtonStart->setEnabled(
        socket->state() == QAbstractSocket::ConnectedState);
    ui->textEditLog->append("Envio parado.");
}

void MainWindow::putData()
{
    if (socket->state() != QAbstractSocket::ConnectedState) {
        ui->textEditLog->append("Conexão perdida.");
        stopSending();
        return;
    }

    int min = ui->spinBoxMin->value();
    int max = ui->spinBoxMax->value();

    qint64 msecdate = QDateTime::currentDateTime().toMSecsSinceEpoch();
    double valor = min + (max - min) * QRandomGenerator::global()->generateDouble();

    QString str = "set " + QString::number(msecdate) + " " +
                  QString::number(valor, 'f', 2) + "\r\n";

    socket->write(str.toStdString().c_str());
    socket->waitForBytesWritten(3000);

    ui->textEditLog->append(str.trimmed());
}

MainWindow::~MainWindow()
{
    delete ui;
}
