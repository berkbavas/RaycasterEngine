#include "Controller.h"

#include <QApplication>

int main(int Argc, char* Argv[])
{
    QApplication Application(Argc, Argv);

    RaycasterEngine::Controller Controller;
    Controller.Run();

    return Application.exec();
}
