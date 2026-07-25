#include "Controller.h"

#include <QApplication>

int main(int Argc, char* pArgv[])
{
    QApplication Application(Argc, pArgv);

    RaycasterEngine::Controller Controller;
    Controller.Run();

    return Application.exec();
}
