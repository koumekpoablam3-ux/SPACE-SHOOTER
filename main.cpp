#include <QApplication>
#include "GameWidget.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    app.setApplicationName("SpaceShooter");
    app.setApplicationVersion("2.0.0");

    GameWidget game;
    game.setWindowTitle("Space Shooter - par RODRIGUE");
    game.resize(700, 800);
    game.show();

    return app.exec();
}
