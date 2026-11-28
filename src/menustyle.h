// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "coreexport.h"
#include <QProxyStyle>
#include <QPalette>
class QMenu;
namespace WinixDesktop {
class WINIX_DESKTOP_CORE_EXPORT MenuStyle final : public QProxyStyle {
public:
    MenuStyle();
    static bool dark();
    void prepare(QMenu &menu);
    int pixelMetric(PixelMetric, const QStyleOption *, const QWidget *) const override;
    int styleHint(StyleHint, const QStyleOption *, const QWidget *, QStyleHintReturn *) const override;
    QSize sizeFromContents(ContentsType, const QStyleOption *, const QSize &, const QWidget *) const override;
    void drawPrimitive(PrimitiveElement, const QStyleOption *, QPainter *, const QWidget *) const override;
    void drawControl(ControlElement, const QStyleOption *, QPainter *, const QWidget *) const override;
};
}
