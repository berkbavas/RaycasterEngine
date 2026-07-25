#pragma once

#include "Macros.h"

#include <QOpenGLExtraFunctions>
#include <QString>

namespace RaycasterEngine
{
    class Texture : protected QOpenGLExtraFunctions
    {
      public:
        Texture(const QString& Path, const QString& Name, GLuint Unit);

        GLuint GetId() const { return mId; }
        GLuint GetTarget() const { return mTarget; }
        GLuint GetUnit() const { return mUnit; }
        QString GetName() const { return mName; }
        int GetWidth() const { return mWidth; }
        int GetHeight() const { return mHeight; }

      private:
        GLuint mId{ 0 };
        GLuint mTarget{ 0 };
        GLuint mUnit{ 0 };
        QString mName;
        int mWidth{ 0 };
        int mHeight{ 0 };
    };
}