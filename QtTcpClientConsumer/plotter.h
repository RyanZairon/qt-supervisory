#ifndef PLOTTER_H
#define PLOTTER_H

#include <QWidget>
#include <QVector>

class Plotter : public QWidget
{
    Q_OBJECT
public:
    explicit Plotter(QWidget *parent = nullptr);
    void setData(const QVector<double> &x, const QVector<double> &y);
    void clear();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QVector<double> xs, ys;   // xs = tempo em ms, ys = valor
};

#endif // PLOTTER_H
