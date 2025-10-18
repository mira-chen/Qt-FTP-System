//引入写的主界面类 MainWindow，是整个客户端 UI 的核心
#include "mainwindow.h"

//Qt 程序的基础类，必须创建一个 QApplication 对象，整个 GUI 程序才能跑。
//管理事件循环、窗口、控件等。
#include <QApplication>

//Qt 的国际化支持（i18n），让你的界面可以支持多语言（比如中文、英文）。
#include <QLocale>
#include <QTranslator>

//argc, argv → 命令行参数。
int main(int argc, char *argv[])
{
    //Qt 规定：所有 UI 程序必须先建一个 QApplication 实例，才能创建窗口。
    QApplication a(argc, argv);

    //QTranslator：翻译器，用来加载语言包（.qm 文件）
    QTranslator translator;

    //QLocale::system().uiLanguages()：获取系统语言（比如 "zh_CN"、"en_US"）。
    const QStringList uiLanguages = QLocale::system().uiLanguages();

    //循环检查系统语言，拼接出语言包名字：比如系统是中文：ftp_client_zh_CN.qm,系统是英文：ftp_client_en_US.qm
    for (const QString &locale : uiLanguages) {
        const QString baseName = "ftp_client_" + QLocale(locale).name();

        //从资源文件 :/i18n/ 里加载语言包。成功就 a.installTranslator(&translator) → 程序 UI 会显示对应语言。
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;//创建主窗口对象
    w.show();//窗口显示
    return a.exec();//启动Qt的事件循环，等待用户操作（点击按钮、输入文字）。
}
