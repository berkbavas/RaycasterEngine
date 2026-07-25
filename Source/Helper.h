#pragma once

#include <QMatrix4x4>
#include <QQuaternion>
#include <QString>
#include <QVector2D>

namespace RaycasterEngine
{
    class Helper
    {
      public:
        Helper() = delete;

        static QByteArray GetBytes(const QString& Path);
        static QVector2D Rotate(const QVector2D& Subject, float AngleDegrees);
    };
}
