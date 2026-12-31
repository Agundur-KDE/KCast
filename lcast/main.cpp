#include "castcontroller.h"
#include "castlinkserver.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("Agundur"));
    app.setApplicationName(QStringLiteral("LCast"));
    app.setDesktopFileName(QStringLiteral("de.agundur.lcast"));
    app.setWindowIcon(QIcon(QStringLiteral(":/lcast.png")));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    CastController controller;
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("controller"), QVariant::fromValue(&controller)}});
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;
    CastLinkServer castLink(engine.rootObjects().constFirst());
    return app.exec();
}
