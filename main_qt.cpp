#include <QApplication>
#include "GameHubWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    GameHubWindow window;
    window.show();
    return app.exec();
}
