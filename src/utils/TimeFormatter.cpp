/**
 * @file TimeFormatter.cpp
 * @brief Implementation of TimeFormatter utility functions.
 */

#include "TimeFormatter.h"

#include <QTime>
#include <QtGlobal>
#include <cmath>

namespace TimeFormatter {

QString format(qint64 milliseconds)
{
    if (milliseconds < 0)
        milliseconds = 0;
    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 hh = totalSeconds / 3600;
    const qint64 mm = (totalSeconds / 60) % 60;
    const qint64 ss = totalSeconds % 60;

    if (hh > 0) {
        return QString("%1:%2:%3")
            .arg(hh, 2, 10, QChar('0'))
            .arg(mm, 2, 10, QChar('0'))
            .arg(ss, 2, 10, QChar('0'));
    }
    return QString("%1:%2")
        .arg(mm, 2, 10, QChar('0'))
        .arg(ss, 2, 10, QChar('0'));
}

QString formatWithMillis(qint64 milliseconds)
{
    if (milliseconds < 0)
        milliseconds = 0;
    const qint64 mm = (milliseconds / 60000) % 60;
    const qint64 ss = (milliseconds / 1000) % 60;
    const qint64 ms = milliseconds % 1000;
    
    return QString("%1:%2.%3")
        .arg(mm, 2, 10, QChar('0'))
        .arg(ss, 2, 10, QChar('0'))
        .arg(ms, 3, 10, QChar('0'));
}

QString formatSMPTE(qint64 milliseconds, double fps)
{
    if (milliseconds < 0)
        milliseconds = 0;
    if (fps <= 0.0 || !std::isfinite(fps))
        fps = 25.0;

    const qint64 frameRateInt = qMax(1LL, static_cast<qint64>(std::llround(fps)));
    const qint64 totalSeconds = milliseconds / 1000;
    const qint64 msRemainder = milliseconds % 1000;
    const qint64 hh = totalSeconds / 3600;
    const qint64 mm = (totalSeconds / 60) % 60;
    const qint64 ss = totalSeconds % 60;
    qint64 ff = static_cast<qint64>(std::floor((msRemainder * fps) / 1000.0));
    ff = qBound(0LL, ff, frameRateInt - 1);

    return QString("%1:%2:%3:%4")
        .arg(hh, 2, 10, QChar('0'))
        .arg(mm, 2, 10, QChar('0'))
        .arg(ss, 2, 10, QChar('0'))
        .arg(ff, 2, 10, QChar('0'));
}

} // namespace TimeFormatter
