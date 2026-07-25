#include "Controller.h"

#include "Helper.h"
#include "Window.h"

#include <QOpenGLFramebufferObject>

RaycasterEngine::Controller::Controller()
{
    mWindow = new Window;

    connect(mWindow, &RaycasterEngine::Window::Initialize, this, &RaycasterEngine::Controller::Initialize);
    connect(mWindow, &RaycasterEngine::Window::Render, this, &RaycasterEngine::Controller::Render);
    connect(mWindow, &RaycasterEngine::Window::KeyPressed, this, &RaycasterEngine::Controller::KeyPressed);
    connect(mWindow, &RaycasterEngine::Window::KeyReleased, this, &RaycasterEngine::Controller::KeyReleased);
    connect(mWindow, &RaycasterEngine::Window::LeaveEvent, this, &RaycasterEngine::Controller::LeaveEvent);
}

void RaycasterEngine::Controller::Initialize()
{
    initializeOpenGLFunctions();

    mQuad = new Quad;

    // Textures
    mTextures.insert(TextureName::All, new Texture(":/Resources/Textures/all.png", "all", 0));

    mScreenShader = new Shader("Screen Shader");
    mScreenShader->AddPath(QOpenGLShader::Vertex, ":/Resources/Shaders/Screen.vert");
    mScreenShader->AddPath(QOpenGLShader::Fragment, ":/Resources/Shaders/Screen.frag");
    mScreenShader->Initialize();

    mRaycasterFlatShader = new Shader("Raycaster Flat Compute Shader");
    mRaycasterFlatShader->AddPath(QOpenGLShader::Compute, ":/Resources/Shaders/RaycasterFlat.glsl");
    mRaycasterFlatShader->Initialize();

    mRaycasterTexturedShader = new Shader("Raycaster Textured Compute Shader");
    mRaycasterTexturedShader->AddPath(QOpenGLShader::Compute, ":/Resources/Shaders/RaycasterTextured.glsl");
    mRaycasterTexturedShader->Initialize();

    mRaycasterFloorShader = new Shader("Raycaster Floor Compute Shader");
    mRaycasterFloorShader->AddPath(QOpenGLShader::Compute, ":/Resources/Shaders/RaycasterFloor.glsl");
    mRaycasterFloorShader->Initialize();

    mRaycasterSpritesShader = new Shader("Raycaster Sprites Compute Shader");
    mRaycasterSpritesShader->AddPath(QOpenGLShader::Compute, ":/Resources/Shaders/RaycasterSprites.glsl");
    mRaycasterSpritesShader->Initialize();

    glGenTextures(1, &mRaycasterOutputImage);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mRaycasterOutputImage);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, mWidth, mHeight, 0, GL_RGBA, GL_FLOAT, NULL);
    glGenerateMipmap(GL_TEXTURE_2D);

    glGenTextures(1, &mRaycasterWorldMap);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mRaycasterWorldMap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_MIRRORED_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8I, 24, 24, 0, GL_RED_INTEGER, GL_INT, mWorldMap);
    glGenerateMipmap(GL_TEXTURE_2D);

    glGenTextures(1, &mRaycasterDepthBuffer);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_1D, mRaycasterDepthBuffer);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA32F, mWidth, 0, GL_RGBA, GL_FLOAT, NULL);
    glGenerateMipmap(GL_TEXTURE_1D);

    glGenFramebuffers(1, &mCleanerFramebuffer);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mCleanerFramebuffer);
    glFramebufferTexture(GL_DRAW_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, mRaycasterOutputImage, 0);

    mPlayer.Position = QVector2D(7, 4);
    mPlayer.Direction = QVector2D(-1, 0);
    mPlayer.MovementSpeed = 5;
    mPlayer.AngularSpeed = 120; // Degree per second

    mCamera.Plane = QVector2D(0, static_cast<float>(mWidth) / static_cast<float>(mHeight));

    mSpriteIndices.resize(mSprites.size());

    QtImGui::initialize(mWindow);

    LOG_INFO("Controller::Initialize: The application has been initialized.");
}

void RaycasterEngine::Controller::Run()
{
    mWindow->resize(mWidth, mHeight);
    mWindow->show();
}

void RaycasterEngine::Controller::Render(float Ifps)
{
    Update(Ifps);

    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, mCleanerFramebuffer);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    RenderFloor();
    RenderWalls();
    RenderSprites();

    QOpenGLFramebufferObject::bindDefault();

    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    mScreenShader->Bind();
    mScreenShader->SetSampler("uTexture", 0, mRaycasterOutputImage, GL_TEXTURE_2D);
    mQuad->Render();
    mScreenShader->Unbind();

    // ImGui
    QtImGui::newFrame();
    ImGui::SetNextWindowSize(ImVec2(420, 820), ImGuiCond_FirstUseEver);

    ImGui::Begin("Debug");
    ImGui::Text("Player Position: (%.2f, %.2f)", mPlayer.Position.x(), mPlayer.Position.y());
    ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / ImGui::GetIO().Framerate, ImGui::GetIO().Framerate);

    ImGui::End();
    glViewport(0, 0, mWindow->width(), mWindow->height());
    ImGui::Render();
    QtImGui::render();
}

void RaycasterEngine::Controller::RenderFloor()
{
    // Floor and Ceiling
    mRaycasterFloorShader->Bind();
    mRaycasterFloorShader->SetUniform("uPlayer.Position", mPlayer.Position);
    mRaycasterFloorShader->SetUniform("uPlayer.Direction", mPlayer.Direction);
    mRaycasterFloorShader->SetUniform("uCamera.Plane", mCamera.Plane);
    mRaycasterFloorShader->SetUniform("uScreen.Width", mWidth);
    mRaycasterFloorShader->SetUniform("uScreen.Height", mHeight);
    glBindImageTexture(0, mRaycasterOutputImage, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, mTextures.value(TextureName::All)->GetId(), 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
    glDispatchCompute(1, mHeight / 2 - 1, 1);
    glMemoryBarrier(GL_ALL_BARRIER_BITS);
    mRaycasterFloorShader->Unbind();
}

void RaycasterEngine::Controller::RenderWalls()
{
    // Textured Raycaster Walls
    mRaycasterTexturedShader->Bind();
    mRaycasterTexturedShader->SetUniform("uPlayer.Position", mPlayer.Position);
    mRaycasterTexturedShader->SetUniform("uPlayer.Direction", mPlayer.Direction);
    mRaycasterTexturedShader->SetUniform("uCamera.Plane", mCamera.Plane);
    mRaycasterTexturedShader->SetUniform("uScreen.Width", mWidth);
    mRaycasterTexturedShader->SetUniform("uScreen.Height", mHeight);
    glBindImageTexture(0, mRaycasterOutputImage, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(1, mRaycasterWorldMap, 0, GL_FALSE, 0, GL_READ_ONLY, GL_R8I);
    glBindImageTexture(2, mTextures.value(TextureName::All)->GetId(), 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
    glBindImageTexture(3, mRaycasterDepthBuffer, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
    glDispatchCompute(mWidth, 1, 1);
    glMemoryBarrier(GL_ALL_BARRIER_BITS);
    mRaycasterTexturedShader->Unbind();
}

void RaycasterEngine::Controller::RenderSprites()
{
    // Sprites
    for (int i = 0; i < mSprites.size(); i++)
    {
        mSprites[i].Distance = pow(mPlayer.Position.x() - mSprites[i].X, 2) + pow(mPlayer.Position.y() - mSprites[i].Y, 2);
        mSpriteIndices[i] = i;
    }

    // Sort sprites
    std::vector<std::pair<double, int>> SortedSprites(mSprites.size());
    for (int i = 0; i < SortedSprites.size(); i++)
    {
        auto& [Distance, Index] = SortedSprites[i];
        Distance = mSprites[i].Distance;
        Index = mSpriteIndices[i];
    }

    std::sort(SortedSprites.begin(), SortedSprites.end());

    // Restore in reverse order to go from farthest to nearest
    for (int i = 0; i < SortedSprites.size(); i++)
    {
        const auto& [Distance, Index] = SortedSprites[SortedSprites.size() - 1 - i];
        mSpriteIndices[i] = Index;
    }

    for (int i = 0; i < mSprites.size(); i++)
    {
        int j = mSpriteIndices[i];
        // Translate sprite position to relative to camera
        const auto SpriteX = mSprites[j].X - mPlayer.Position.x();
        const auto SpriteY = mSprites[j].Y - mPlayer.Position.y();

        QVector2D SpritePos(mSprites[j].X, mSprites[j].Y);
        QVector2D SpritePosRelative = SpritePos - mPlayer.Position;
        QVector2D SpriteDirRelative = SpritePosRelative.normalized();
        float Dot = QVector2D::dotProduct(SpriteDirRelative, mPlayer.Direction);

        // Frustum culling
        if (Dot < 0) // Sprite is behind us, don't draw
        {
            continue;
        }

        // Transform sprite with the inverse camera matrix
        // [ planeX   dirX ] -1                                       [ dirY      -dirX ]
        // [               ]       =  1/(planeX*dirY-dirX*planeY) *   [                 ]
        // [ planeY   dirY ]                                          [ -planeY  planeX ]

        double InvDet = 1.0 / (mCamera.Plane.x() * mPlayer.Direction.y() - mPlayer.Direction.x() * mCamera.Plane.y());
        float TransformX = InvDet * (mPlayer.Direction.y() * SpriteX - mPlayer.Direction.x() * SpriteY);
        float TransformY = InvDet * (-mCamera.Plane.y() * SpriteX + mCamera.Plane.x() * SpriteY); // this is actually the depth inside the screen, that what Z is in 3D
        int SpriteScreenX = int((mWidth / 2.0f) * (1 + TransformX / TransformY));

        // Calculate height of the sprite on screen
        int SpriteHeight = std::abs(int(mHeight / (TransformY))); // Using 'transformY' instead of the real distance prevents fisheye

        // Calculate lowest and highest pixel to fill in current stripe
        int DrawStartY = -SpriteHeight / 2 + mHeight / 2.0;

        if (DrawStartY < 0)
        {
            DrawStartY = 0;
        }

        int DrawEndY = SpriteHeight / 2 + mHeight / 2.0;

        if (DrawEndY >= mHeight)
        {
            DrawEndY = mHeight - 1;
        }

        // calculate width of the sprite
        int SpriteWidth = std::abs(int(mHeight / TransformY));
        int DrawStartX = -SpriteWidth / 2 + SpriteScreenX;

        if (DrawStartX < 0)
        {
            DrawStartX = 0;
        }

        int DrawEndX = SpriteWidth / 2 + SpriteScreenX;

        if (DrawEndX >= mWidth)
        {
            DrawEndX = mWidth - 1;
        }

        mRaycasterSpritesShader->Bind();
        mRaycasterSpritesShader->SetUniform("uScreen.Height", mHeight);
        mRaycasterSpritesShader->SetUniform("uSprite.Width", SpriteWidth);
        mRaycasterSpritesShader->SetUniform("uSprite.Height", SpriteHeight);
        mRaycasterSpritesShader->SetUniform("uSprite.ScreenX", SpriteScreenX);
        mRaycasterSpritesShader->SetUniform("uSprite.TextureIndex", mSprites[j].Texture);
        mRaycasterSpritesShader->SetUniform("uDraw.StartX", DrawStartX);
        mRaycasterSpritesShader->SetUniform("uDraw.StartY", DrawStartY);
        mRaycasterSpritesShader->SetUniform("uDraw.EndY", DrawEndY);
        mRaycasterSpritesShader->SetUniform("uDraw.TransformY", TransformY);
        glBindImageTexture(0, mRaycasterOutputImage, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
        glBindImageTexture(1, mTextures.value(TextureName::All)->GetId(), 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA8);
        glBindImageTexture(2, mRaycasterDepthBuffer, 0, GL_FALSE, 0, GL_READ_WRITE, GL_RGBA32F);
        glDispatchCompute(DrawEndX - DrawStartX, 1, 1);
        glMemoryBarrier(GL_ALL_BARRIER_BITS);
        mRaycasterSpritesShader->Unbind();
    }
}

void RaycasterEngine::Controller::Update(float Ifps)
{
    const auto& PressedKeys = mPressedKeys.keys();

    for (const auto Key : PressedKeys)
    {
        if (!mPressedKeys.value(Key))
        {
            continue;
        }

        if (Key == Qt::Key_W)
        {
            mPlayer.Position += mPlayer.Direction * Ifps * mPlayer.MovementSpeed;
        }

        if (Key == Qt::Key_S)
        {
            mPlayer.Position -= mPlayer.Direction * Ifps * mPlayer.MovementSpeed;
        }

        if (Key == Qt::Key_A)
        {
            mPlayer.Direction = Helper::Rotate(mPlayer.Direction, Ifps * mPlayer.AngularSpeed);
            mCamera.Plane = Helper::Rotate(mCamera.Plane, Ifps * mPlayer.AngularSpeed);
        }

        if (Key == Qt::Key_D)
        {
            mPlayer.Direction = Helper::Rotate(mPlayer.Direction, -Ifps * mPlayer.AngularSpeed);
            mCamera.Plane = Helper::Rotate(mCamera.Plane, -Ifps * mPlayer.AngularSpeed);
        }
    }

    mPlayer.Position[0] = qMax(1.0f, qMin(mPlayer.Position[0], 22.0f));
    mPlayer.Position[1] = qMax(1.0f, qMin(mPlayer.Position[1], 22.0f));
}

void RaycasterEngine::Controller::KeyPressed(QKeyEvent* pEvent)
{
    mPressedKeys.insert((Qt::Key) pEvent->key(), true);
}

void RaycasterEngine::Controller::KeyReleased(QKeyEvent* pEvent)
{
    mPressedKeys.insert((Qt::Key) pEvent->key(), false);
}

void RaycasterEngine::Controller::LeaveEvent(QEvent* pEvent)
{
    mPressedKeys.clear();
}
