#include "dashpage.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QDir>
#include <QStandardPaths>
#include <QFileDialog>
#include <QDesktopServices>
#include <QUrl>
#include <QFontDatabase>
#include <cmath>

// -------------------------------------------------------------
// MetricCard
// -------------------------------------------------------------
MetricCard::MetricCard(const QString &title, const QString &unit,
                       const QColor &valColor, QWidget *parent)
    : QFrame(parent)
{
    setObjectName("panel");
    setStyleSheet("QFrame#panel { background: rgb(14,20,28); border: 1px solid rgb(34,46,60); border-radius: 12px; }");
    setMinimumHeight(100);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(4);

    m_lblTitle = new QLabel(title.toUpper(), this);
    QFont tf = font();
    tf.setPointSize(8);
    tf.setBold(true);
    tf.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    m_lblTitle->setFont(tf);
    m_lblTitle->setStyleSheet("color: #8aa0b8; background: transparent;");

    QHBoxLayout *valRow = new QHBoxLayout;
    valRow->setSpacing(6);

    m_lblValue = new QLabel("0.0", this);
    QFont vf("Consolas");
    if (!QFontDatabase().families().contains("Consolas")) {
        vf = font();
    }
    vf.setPointSize(22);
    vf.setBold(true);
    m_lblValue->setFont(vf);
    m_lblValue->setStyleSheet(QString("color: %1; background: transparent;").arg(valColor.name()));

    m_lblUnit = new QLabel(unit, this);
    QFont uf = font();
    uf.setPointSize(10);
    uf.setBold(false);
    m_lblUnit->setFont(uf);
    m_lblUnit->setStyleSheet("color: #8aa0b8; background: transparent; padding-top: 10px;");
    m_lblUnit->setAlignment(Qt::AlignBottom);

    valRow->addWidget(m_lblValue);
    valRow->addWidget(m_lblUnit);
    valRow->addStretch();

    layout->addWidget(m_lblTitle);
    layout->addLayout(valRow);
}

void MetricCard::setValue(double val, int decimals)
{
    m_lblValue->setText(QString::number(val, 'f', decimals));
}

void MetricCard::setValueStr(const QString &str)
{
    m_lblValue->setText(str);
}

// -------------------------------------------------------------
// DashPage
// -------------------------------------------------------------
DashPage::DashPage(VescInterface *vesc, QWidget *parent)
    : QWidget(parent),
      m_vesc(vesc),
      m_demoMode(false),
      m_recording(false),
      m_recSampleCount(0),
      m_maxPIn(0.0),
      m_maxPOut(0.0),
      m_energyInWh(0.0),
      m_energyOutWh(0.0),
      m_lastValuesTimestamp(0),
      m_samplesSinceSec(0),
      m_currentHz(0.0),
      m_lastHzCalcTime(0),
      m_demoTime(0.0),
      m_demoThrottle(0.0)
{
    // Default log directory in application dir / ESC_Logs
    m_logDir = QDir::current().filePath("ESC_Logs");
    QDir().mkpath(m_logDir);

    setupUi();

    if (m_vesc) {
        connect(m_vesc->commands(), SIGNAL(valuesReceived(MC_VALUES,unsigned int)),
                this, SLOT(onValues(MC_VALUES,unsigned int)));
    }

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(50); // 20 Hz
    connect(m_pollTimer, &QTimer::timeout, this, &DashPage::onTick);
    m_pollTimer->start();
}

DashPage::~DashPage()
{
    if (m_recording) {
        onRecToggled(false);
    }
}

void DashPage::setupUi()
{
    setStyleSheet("background: rgb(10, 14, 20); color: #d0d8e0;");

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 12, 16, 12);
    mainLayout->setSpacing(12);

    // ---------------------------------------------------------
    // 1. TOP HEADER
    // ---------------------------------------------------------
    QHBoxLayout *headerLayout = new QHBoxLayout;
    headerLayout->setSpacing(16);

    // Left: Title & Subtitle
    QVBoxLayout *titleLayout = new QVBoxLayout;
    titleLayout->setSpacing(2);

    QLabel *lblTitle = new QLabel("ESC MONITOR", this);
    QFont tf = font();
    tf.setPointSize(16);
    tf.setBold(true);
    lblTitle->setFont(tf);
    lblTitle->setStyleSheet("color: #ffffff; letter-spacing: 1.5px; background: transparent;");

    QLabel *lblSub = new QLabel("EFFICIENCY TELEMETRY  •  READ-ONLY", this);
    QFont sf = font();
    sf.setPointSize(8);
    sf.setBold(true);
    lblSub->setFont(sf);
    lblSub->setStyleSheet("color: #00e5ff; letter-spacing: 2px; background: transparent;");

    titleLayout->addWidget(lblTitle);
    titleLayout->addWidget(lblSub);

    // Center: Authors / Credits
    QVBoxLayout *authorsLayout = new QVBoxLayout;
    authorsLayout->setSpacing(2);
    authorsLayout->setAlignment(Qt::AlignCenter);

    QLabel *lblAuth1 = new QLabel("Nguyễn Thành Đô - 22722501", this);
    QLabel *lblAuth2 = new QLabel("Lê Thành Được - 22726351", this);
    lblAuth1->setStyleSheet("color: #7b92a8; font-size: 11px; font-weight: 500; background: transparent;");
    lblAuth2->setStyleSheet("color: #7b92a8; font-size: 11px; font-weight: 500; background: transparent;");
    lblAuth1->setAlignment(Qt::AlignCenter);
    lblAuth2->setAlignment(Qt::AlignCenter);

    authorsLayout->addWidget(lblAuth1);
    authorsLayout->addWidget(lblAuth2);

    // Right: Status Badges & DEMO button
    QHBoxLayout *statusLayout = new QHBoxLayout;
    statusLayout->setSpacing(10);
    statusLayout->setAlignment(Qt::AlignRight);

    m_lblStatusBadge = new QLabel("ĐANG TÌM ESC...", this);
    m_lblStatusBadge->setStyleSheet("color: #ffb74d; background: rgba(255,183,77,28); border: 1px solid rgba(255,183,77,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");

    m_lblHealth = new QLabel("●  CHƯA CÓ DỮ LIỆU", this);
    m_lblHealth->setStyleSheet("color: #8aa0b8; background: transparent; font-size: 11px;");

    m_btnDemo = new QPushButton("DEMO", this);
    m_btnDemo->setCheckable(true);
    m_btnDemo->setStyleSheet(
        "QPushButton { background: transparent; color: #8aa0b8; border: 1px solid #2a3b4d; border-radius: 6px; padding: 6px 14px; font-weight: bold; }"
        "QPushButton:hover { border-color: #00e5ff; color: #00e5ff; }"
        "QPushButton:checked { background: #00e5ff; color: #06121a; border-color: #00e5ff; }"
    );
    connect(m_btnDemo, &QPushButton::toggled, this, &DashPage::onDemoToggled);

    statusLayout->addWidget(m_lblHealth);
    statusLayout->addWidget(m_lblStatusBadge);
    statusLayout->addWidget(m_btnDemo);

    headerLayout->addLayout(titleLayout);
    headerLayout->addStretch(1);
    headerLayout->addLayout(authorsLayout);
    headerLayout->addStretch(1);
    headerLayout->addLayout(statusLayout);

    mainLayout->addLayout(headerLayout);

    // ---------------------------------------------------------
    // 2. PRIMARY 6 METRIC CARDS
    // ---------------------------------------------------------
    QGridLayout *cardsGrid = new QGridLayout;
    cardsGrid->setSpacing(10);

    m_cardVIn     = new MetricCard("Áp Pin", "V", QColor(0, 229, 255), this);
    m_cardIIn     = new MetricCard("Dòng Pin", "A", QColor(0, 229, 255), this);
    m_cardIMotor  = new MetricCard("Dòng Pha", "A", QColor(255, 145, 0), this);
    m_cardPIn     = new MetricCard("P Vào (Pin)", "W", QColor(0, 229, 255), this);
    m_cardPOut    = new MetricCard("P Ra (Motor)", "W", QColor(255, 145, 0), this);
    m_cardEff     = new MetricCard("Hiệu Suất", "%", QColor(0, 230, 118), this);

    cardsGrid->addWidget(m_cardVIn,    0, 0);
    cardsGrid->addWidget(m_cardIIn,    0, 1);
    cardsGrid->addWidget(m_cardIMotor, 0, 2);
    cardsGrid->addWidget(m_cardPIn,    0, 3);
    cardsGrid->addWidget(m_cardPOut,   0, 4);
    cardsGrid->addWidget(m_cardEff,    0, 5);

    mainLayout->addLayout(cardsGrid);

    // ---------------------------------------------------------
    // 3. MIDDLE ROW: 3 REALTIME SCOPE PLOTS
    // ---------------------------------------------------------
    QHBoxLayout *plotsLayout = new QHBoxLayout;
    plotsLayout->setSpacing(10);

    m_plotPower = new ScopePlot("CÔNG SUẤT VÀO / RA", "W", this);
    m_plotPower->setTraces("VÀO", QColor(0, 229, 255), "RA", QColor(255, 145, 0));

    m_plotEff = new ScopePlot("HIỆU SUẤT ESC  (P RA / P VÀO)", "%", this);
    m_plotEff->setTraces("η", QColor(0, 230, 118));
    m_plotEff->setFixedRange(true, 0.0, 100.0);

    m_plotCurrent = new ScopePlot("DÒNG ĐIỆN", "A", this);
    m_plotCurrent->setTraces("PIN", QColor(0, 229, 255), "PHA", QColor(255, 82, 82));

    plotsLayout->addWidget(m_plotPower, 1);
    plotsLayout->addWidget(m_plotEff, 1);
    plotsLayout->addWidget(m_plotCurrent, 1);

    mainLayout->addLayout(plotsLayout, 1);

    // ---------------------------------------------------------
    // 4. SECONDARY ROW: SPEED, TEMPS, ENERGY
    // ---------------------------------------------------------
    QHBoxLayout *secLayout = new QHBoxLayout;
    secLayout->setSpacing(10);

    // Panel 1: TỐC ĐỘ (RPM & DUTY)
    QFrame *panelSpeed = new QFrame(this);
    panelSpeed->setObjectName("panel");
    panelSpeed->setStyleSheet("QFrame#panel { background: rgb(14,20,28); border: 1px solid rgb(34,46,60); border-radius: 12px; }");
    QVBoxLayout *pSpeedLayout = new QVBoxLayout(panelSpeed);
    pSpeedLayout->setContentsMargins(14, 10, 14, 10);
    pSpeedLayout->setSpacing(4);

    QLabel *lblSpeedTitle = new QLabel("TỐC ĐỘ", panelSpeed);
    lblSpeedTitle->setStyleSheet("color: #8aa0b8; font-weight: bold; font-size: 11px; background: transparent;");

    QHBoxLayout *speedRow = new QHBoxLayout;
    m_lblRpm = new QLabel("0 RPM", panelSpeed);
    m_lblDuty = new QLabel("DUTY: 0.0 %", panelSpeed);
    m_lblRpm->setStyleSheet("color: #e0e6ed; font-size: 14px; font-weight: bold; background: transparent;");
    m_lblDuty->setStyleSheet("color: #00e5ff; font-size: 13px; font-weight: 500; background: transparent;");
    speedRow->addWidget(m_lblRpm);
    speedRow->addStretch();
    speedRow->addWidget(m_lblDuty);

    pSpeedLayout->addWidget(lblSpeedTitle);
    pSpeedLayout->addLayout(speedRow);

    // Panel 2: NHIỆT ĐỘ
    QFrame *panelTemp = new QFrame(this);
    panelTemp->setObjectName("panel");
    panelTemp->setStyleSheet("QFrame#panel { background: rgb(14,20,28); border: 1px solid rgb(34,46,60); border-radius: 12px; }");
    QVBoxLayout *pTempLayout = new QVBoxLayout(panelTemp);
    pTempLayout->setContentsMargins(14, 10, 14, 10);
    pTempLayout->setSpacing(4);

    QLabel *lblTempTitle = new QLabel("NHIỆT ĐỘ", panelTemp);
    lblTempTitle->setStyleSheet("color: #8aa0b8; font-weight: bold; font-size: 11px; background: transparent;");

    QHBoxLayout *tempRow = new QHBoxLayout;
    m_lblTempMos = new QLabel("FET: 0.0 °C", panelTemp);
    m_lblTempMotor = new QLabel("MOTOR: 0.0 °C", panelTemp);
    m_lblTempMos->setStyleSheet("color: #ffb74d; font-size: 13px; font-weight: bold; background: transparent;");
    m_lblTempMotor->setStyleSheet("color: #ff8a65; font-size: 13px; font-weight: bold; background: transparent;");
    tempRow->addWidget(m_lblTempMos);
    tempRow->addStretch();
    tempRow->addWidget(m_lblTempMotor);

    pTempLayout->addWidget(lblTempTitle);
    pTempLayout->addLayout(tempRow);

    // Panel 3: NĂNG LƯỢNG & HIỆU SUẤT TRUNG BÌNH
    QFrame *panelEnergy = new QFrame(this);
    panelEnergy->setObjectName("panel");
    panelEnergy->setStyleSheet("QFrame#panel { background: rgb(14,20,28); border: 1px solid rgb(34,46,60); border-radius: 12px; }");
    QVBoxLayout *pEnergyLayout = new QVBoxLayout(panelEnergy);
    pEnergyLayout->setContentsMargins(14, 10, 14, 10);
    pEnergyLayout->setSpacing(4);

    QLabel *lblEnergyTitle = new QLabel("NĂNG LƯỢNG & HIỆU SUẤT TRUNG BÌNH", panelEnergy);
    lblEnergyTitle->setStyleSheet("color: #8aa0b8; font-weight: bold; font-size: 11px; background: transparent;");

    QHBoxLayout *energyRow = new QHBoxLayout;
    m_lblEVao = new QLabel("E VÀO: 0.0 Wh", panelEnergy);
    m_lblERa = new QLabel("E RA: 0.0 Wh", panelEnergy);
    m_lblEffAvg = new QLabel("η TB: 0.0 %", panelEnergy);
    m_lblEVao->setStyleSheet("color: #8aa0b8; font-size: 12px; font-weight: 500; background: transparent;");
    m_lblERa->setStyleSheet("color: #8aa0b8; font-size: 12px; font-weight: 500; background: transparent;");
    m_lblEffAvg->setStyleSheet("color: #00e676; font-size: 13px; font-weight: bold; background: transparent;");
    energyRow->addWidget(m_lblEVao);
    energyRow->addSpacing(10);
    energyRow->addWidget(m_lblERa);
    energyRow->addStretch();
    energyRow->addWidget(m_lblEffAvg);

    pEnergyLayout->addWidget(lblEnergyTitle);
    pEnergyLayout->addLayout(energyRow);

    secLayout->addWidget(panelSpeed, 1);
    secLayout->addWidget(panelTemp, 1);
    secLayout->addWidget(panelEnergy, 1);

    mainLayout->addLayout(secLayout);

    // ---------------------------------------------------------
    // 5. BOTTOM LOG BAR
    // ---------------------------------------------------------
    QHBoxLayout *logLayout = new QHBoxLayout;
    logLayout->setSpacing(10);

    m_btnRecord = new QPushButton("●  GHI LOG", this);
    m_btnRecord->setCheckable(true);
    m_btnRecord->setStyleSheet(
        "QPushButton { background: transparent; color: #8aa0b8; border: 1px solid #2a3b4d; border-radius: 6px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:hover { border-color: #00e5ff; color: #00e5ff; }"
        "QPushButton:checked { background: #ff5252; color: #1a0606; border-color: #ff5252; }"
    );
    connect(m_btnRecord, &QPushButton::toggled, this, &DashPage::onRecToggled);

    m_btnOpenFolder = new QPushButton("MỞ THƯ MỤC", this);
    m_btnOpenFolder->setStyleSheet(
        "QPushButton { background: transparent; color: #8aa0b8; border: 1px solid #2a3b4d; border-radius: 6px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:hover { border-color: #00e5ff; color: #00e5ff; }"
    );
    connect(m_btnOpenFolder, &QPushButton::clicked, this, &DashPage::onOpenFolder);

    m_btnChooseFolder = new QPushButton("ĐỔI NƠI LƯU", this);
    m_btnChooseFolder->setStyleSheet(
        "QPushButton { background: transparent; color: #8aa0b8; border: 1px solid #2a3b4d; border-radius: 6px; padding: 8px 16px; font-weight: bold; }"
        "QPushButton:hover { border-color: #00e5ff; color: #00e5ff; }"
    );
    connect(m_btnChooseFolder, &QPushButton::clicked, this, &DashPage::onChooseFolder);

    m_lblLogDir = new QLabel(QString("Thư mục log: %1").arg(m_logDir), this);
    m_lblLogDir->setStyleSheet("color: #607d8b; font-size: 11px; background: transparent;");

    logLayout->addWidget(m_btnRecord);
    logLayout->addWidget(m_btnOpenFolder);
    logLayout->addWidget(m_btnChooseFolder);
    logLayout->addWidget(m_lblLogDir);
    logLayout->addStretch();

    mainLayout->addLayout(logLayout);
}

void DashPage::onDemoToggled(bool on)
{
    m_demoMode = on;
    updateStatusBadge();
}

void DashPage::onOpenFolder()
{
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_logDir));
}

void DashPage::onChooseFolder()
{
    QString dir = QFileDialog::getExistingDirectory(this, "Chọn thư mục lưu file log", m_logDir);
    if (!dir.isEmpty()) {
        m_logDir = dir;
        m_lblLogDir->setText(QString("Thư mục log: %1").arg(m_logDir));
    }
}

void DashPage::onRecToggled(bool on)
{
    m_recording = on;

    if (m_recording) {
        m_recStartTime = QDateTime::currentDateTime();
        m_recSampleCount = 0;
        m_maxPIn = 0.0;
        m_maxPOut = 0.0;
        m_energyInWh = 0.0;
        m_energyOutWh = 0.0;

        QString prefix = m_demoMode ? "demo_" : "esc_log_";
        QString timeStr = m_recStartTime.toString("yyyyMMdd_HHmmss");
        m_currentCsvPath = QDir(m_logDir).filePath(prefix + timeStr + ".csv");

        m_logFile.setFileName(m_currentCsvPath);
        if (m_logFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            m_logStream.setDevice(&m_logFile);
            m_logStream << "time_s,timestamp,v_in_V,i_in_A,i_motor_A,id_A,iq_A,vd_V,vq_V,p_in_W,p_out_W,p_loss_W,eff_pct,erpm,duty_pct,temp_fet_C,temp_motor_C,wh_used,ah_used,fault_code\n";
            m_btnRecord->setText("■  DỪNG GHI");
        } else {
            m_recording = false;
            m_btnRecord->setChecked(false);
            m_btnRecord->setText("●  GHI LOG");
        }
    } else {
        if (m_logFile.isOpen()) {
            m_logFile.close();
            finishLogSummary();
        }
        m_btnRecord->setText("●  GHI LOG");
    }
}

void DashPage::onTick()
{
    // Try auto-connecting to VESC if not connected and not in demo mode
    if (m_vesc && !m_demoMode) {
        if (m_vesc->isPortConnected()) {
            m_vesc->commands()->getValues();
        } else {
            // Trigger autoconnect attempt if disconnected
            static int scanTick = 0;
            if (++scanTick % 40 == 0) { // check every 2 seconds
                m_vesc->autoconnect();
            }
        }
    }

    if (m_demoMode) {
        MC_VALUES demoVals = generateDemoValues();
        onValues(demoVals, 0xFFFFFFFF);
    }

    updateStatusBadge();
}

void DashPage::onValues(MC_VALUES v, unsigned int mask)
{
    Q_UNUSED(mask);

    qint64 now = QDateTime::currentMSecsSinceEpoch();
    m_lastValuesTimestamp = now;

    // Sample rate calculation
    m_samplesSinceSec++;
    if (now - m_lastHzCalcTime >= 1000) {
        m_currentHz = (double)m_samplesSinceSec * 1000.0 / (double)(now - m_lastHzCalcTime);
        m_samplesSinceSec = 0;
        m_lastHzCalcTime = now;
    }

    // 1. Core Calculations
    double v_in = v.v_in;
    double i_in = v.current_in;
    double i_motor = v.current_motor;

    double p_in = v_in * i_in;
    if (p_in < 0.0) p_in = 0.0;

    // Output Power calculation:
    // P_ra = 1.5 * (Vd * Id + Vq * Iq) for FOC
    double p_out = 0.0;
    if (std::abs(v.vd) > 0.01 || std::abs(v.vq) > 0.01 || std::abs(v.id) > 0.01 || std::abs(v.iq) > 0.01) {
        p_out = 1.5 * (v.vd * v.id + v.vq * v.iq);
    } else {
        // Fallback estimate if Vd,Vq,Id,Iq are not reported
        p_out = v_in * i_motor * std::abs(v.duty_now);
    }
    if (p_out < 0.0) p_out = 0.0;
    if (p_out > p_in) p_out = p_in * 0.98; // clamp physically

    double p_loss = p_in - p_out;
    if (p_loss < 0.0) p_loss = 0.0;

    double eff_pct = 0.0;
    if (p_in > 1.0) {
        eff_pct = (p_out / p_in) * 100.0;
        eff_pct = qBound(0.0, eff_pct, 100.0);
    }

    // Energy integration (dt ~ 0.05s)
    double dt = 0.05;
    m_energyInWh += (p_in * dt) / 3600.0;
    m_energyOutWh += (p_out * dt) / 3600.0;
    double eff_avg = (m_energyInWh > 0.001) ? (m_energyOutWh / m_energyInWh * 100.0) : 0.0;

    // Track maximums
    if (p_in > m_maxPIn) m_maxPIn = p_in;
    if (p_out > m_maxPOut) m_maxPOut = p_out;

    // 2. Update Primary Metric Cards
    m_cardVIn->setValue(v_in, 1);
    m_cardIIn->setValue(i_in, 1);
    m_cardIMotor->setValue(i_motor, 1);
    m_cardPIn->setValue(p_in, 1);
    m_cardPOut->setValue(p_out, 1);
    m_cardEff->setValue(eff_pct, 1);

    // 3. Update Plots
    m_plotPower->addData(p_in, p_out);
    m_plotEff->addData(eff_pct);
    m_plotCurrent->addData(i_in, i_motor);

    // 4. Update Secondary Panels
    m_lblRpm->setText(QString("%1 RPM").arg((int)v.rpm));
    m_lblDuty->setText(QString("DUTY: %1 %").arg(v.duty_now * 100.0, 0, 'f', 1));
    m_lblTempMos->setText(QString("FET: %1 °C").arg(v.temp_mos, 0, 'f', 1));
    m_lblTempMotor->setText(QString("MOTOR: %1 °C").arg(v.temp_motor, 0, 'f', 1));
    m_lblEVao->setText(QString("E VÀO: %1 Wh").arg(m_energyInWh, 0, 'f', 2));
    m_lblERa->setText(QString("E RA: %1 Wh").arg(m_energyOutWh, 0, 'f', 2));
    m_lblEffAvg->setText(QString("η TB: %1 %").arg(eff_avg, 0, 'f', 1));

    // 5. Health status
    if (v.fault_code == FAULT_CODE_NONE) {
        m_lblHealth->setText("●  HOẠT ĐỘNG BÌNH THƯỜNG");
        m_lblHealth->setStyleSheet("color: #00e676; background: transparent; font-size: 11px;");
    } else {
        m_lblHealth->setText(QString("●  LỖI: %1").arg(v.fault_str));
        m_lblHealth->setStyleSheet("color: #ff5252; background: transparent; font-size: 11px; font-weight: bold;");
    }

    // 6. Logging
    if (m_recording) {
        logRow(v, p_in, p_out, p_loss, eff_pct);
        m_recSampleCount++;

        qint64 elapsedSec = m_recStartTime.secsTo(QDateTime::currentDateTime());
        int s = elapsedSec % 60;
        int m = (elapsedSec / 60) % 60;
        int h = elapsedSec / 3600;
        QString durStr = QString("%1:%2:%3")
                             .arg(h, 2, 10, QChar('0'))
                             .arg(m, 2, 10, QChar('0'))
                             .arg(s, 2, 10, QChar('0'));
        m_btnRecord->setText(QString("■  ĐANG GHI  %1\n%2 mẫu • %3 Hz")
                                 .arg(durStr)
                                 .arg(m_recSampleCount)
                                 .arg(m_currentHz, 0, 'f', 1));
    }
}

void DashPage::updateStatusBadge()
{
    qint64 now = QDateTime::currentMSecsSinceEpoch();
    bool isReceiving = (now - m_lastValuesTimestamp < 1500) && (m_lastValuesTimestamp > 0);

    if (m_demoMode) {
        m_lblStatusBadge->setText("CHẾ ĐỘ DEMO");
        m_lblStatusBadge->setStyleSheet("color: #00e5ff; background: rgba(0,229,255,28); border: 1px solid rgba(0,229,255,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");
    } else if (m_vesc && m_vesc->isPortConnected()) {
        if (isReceiving) {
            m_lblStatusBadge->setText(QString("ĐÃ KẾT NỐI  •  %1 Hz").arg(m_currentHz, 0, 'f', 1));
            m_lblStatusBadge->setStyleSheet("color: #00e676; background: rgba(0,230,118,28); border: 1px solid rgba(0,230,118,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");
        } else {
            m_lblStatusBadge->setText("ĐANG ĐỢI DỮ LIỆU");
            m_lblStatusBadge->setStyleSheet("color: #40c4ff; background: rgba(64,196,255,28); border: 1px solid rgba(64,196,255,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");
        }
    } else {
        if (m_lastValuesTimestamp > 0 && !isReceiving) {
            m_lblStatusBadge->setText("MẤT KẾT NỐI");
            m_lblStatusBadge->setStyleSheet("color: #ff5252; background: rgba(255,82,82,28); border: 1px solid rgba(255,82,82,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");
        } else {
            m_lblStatusBadge->setText("ĐANG TÌM ESC...");
            m_lblStatusBadge->setStyleSheet("color: #ffb74d; background: rgba(255,183,77,28); border: 1px solid rgba(255,183,77,110); border-radius: 8px; padding: 6px 14px; font-weight: bold; font-size: 11px;");
        }
    }
}

void DashPage::logRow(const MC_VALUES &v, double p_in, double p_out, double p_loss, double eff)
{
    if (!m_logFile.isOpen()) return;

    qint64 msecs = m_recStartTime.msecsTo(QDateTime::currentDateTime());
    double time_s = (double)msecs / 1000.0;
    QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");

    m_logStream << QString("%1,%2,%3,%4,%5,%6,%7,%8,%9,%10,%11,%12,%13,%14,%15,%16,%17,%18,%19,%20\n")
                       .arg(time_s, 0, 'f', 3)
                       .arg(ts)
                       .arg(v.v_in, 0, 'f', 2)
                       .arg(v.current_in, 0, 'f', 2)
                       .arg(v.current_motor, 0, 'f', 2)
                       .arg(v.id, 0, 'f', 2)
                       .arg(v.iq, 0, 'f', 2)
                       .arg(v.vd, 0, 'f', 2)
                       .arg(v.vq, 0, 'f', 2)
                       .arg(p_in, 0, 'f', 2)
                       .arg(p_out, 0, 'f', 2)
                       .arg(p_loss, 0, 'f', 2)
                       .arg(eff, 0, 'f', 2)
                       .arg(v.rpm, 0, 'f', 0)
                       .arg(v.duty_now * 100.0, 0, 'f', 2)
                       .arg(v.temp_mos, 0, 'f', 1)
                       .arg(v.temp_motor, 0, 'f', 1)
                       .arg(v.watt_hours, 0, 'f', 3)
                       .arg(v.amp_hours, 0, 'f', 3)
                       .arg((int)v.fault_code);
}

void DashPage::finishLogSummary()
{
    if (m_currentCsvPath.isEmpty()) return;

    QString summaryPath = m_currentCsvPath;
    summaryPath.replace(".csv", "_summary.txt");

    QFile sf(summaryPath);
    if (!sf.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&sf);
    out.setEncoding(QStringConverter::Utf8);

    qint64 durSec = m_recStartTime.secsTo(QDateTime::currentDateTime());
    double durMin = (double)durSec / 60.0;
    double avgHz = (durSec > 0) ? ((double)m_recSampleCount / (double)durSec) : 0.0;
    double lossWh = m_energyInWh - m_energyOutWh;
    if (lossWh < 0.0) lossWh = 0.0;
    double avgEff = (m_energyInWh > 0.001) ? ((m_energyOutWh / m_energyInWh) * 100.0) : 0.0;

    out << "TỔNG KẾT PHIÊN ĐO ESC\n";
    out << "=====================\n";
    out << QString("File dữ liệu          : %1\n").arg(QFileInfo(m_currentCsvPath).fileName());
    out << QString("Bắt đầu ghi           : %1\n").arg(m_recStartTime.toString("yyyy-MM-dd HH:mm:ss"));
    out << QString("Thời gian ghi         : %1 s (%2 min)\n").arg(durSec).arg(durMin, 0, 'f', 2);
    out << QString("Số mẫu                : %1\n").arg(m_recSampleCount);
    out << QString("Tần số lấy mẫu TB     : %1 Hz\n").arg(avgHz, 0, 'f', 1);
    out << QString("P vào cực đại         : %1 W\n").arg(m_maxPIn, 0, 'f', 1);
    out << QString("P ra cực đại          : %1 W\n").arg(m_maxPOut, 0, 'f', 1);
    out << QString("Năng lượng vào        : %1 Wh\n").arg(m_energyInWh, 0, 'f', 2);
    out << QString("Năng lượng ra         : %1 Wh\n").arg(m_energyOutWh, 0, 'f', 2);
    out << QString("Tổn hao (vào - ra)    : %1 Wh\n").arg(lossWh, 0, 'f', 2);
    out << QString("Hiệu suất TB (năng lượng): %1 %\n\n").arg(avgEff, 0, 'f', 1);
    out << "Phương pháp:\n";
    out << "  P_vao = V_in * I_in (nguồn DC)\n";
    out << "  P_ra  = 1.5 * (Vd*Id + Vq*Iq) (điện năng cấp cho motor, tính từ FOC)\n";
    out << "  Hiệu suất = E_ra / E_vao, chỉ tích phân khi P_vao > 0 (đang kéo tải)\n";

    sf.close();
}

MC_VALUES DashPage::generateDemoValues()
{
    m_demoTime += 0.05;

    // Simulate undulating throttle load cycle (period ~ 12s)
    double wave = 0.5 + 0.5 * std::sin(m_demoTime * 0.5);
    double noise = (double)(std::rand() % 100 - 50) / 1000.0;
    m_demoThrottle = wave * 0.8 + 0.1 + noise;
    if (m_demoThrottle < 0.05) m_demoThrottle = 0.05;

    MC_VALUES v;
    // Voltage sag under current
    v.v_in = 48.0 - m_demoThrottle * 2.2;
    v.current_in = m_demoThrottle * 18.5;
    v.current_motor = m_demoThrottle * 32.0;
    v.duty_now = m_demoThrottle * 0.85;
    v.rpm = m_demoThrottle * 4200.0;

    // FOC direct & quadrature voltages and currents
    v.id = -m_demoThrottle * 2.0; // small d-axis current
    v.iq = m_demoThrottle * 26.0; // main torque q-axis current
    v.vd = -m_demoThrottle * 1.5;
    v.vq = m_demoThrottle * 24.5;

    // Temperatures slowly climbing
    v.temp_mos = 38.0 + m_demoThrottle * 12.0 + std::sin(m_demoTime * 0.05) * 2.0;
    v.temp_motor = 42.0 + m_demoThrottle * 15.0 + std::sin(m_demoTime * 0.04) * 2.5;

    v.watt_hours = m_energyInWh;
    v.amp_hours = m_energyInWh / 48.0;
    v.fault_code = FAULT_CODE_NONE;
    v.fault_str = "None";

    return v;
}
