/**
 * @brief 项目入口
 * 1、初始化运行环境;
 * 2、初始化 APP;
 * 3、设置app字体库;
 * 4、加载app配置;
 * 5、加载app全局样式表;
 * 6、初始化app主逻辑;
 *
 * @par 修改记录
 * - 2026-12-24 初始记录，基本功能已实现
 *
 * @version    1.0.0
 * @date       2026-12-24
 * @author     Ryan <rykerinter@gmail.com>
 * @copyright  Copyright (c) 2026 Leacesy. All rights reserved.
 */

#include "auxiliary/global_static.h"
#include "widgets/appmain.h"
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QApplication>
#include <QAccessible>
#include <QDir>

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_EVDEV_TOUCHSCREEN_PARAMETERS", "/dev/input/event0:rotate=180");
    qputenv("QT_QPA_FB_DEVICE", "/dev/fb0");
    qputenv("QT_QPA_PLATFORM", "linuxfb");

    ConfigManager::setLogRules(LogLevel::Custom);
    QElapsedTimer timer;
    timer.start();

    QApplication app(argc, argv);
    app.setApplicationVersion(Device::SoftVer);
    app.setApplicationName("Leacesy_Instrument");

    //app.setAttribute(Qt::AA_SynthesizeMouseForUnhandledTouchEvents, false);
    app.setAttribute(Qt::AA_UseHighDpiPixmaps);
    app.setOverrideCursor(Qt::BlankCursor);

    qCDebug(aMain)<<"APP initaled: " << timer.elapsed() << "ms";
    int fontId = QFontDatabase::addApplicationFont(":/fonts/wqy-microhei.ttc");
    if (fontId != -1) {
        QStringList families = QFontDatabase::applicationFontFamilies(fontId);
        if (!families.isEmpty()) { app.setFont(QFont(families.at(0))); }
    }

    qCDebug(aMain)<<"APP font-loaded: " << timer.elapsed() << "ms";
    QString configPath = QDir(QApplication::applicationDirPath()).filePath("..");
    if (!QDir(configPath).exists()) {
        qCDebug(aMain)<<"APP parent path error!!!";
        return -1;
    }

    ConfigManager::loadConfig(configPath);
    //BatteryModelManager::instance().loadAllModels(configPath);
    qCDebug(aMain)<<"APP config-loaded: " << timer.elapsed() << "ms";

    QFile qssFile(":/web/qss/style.qss");
    if (!qssFile.open(QFile::ReadOnly | QFile::Text)) {
        qCDebug(aMain)<<"QSS file open failed:" << qssFile.errorString();
        return -1;
    }

    QString qss = QString::fromUtf8(qssFile.readAll());
    qApp->setStyleSheet(qss);
    qssFile.close();

    qCDebug(aMain)<<"APP Style-loaded: " << timer.elapsed() << "ms";
    QAccessible::setActive(false);
    Mainwindow mainWindows; // inside -> show

    // QTimer::singleShot(9000, &app, &QGuiApplication::quit); // 9s
    qCDebug(aMain)<<"APP UI-loaded: " << timer.elapsed() << "ms";
    return app.exec(); // 0 => success; !0 => failed;
}

