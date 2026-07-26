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
        GLuint mId{ 0 };     // OpenGL texture ID
        GLuint mTarget{ 0 }; // OpenGL texture target (e.g., GL_TEXTURE_2D)
        GLuint mUnit{ 0 };   // 0, 1, 2, 3, ... (GL_TEXTURE0 + mUnit)
        QString mName;       // Texture name (e.g., "all", "wall", "floor", etc.)
        int mWidth{ 0 };
        int mHeight{ 0 };
    };
}