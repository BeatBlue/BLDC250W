#ifndef SCOPEPLOT_H
#define SCOPEPLOT_H

#include <QWidget>
#include <QColor>
#include <QString>
#include <QVector>
#include <QPainter>
#include <QPaintEvent>

class ScopePlot : public QWidget
{
    Q_OBJECT
public:
    explicit ScopePlot(const QString &title, const QString &unit = "", QWidget *parent = nullptr);

    void setTraces(const QString &name1, const QColor &color1,
                   const QString &name2 = QString(), const QColor &color2 = QColor());
    void addData(double v1, double v2 = 0.0);
    void setFixedRange(bool fixed, double minVal = 0.0, double maxVal = 100.0);
    void clear();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString m_title;
    QString m_unit;

    QString m_name1;
    QColor m_color1;
    QVector<double> m_data1;

    bool m_hasTrace2;
    QString m_name2;
    QColor m_color2;
    QVector<double> m_data2;

    bool m_fixedRange;
    double m_fixedMin;
    double m_fixedMax;

    int m_maxPoints;
    double m_lastV1;
    double m_lastV2;
};

#endif // SCOPEPLOT_H
