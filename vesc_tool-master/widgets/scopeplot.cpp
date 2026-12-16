#include "scopeplot.h"
#include <QPainterPath>
#include <QLinearGradient>
#include <QFontMetrics>
#include <algorithm>
#include <cmath>

ScopePlot::ScopePlot(const QString &title, const QString &unit, QWidget *parent)
    : QWidget(parent),
      m_title(title),
      m_unit(unit),
      m_name1(""),
      m_color1(QColor(0, 229, 255)),
      m_hasTrace2(false),
      m_name2(""),
      m_color2(QColor(255, 145, 0)),
      m_fixedRange(false),
      m_fixedMin(0.0),
      m_fixedMax(100.0),
      m_maxPoints(600),
      m_lastV1(0.0),
      m_lastV2(0.0)
{
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    setMinimumHeight(150);
}

void ScopePlot::setTraces(const QString &name1, const QColor &color1,
                         const QString &name2, const QColor &color2)
{
    m_name1 = name1;
    m_color1 = color1;
    if (!name2.isEmpty()) {
        m_hasTrace2 = true;
        m_name2 = name2;
        m_color2 = color2;
    } else {
        m_hasTrace2 = false;
    }
    update();
}

void ScopePlot::setFixedRange(bool fixed, double minVal, double maxVal)
{
    m_fixedRange = fixed;
    m_fixedMin = minVal;
    m_fixedMax = maxVal;
    update();
}

void ScopePlot::addData(double v1, double v2)
{
    m_lastV1 = v1;
    m_data1.append(v1);
    while (m_data1.size() > m_maxPoints) {
        m_data1.removeFirst();
    }

    if (m_hasTrace2) {
        m_lastV2 = v2;
        m_data2.append(v2);
        while (m_data2.size() > m_maxPoints) {
            m_data2.removeFirst();
        }
    }

    update();
}

void ScopePlot::clear()
{
    m_data1.clear();
    m_data2.clear();
    m_lastV1 = 0.0;
    m_lastV2 = 0.0;
    update();
}

void ScopePlot::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int w = width();
    const int h = height();
    const QRect rect(0, 0, w, h);

    // 1. Dark container background with rounded border
    p.setPen(QPen(QColor(34, 46, 60), 1));
    p.setBrush(QColor(14, 20, 28));
    p.drawRoundedRect(rect.adjusted(1, 1, -1, -1), 10, 10);

    // 2. Header: Title on left, Legend & values on right
    QFont titleFont = font();
    titleFont.setPointSize(9);
    titleFont.setBold(true);
    p.setFont(titleFont);
    p.setPen(QColor(224, 230, 237));
    p.drawText(16, 24, m_title);

    QFont valFont = font();
    valFont.setPointSize(9);
    valFont.setBold(false);
    p.setFont(valFont);

    // Legend items on the right side
    int rightX = w - 16;
    if (m_hasTrace2) {
        QString text2 = QString("%1: %2 %3").arg(m_name2).arg(m_lastV2, 0, 'f', 1).arg(m_unit);
        QFontMetrics fm(valFont);
        int tw2 = fm.horizontalAdvance(text2);
        rightX -= tw2;
        p.setPen(m_color2);
        p.drawText(rightX, 24, text2);
        rightX -= 16;
    }

    QString text1 = QString("%1%2: %3 %4")
                        .arg(m_name1.isEmpty() ? "" : m_name1 + ": ")
                        .arg(m_name1.isEmpty() ? m_title : "")
                        .arg(m_lastV1, 0, 'f', 1)
                        .arg(m_unit);
    if (!m_name1.isEmpty()) {
        text1 = QString("%1: %2 %3").arg(m_name1).arg(m_lastV1, 0, 'f', 1).arg(m_unit);
    }
    QFontMetrics fm(valFont);
    int tw1 = fm.horizontalAdvance(text1);
    rightX -= tw1;
    p.setPen(m_color1);
    p.drawText(rightX, 24, text1);

    // 3. Plot plotting area
    const int padLeft = 45;
    const int padRight = 16;
    const int padTop = 38;
    const int padBottom = 22;

    const QRect plotRect(padLeft, padTop, w - padLeft - padRight, h - padTop - padBottom);
    if (plotRect.width() <= 10 || plotRect.height() <= 10) {
        return;
    }

    // Determine Y-range
    double minY = 0.0;
    double maxY = 10.0;

    if (m_fixedRange) {
        minY = m_fixedMin;
        maxY = m_fixedMax;
    } else {
        bool hasData = false;
        double dMin = 1e9;
        double dMax = -1e9;

        for (double v : m_data1) {
            if (v < dMin) dMin = v;
            if (v > dMax) dMax = v;
            hasData = true;
        }
        if (m_hasTrace2) {
            for (double v : m_data2) {
                if (v < dMin) dMin = v;
                if (v > dMax) dMax = v;
                hasData = true;
            }
        }

        if (hasData) {
            if (dMin > 0.0) dMin = 0.0; // keep zero-based for power/current
            double range = dMax - dMin;
            if (range < 1.0) range = 1.0;
            minY = dMin;
            maxY = dMin + range * 1.15; // 15% headroom
        }
    }

    if (maxY <= minY) {
        maxY = minY + 1.0;
    }

    // 4. Draw grid lines (4 horizontal divisions)
    QFont gridFont = font();
    gridFont.setPointSize(7);
    p.setFont(gridFont);

    const int numDivs = 4;
    for (int i = 0; i <= numDivs; ++i) {
        double ratio = (double)i / numDivs;
        int y = plotRect.bottom() - (int)(ratio * plotRect.height());
        double val = minY + ratio * (maxY - minY);

        // Grid line
        p.setPen(QPen(QColor(255, 255, 255, 14), 1, Qt::DashLine));
        p.drawLine(plotRect.left(), y, plotRect.right(), y);

        // Tick label
        p.setPen(QColor(138, 160, 184, 160));
        QString tickStr = QString::number(val, 'f', (val < 10 && val > -10 && val != (int)val) ? 1 : 0);
        p.drawText(4, y + 4, padLeft - 8, 12, Qt::AlignRight, tickStr);
    }

    // 5. Draw Plot Lines
    auto drawCurve = [&](const QVector<double> &data, const QColor &color) {
        if (data.size() < 2) return;

        QPainterPath path;
        QPainterPath fillPath;

        int n = data.size();
        double xStep = (double)plotRect.width() / (double)(m_maxPoints - 1);
        int xOffset = plotRect.right() - (int)((n - 1) * xStep);

        for (int i = 0; i < n; ++i) {
            double val = data[i];
            double yNorm = (val - minY) / (maxY - minY);
            yNorm = qBound(0.0, yNorm, 1.0);
            int x = xOffset + (int)(i * xStep);
            int y = plotRect.bottom() - (int)(yNorm * plotRect.height());

            if (i == 0) {
                path.moveTo(x, y);
                fillPath.moveTo(x, plotRect.bottom());
                fillPath.lineTo(x, y);
            } else {
                path.lineTo(x, y);
                fillPath.lineTo(x, y);
            }

            if (i == n - 1) {
                fillPath.lineTo(x, plotRect.bottom());
                fillPath.closeSubpath();
            }
        }

        // Fill area under curve with subtle gradient
        QLinearGradient grad(0, plotRect.top(), 0, plotRect.bottom());
        grad.setColorAt(0.0, QColor(color.red(), color.green(), color.blue(), 35));
        grad.setColorAt(1.0, QColor(color.red(), color.green(), color.blue(), 0));
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawPath(fillPath);

        // Draw Stroke
        p.setPen(QPen(color, 2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        p.drawPath(path);
    };

    p.setClipRect(plotRect.adjusted(-1, -1, 1, 1));
    if (m_hasTrace2) {
        drawCurve(m_data2, m_color2);
    }
    drawCurve(m_data1, m_color1);
    p.setClipping(false);
}
