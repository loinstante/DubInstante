/**
 * @file VideoWidget.h
 * @brief Video rendering widget using OpenGL texture rendering.
 *
 * This widget receives video frames via QVideoSink, stages tightly-packed
 * 32-bit RGBA/BGRA pixels (bypassing QVideoFrame::toImage() for directly
 * uploadable formats), and renders them onto a textured full-screen quad
 * with aspect-ratio-preserving letterboxing/pillarboxing on a black background.
 *
 * @note Part of the GUI layer - pure rendering, no business logic.
 */

#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QImage>
#include <QMetaObject>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLVertexArrayObject>
#include <QOpenGLWidget>
#include <QSize>
#include <QVideoFrame>
#include <QVideoSink>

#include <cstdint>
#include <memory>
#include <vector>

/**
 * @class VideoWidget
 * @brief Video display widget (OpenGL texture path).
 *
 * Usage:
 * 1. Create the widget
 * 2. Pass videoSink() to PlaybackEngine::setVideoSink()
 * 3. Widget automatically displays frames
 */
class VideoWidget : public QOpenGLWidget, protected QOpenGLFunctions {
    Q_OBJECT

public:
    explicit VideoWidget(QWidget *parent = nullptr);
    ~VideoWidget() override;

    /**
     * @brief Returns the video sink for connecting to media player.
     * @return Pointer to internal QVideoSink.
     */
    QVideoSink *videoSink() const;

public slots:
    void forceFrame(const QImage &image);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

private slots:
    void handleFrame(const QVideoFrame &frame);
    void cleanupGL();

private:
    void configureVertexAttributes();
    bool copyTightly(const std::uint8_t *src,
                     int srcBytesPerLine,
                     int frameWidth,
                     int frameHeight,
                     bool flipVertically);
    void uploadFrameIfNeeded();

    QVideoSink *m_videoSink = nullptr;

    // CPU-side staging buffer holding tightly-packed 4-byte pixels (top-to-bottom)
    std::vector<std::uint8_t> m_frameData;
    QSize m_frameSize;
    bool m_swapRB = false;
    bool m_textureDirty = false;

    // OpenGL resources
    QMetaObject::Connection m_contextDestroyConn;
    std::unique_ptr<QOpenGLShaderProgram> m_shaderProgram;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLBuffer m_vbo{QOpenGLBuffer::VertexBuffer};
    GLuint m_textureId = 0;
    QSize m_textureSize;
    bool m_textureAllocated = false;

    int m_scaleLoc = -1;
    int m_textureLoc = -1;
    int m_swapRBLoc = -1;
};

#endif // VIDEOWIDGET_H
