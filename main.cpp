#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    // Dark palette
    QPalette p;
    p.setColor(QPalette::Window,          QColor(28, 28, 42));
    p.setColor(QPalette::WindowText,      QColor(220, 220, 230));
    p.setColor(QPalette::Base,            QColor(18, 18, 30));
    p.setColor(QPalette::AlternateBase,   QColor(35, 35, 55));
    p.setColor(QPalette::ToolTipBase,     QColor(60, 60, 80));
    p.setColor(QPalette::ToolTipText,     Qt::white);
    p.setColor(QPalette::Text,            QColor(220, 220, 230));
    p.setColor(QPalette::Button,          QColor(50, 50, 72));
    p.setColor(QPalette::ButtonText,      QColor(220, 220, 230));
    p.setColor(QPalette::Highlight,       QColor(90, 80, 160));
    p.setColor(QPalette::HighlightedText, Qt::white);
    app.setPalette(p);

    MainWindow w;
    w.show();
    return app.exec();
}
