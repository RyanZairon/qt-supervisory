#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "plotter.h"

const int NUM_AMOSTRAS = 20;

MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent), ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    socket = new QTcpSocket(this);
    timer = new QTimer(this);

    ui->listWidgetMachines->setSelectionMode(QAbstractItemView::MultiSelection);

    ui->pushButtonDisconnect->setEnabled(false);
    ui->pushButtonUpdate->setEnabled(false);
    ui->pushButtonStart->setEnabled(false);
    ui->pushButtonStop->setEnabled(false);

    connect(ui->pushButtonConnect, &QPushButton::clicked, this, &MainWindow::tcpConnect);
    connect(ui->pushButtonDisconnect, &QPushButton::clicked, this, &MainWindow::tcpDisconnect);
    connect(ui->pushButtonUpdate, &QPushButton::clicked, this, &MainWindow::updateList);
    connect(ui->pushButtonStart, &QPushButton::clicked, this, &MainWindow::startGet);
    connect(ui->pushButtonStop, &QPushButton::clicked, this, &MainWindow::stopGet);
    connect(timer, &QTimer::timeout, this, &MainWindow::getData);

    connect(ui->horizontalSliderTiming, &QSlider::valueChanged, this,
            [this](int v) {
                ui->labelTiming->setText(QString::number(v));
                if (timer->isActive())
                    timer->setInterval(v * 1000);
            });
}

QStringList MainWindow::sendCommand(const QString &cmd)
{
    QStringList lines;
    if (socket->state() != QAbstractSocket::ConnectedState)
        return lines;

    socket->readAll();
    socket->write((cmd + "\r\n").toUtf8());
    socket->waitForBytesWritten(1000);

    QByteArray buffer;
    if (socket->waitForReadyRead(500)) {
        buffer += socket->readAll();
        while (socket->waitForReadyRead(50))
            buffer += socket->readAll();
    }

    const QStringList all = QString::fromUtf8(buffer).split('\n');
    for (const QString &l : all) {
        QString t = l.trimmed();
        if (!t.isEmpty())
            lines << t;
    }
    return lines;
}

void MainWindow::tcpConnect()
{
    stopGet();
    socket->abort();

    QString ip = ui->lineEditIP->text();
    socket->connectToHost(ip, 1234);

    if (socket->waitForConnected(3000)) {
        ui->statusBar->showMessage("Conectado a " + ip, 3000);
        ui->pushButtonConnect->setEnabled(false);
        ui->pushButtonDisconnect->setEnabled(true);
        ui->pushButtonUpdate->setEnabled(true);
        ui->pushButtonStart->setEnabled(true);
        updateList();
    } else {
        ui->statusBar->showMessage("Falha ao conectar a " + ip, 3000);
    }
}

void MainWindow::tcpDisconnect()
{
    stopGet();
    socket->disconnectFromHost();
    ui->listWidgetMachines->clear();
    ui->widgetPlot->clear();
    ui->widgetPlot2->clear();

    ui->pushButtonConnect->setEnabled(true);
    ui->pushButtonDisconnect->setEnabled(false);
    ui->pushButtonUpdate->setEnabled(false);
    ui->pushButtonStart->setEnabled(false);
    ui->statusBar->showMessage("Desconectado", 3000);
}

void MainWindow::updateList()
{
    QStringList previous;
    for (QListWidgetItem *it : ui->listWidgetMachines->selectedItems())
        previous << it->text();

    QStringList machines = sendCommand("list");

    ui->listWidgetMachines->clear();
    ui->listWidgetMachines->addItems(machines);

    bool any = false;
    for (int i = 0; i < ui->listWidgetMachines->count(); i++) {
        QListWidgetItem *it = ui->listWidgetMachines->item(i);
        if (previous.contains(it->text())) {
            it->setSelected(true);
            any = true;
        }
    }
    if (!any) {
        for (int i = 0; i < qMin(2, ui->listWidgetMachines->count()); i++)
            ui->listWidgetMachines->item(i)->setSelected(true);
    }
}

void MainWindow::startGet()
{
    if (ui->listWidgetMachines->selectedItems().isEmpty()) {
        ui->statusBar->showMessage("Selecione uma ou duas máquinas na lista.", 3000);
        return;
    }
    timer->start(ui->horizontalSliderTiming->value() * 1000);
    ui->pushButtonStart->setEnabled(false);
    ui->pushButtonStop->setEnabled(true);
    getData();
}

void MainWindow::stopGet()
{
    timer->stop();
    ui->pushButtonStop->setEnabled(false);
    ui->pushButtonStart->setEnabled(
        socket->state() == QAbstractSocket::ConnectedState);
}

void MainWindow::getData()
{
    QStringList ips;
    for (int i = 0; i < ui->listWidgetMachines->count(); i++) {
        QListWidgetItem *it = ui->listWidgetMachines->item(i);
        if (it->isSelected())
            ips << it->text();
    }

    if (ips.size() > 0) plotMachine(ips.at(0), ui->widgetPlot);
    else                ui->widgetPlot->clear();

    if (ips.size() > 1) plotMachine(ips.at(1), ui->widgetPlot2);
    else                ui->widgetPlot2->clear();
}

void MainWindow::plotMachine(const QString &ip, Plotter *plot)
{
    QStringList lines = sendCommand("get " + ip + " " +
                                    QString::number(NUM_AMOSTRAS));

    QVector<double> xs, ys;
    for (const QString &line : lines) {
        QStringList parts = line.split(' ');
        if (parts.size() == 2) {
            bool ok1, ok2;
            double t = parts.at(0).toDouble(&ok1);
            double v = parts.at(1).toDouble(&ok2);
            if (ok1 && ok2) {
                xs.append(t);
                ys.append(v);
            }
        }
    }
    plot->setData(xs, ys);
}

MainWindow::~MainWindow()
{
    delete ui;
}
