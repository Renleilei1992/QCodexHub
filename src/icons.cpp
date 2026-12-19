#include "icons.h"
#include <QPainter>
#include <QPainterPath>
#include <QFileInfo>

static QIcon letterIcon(const QString &letter,const QColor &top,const QColor &bottom) {
    QIcon icon;
    for (int side : {16,20,22,24,32,40,48,64,96,128,256}) {
        QPixmap pix(side,side);
        pix.fill(Qt::transparent);
        QPainter paint(&pix);
        paint.setRenderHint(QPainter::Antialiasing);
        paint.scale(side/100.,side/100.);
        QLinearGradient fill(20,0,81,100);
        fill.setColorAt(0,top);
        fill.setColorAt(1,bottom);
        paint.setBrush(fill);
        paint.setPen(Qt::NoPen);
        paint.drawRoundedRect(QRectF(1,1,98,98),25,25);
        QFont font;
        font.setPixelSize(78);
        font.setWeight(QFont::Black);
        QPainterPath glyph;
        if (letter.size()<=2) glyph.addText(0,0,font,letter);
        else {
            glyph.addText(0,0,font,letter.left(2));
            QPainterPath lower;
            lower.addText(0,0,font,letter.mid(2));
            lower.translate(glyph.boundingRect().center().x()-lower.boundingRect().center().x(),68);
            glyph.addPath(lower);
        }
        auto rect = glyph.boundingRect();
        if (rect.isEmpty()) continue;
        const auto scale = qMin(74.0/rect.width(),58.0/rect.height());
        paint.translate(50,50);
        paint.scale(scale,scale);
        paint.translate(-rect.center());
        paint.fillPath(glyph,Qt::white);
        paint.end();
        icon.addPixmap(pix);
    }
    return icon;
}

QIcon badge(const Profile &p) {
    if (!p.icon.isEmpty() && QFileInfo(p.icon).isFile()) {
        QIcon chosen(p.icon);
        if (!chosen.pixmap(32,32).isNull()) return chosen;
    }
    if (p.id=="A") return letterIcon(p.identifier(),"#2d9cfe","#203fd0");
    if (p.id=="B") return letterIcon(p.identifier(),"#ffa416","#dc410c");
    const int hue=(p.id.front().unicode()*137)%360;
    return letterIcon(p.identifier(),QColor::fromHsv(hue,174,207),QColor::fromHsv((hue+25)%360,220,147));
}

QIcon appIcon() { return letterIcon("Q","#5469ef","#302486"); }

QIcon languageIcon() {
    QIcon icon;
    for (int size : {18,24,27,36,54}) {
        QPixmap pix(size,size);
        pix.fill(Qt::transparent);
        QPainter paint(&pix);
        paint.setRenderHint(QPainter::Antialiasing);
        paint.scale(size/18.,size/18.);
        paint.setPen(QPen(QColor("#4154bf"),1.35));
        paint.drawEllipse(QPointF(9,9),7.25,7.25);
        paint.drawEllipse(QPointF(9,9),3.1,7.25);
        paint.drawLine(QPointF(2,9),QPointF(16,9));
        paint.end();
        icon.addPixmap(pix);
    }
    return icon;
}
