#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSurfaceFormat>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#ifdef Q_OS_ANDROID
#include <QJniObject>

static void keepScreenOn()
{
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([] {
        const QJniObject activity = QNativeInterface::QAndroidApplication::context();
        const auto window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
        window.callMethod<void>("addFlags", "(I)V", 0x00000080);
    });
}
#endif

int main(int argc, char* argv[])
{
#ifdef Q_OS_WIN
    SetThreadExecutionState(ES_CONTINUOUS | ES_DISPLAY_REQUIRED);
#endif

    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);
    app.setOrganizationName("Enthusiastic Coder");
    app.setApplicationName("AIHorizon");
    app.setApplicationVersion(AIHORIZON_VERSION);

#ifdef Q_OS_WIN
    QDir::setCurrent(QCoreApplication::applicationDirPath());
#endif
#ifdef Q_OS_ANDROID
    keepScreenOn();
#endif

    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QQuickStyle::setStyle("Basic");

    QString releaseNotes;
    QFile notes(":/release-notes/CHANGELOG.md");
    if (notes.open(QIODevice::ReadOnly))
        releaseNotes = QString::fromUtf8(notes.readAll());

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{"releaseNotes", releaseNotes}});
    engine.loadFromModule("AIHorizon", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;

    return app.exec();
}
