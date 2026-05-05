#include <QGuiApplication>
#include <QQmlApplicationEngine>

#include <QQmlContext>
#include "backend/Worker.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;

    Worker worker;

    engine.rootContext()->setContextProperty("worker", &worker);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("FileXorProcessor", "Main");

    return app.exec();
}
