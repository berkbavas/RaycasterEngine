#include "Helper.h"

#include "Logger.h"

#include <QDebug>
#include <QFile>
#include <QtMath>

QByteArray RaycasterEngine::Helper::GetBytes(const QString& Path)
{
    QFile File(Path);
    if (File.open(QFile::ReadOnly))
    {
        return File.readAll();
    }
    else
    {
        LOG_FATAL("Could not open {}", Path.toStdString());
        return QByteArray();
    }
}

QVector2D RaycasterEngine::Helper::Rotate(const QVector2D& Subject, float AngleDegrees)
{
    const auto Rotation = QQuaternion::fromAxisAndAngle(QVector3D(0, 0, 1), AngleDegrees);
    return QVector2D(Rotation * QVector3D(Subject, 0));
}
