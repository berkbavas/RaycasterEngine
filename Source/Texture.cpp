#include "Texture.h"

#include "Logger.h"

#include <QImage>

RaycasterEngine::Texture::Texture(const QString& Path, const QString& Name, GLuint Unit)
    : mName(Name)
    , mUnit(Unit)

{
    initializeOpenGLFunctions();

    QImage Image(Path);
    Image = Image.convertToFormat(QImage::Format_RGBA8888);

    if (Image.isNull())
    {
        RE_EXIT_FAILURE("Texture::Texture: Could not load image at '{}'.", Path.toStdString());
    }

    glGenTextures(1, &mId);
    glBindTexture(GL_TEXTURE_2D, mId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Image.width(), Image.height(), 0, GL_RGBA, GL_UNSIGNED_BYTE, Image.constBits());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    mWidth = Image.width();
    mHeight = Image.height();
    mTarget = GL_TEXTURE_2D;

    LOG_DEBUG("Texture::Texture: Texture '{}' has been loaded.", Path.toStdString());
}
