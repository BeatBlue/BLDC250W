#ifndef DASHPAGE_H
#define DASHPAGE_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QTimer>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include "vescinterface.h"
#include "scopeplot.h"

class MetricCard : public QFrame
{
    Q_OBJECT
public:
    explicit MetricCard(const QString &title, const QString &unit,
                        const QColor &valColor = QColor(0, 229, 255),
                        QWidget *parent = nullptr);

    void setValue(double val, int decimals = 1);
    void setValueStr(const QString &str);

private:
    QLabel *m_lblTitle;
    QLabel *m_lblValue;
    QLabel *m_lblUnit;
};

class DashPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashPage(VescInterface *vesc, QWidget *parent = nullptr);
    ~DashPage();

private slots:
    void onValues(MC_VALUES v, unsigned int mask);
    void onTick();
    void onRecToggled(bool on);
    void onOpenFolder();
    void onChooseFolder();
    void onDemoToggled(bool on);

private:
    void setupUi();
    void updateStatusBadge();
    void logRow(const MC_VALUES &v, double p_in, double p_out, double p_loss, double eff);
    void finishLogSummary();
    MC_VALUES generateDemoValues();

    VescInterface *m_vesc;
    QTimer *m_pollTimer;

    // Header widgets
    QLabel *m_lblStatusBadge;
    QLabel *m_lblHealth;
    QPushButton *m_btnDemo;

    // Metric cards
    MetricCard *m_cardVIn;
    MetricCard *m_cardIIn;
    MetricCard *m_cardIMotor;
    MetricCard *m_cardPIn;
    MetricCard *m_cardPOut;
    MetricCard *m_cardEff;

    // Realtime plots
    ScopePlot *m_plotPower;
    ScopePlot *m_plotEff;
    ScopePlot *m_plotCurrent;

    // Secondary widgets
    QLabel *m_lblRpm;
    QLabel *m_lblDuty;
    QLabel *m_lblTempMos;
    QLabel *m_lblTempMotor;
    QLabel *m_lblEVao;
    QLabel *m_lblERa;
    QLabel *m_lblEffAvg;

    // Bottom log bar
    QPushButton *m_btnRecord;
    QPushButton *m_btnOpenFolder;
    QPushButton *m_btnChooseFolder;
    QLabel *m_lblLogDir;

    // State & telemetry
    bool m_demoMode;
    bool m_recording;
    QString m_logDir;
    QString m_currentCsvPath;
    QFile m_logFile;
    QTextStream m_logStream;

    QDateTime m_recStartTime;
    qint64 m_recSampleCount;
    double m_maxPIn;
    double m_maxPOut;
    double m_energyInWh;
    double m_energyOutWh;

    qint64 m_lastValuesTimestamp;
    int m_samplesSinceSec;
    double m_currentHz;
    qint64 m_lastHzCalcTime;

    // Demo simulation state
    double m_demoTime;
    double m_demoThrottle;
};

#endif // DASHPAGE_H
