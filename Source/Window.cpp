#include "Window.h"

#include <QDateTime>

RaycasterEngine::Window::Window(QWidget* pParent)
    : QOpenGLWidget(pParent)
{
    connect(this, &QOpenGLWidget::frameSwapped, [=]() { update(); });
}

void RaycasterEngine::Window::initializeGL()
{
    mCurrentTime = QDateTime::currentMSecsSinceEpoch();
    mPreviousTime = mCurrentTime;

    emit Initialize();
}

void RaycasterEngine::Window::resizeGL(int Width, int Height)
{
    emit Resize(Width, Height);
}

void RaycasterEngine::Window::paintGL()
{
    mCurrentTime = QDateTime::currentMSecsSinceEpoch();
    const float Ifps = (mCurrentTime - mPreviousTime) * 0.001f;
    mPreviousTime = mCurrentTime;

    emit Render(Ifps);
}

void RaycasterEngine::Window::keyPressEvent(QKeyEvent* pEvent)
{
    emit KeyPressed(pEvent);
}

void RaycasterEngine::Window::keyReleaseEvent(QKeyEvent* pEvent)
{
    emit KeyReleased(pEvent);
}

void RaycasterEngine::Window::mousePressEvent(QMouseEvent* pEvent)
{
    emit MousePressed(pEvent);
}

void RaycasterEngine::Window::mouseReleaseEvent(QMouseEvent* pEvent)
{
    emit MouseReleased(pEvent);
}

void RaycasterEngine::Window::mouseMoveEvent(QMouseEvent* pEvent)
{
    emit MouseMoved(pEvent);
}

void RaycasterEngine::Window::wheelEvent(QWheelEvent* pEvent)
{
    emit WheelMoved(pEvent);
}

void RaycasterEngine::Window::leaveEvent(QEvent* pEvent)
{
    emit LeaveEvent(pEvent);
}
