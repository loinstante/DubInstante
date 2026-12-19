/**
 * @file VideoWidget.cpp
 * @brief Implementation of the VideoWidget class.
 */

#include "VideoWidget.h"

#include <QOpenGLContext>
#include <QSurfaceFormat>
#include <QVideoFrameFormat>
#include <QVector2D>
#include <QtGlobal>

#include <algorithm>
#include <cstddef>
#include <cstring>

namespace {

constexpr int kPosAttrLocation = 0;
constexpr int kTexCoordAttrLocation = 1;

// Full-screen quad as GL_TRIANGLE_STRIP: (x, y, u, v).
// Video/QImage row 0 is at the top of the frame, which maps to texture v = 0.0
// (placed at clip-space y = +1.0) so frames render right-side up.
constexpr float kQuadVertices[] = {
    -1.0f, -1.0f, 0.0f, 1.0f, // bottom-left
     1.0f, -1.0f, 1.0f, 1.0f, // bottom-right
    -1.0f,  1.0f, 0.0f, 0.0f, // top-left
     1.0f,  1.0f, 1.0f, 0.0f, // top-right
};

const char *kVertexShaderCore = R"(
#version 150 core
in vec2 a_position;
in vec2 a_texCoord;
uniform vec2 u_scale;
out vec2 v_texCoord;
void main() {
    gl_Position = vec4(a_position * u_scale, 0.0, 1.0);
    v_texCoord = a_texCoord;
}
)";

const char *kFragmentShaderCore = R"(
#version 150 core
uniform sampler2D u_texture;
uniform int u_swapRB;
in vec2 v_texCoord;
out vec4 fragColor;
void main() {
    vec4 color = texture(u_texture, v_texCoord);
    vec3 rgb = (u_swapRB != 0) ? color.bgr : color.rgb;
    fragColor = vec4(rgb, 1.0);
}
)";

const char *kVertexShaderCompat = R"(
#version 120
attribute vec2 a_position;
attribute vec2 a_texCoord;
uniform vec2 u_scale;
varying vec2 v_texCoord;
void main() {
    gl_Position = vec4(a_position * u_scale, 0.0, 1.0);
    v_texCoord = a_texCoord;
}
)";

const char *kFragmentShaderCompat = R"(
#version 120
uniform sampler2D u_texture;
uniform int u_swapRB;
varying vec2 v_texCoord;
void main() {
    vec4 color = texture2D(u_texture, v_texCoord);
    vec3 rgb = (u_swapRB != 0) ? color.bgr : color.rgb;
    gl_FragColor = vec4(rgb, 1.0);
}
)";

const char *kVertexShaderGLES = R"(
#version 100
attribute vec2 a_position;
attribute vec2 a_texCoord;
uniform vec2 u_scale;
varying vec2 v_texCoord;
void main() {
    gl_Position = vec4(a_position * u_scale, 0.0, 1.0);
    v_texCoord = a_texCoord;
}
)";

const char *kFragmentShaderGLES = R"(
#version 100
precision mediump float;
uniform sampler2D u_texture;
uniform int u_swapRB;
varying vec2 v_texCoord;
void main() {
    vec4 color = texture2D(u_texture, v_texCoord);
    vec3 rgb = (u_swapRB != 0) ? color.bgr : color.rgb;
    gl_FragColor = vec4(rgb, 1.0);
}
)";

} // namespace

VideoWidget::VideoWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_videoSink(new QVideoSink(this))
{
    connect(m_videoSink, &QVideoSink::videoFrameChanged,
            this, &VideoWidget::handleFrame);

    // Set black background palette
    setAutoFillBackground(true);
    QPalette pal = palette();
    pal.setColor(QPalette::Window, Qt::black);
    setPalette(pal);
}

VideoWidget::~VideoWidget()
{
    cleanupGL();
}

QVideoSink *VideoWidget::videoSink() const
{
    return m_videoSink;
}

void VideoWidget::forceFrame(const QImage &image)
{
    if (image.isNull()) {
        return;
    }

    const QImage rgba = (image.format() == QImage::Format_RGBA8888)
                            ? image
                            : image.convertToFormat(QImage::Format_RGBA8888);
    if (rgba.isNull()) {
        return;
    }

    if (copyTightly(rgba.constBits(), rgba.bytesPerLine(),
                    rgba.width(), rgba.height(), false)) {
        m_swapRB = false;
        m_textureDirty = true;
        update();
    }
}

void VideoWidget::handleFrame(const QVideoFrame &frame)
{
    if (!frame.isValid()) {
        return;
    }

    const QSize frameSize = frame.size();
    if (!frameSize.isValid() || frameSize.isEmpty()) {
        return;
    }

    QVideoFrame localFrame = frame;
    if (!localFrame.map(QVideoFrame::ReadOnly)) {
        return;
    }

    const QVideoFrameFormat format = localFrame.surfaceFormat();
    const QVideoFrameFormat::PixelFormat pixelFormat = format.pixelFormat();
    const bool flipY = (format.scanLineDirection() == QVideoFrameFormat::BottomToTop);

    bool directFormat = false;
    bool swapRB = false;
    switch (pixelFormat) {
    case QVideoFrameFormat::Format_RGBA8888:
    case QVideoFrameFormat::Format_RGBX8888:
        directFormat = true;
        swapRB = false;
        break;
    case QVideoFrameFormat::Format_BGRA8888:
    case QVideoFrameFormat::Format_BGRX8888:
        directFormat = true;
        swapRB = true;
        break;
    default:
        break;
    }

    if (directFormat) {
        const std::uint8_t *bits = localFrame.bits(0);
        const int stride = localFrame.bytesPerLine(0);
        const int planeBytes = localFrame.mappedBytes(0);
        const std::size_t rowBytes = static_cast<std::size_t>(frameSize.width()) * 4u;
        const std::size_t srcStride = (stride > 0) ? static_cast<std::size_t>(stride) : 0u;
        const std::size_t requiredBytes =
            srcStride * static_cast<std::size_t>(frameSize.height() - 1) + rowBytes;

        const bool validPlane = bits != nullptr
                                && srcStride >= rowBytes
                                && planeBytes >= 0
                                && static_cast<std::size_t>(planeBytes) >= requiredBytes;
        const bool copied = validPlane && copyTightly(bits, stride,
                                                      frameSize.width(), frameSize.height(),
                                                      flipY);
        localFrame.unmap();

        if (copied) {
            m_swapRB = swapRB;
            m_textureDirty = true;
            update();
        }
        return;
    }

    // Fallback for YUV/planar/other formats: convert via QImage and unmap promptly.
    const QImage image = localFrame.toImage();
    localFrame.unmap();

    if (image.isNull()) {
        return;
    }

    const QImage rgba = (image.format() == QImage::Format_RGBA8888)
                            ? image
                            : image.convertToFormat(QImage::Format_RGBA8888);
    if (rgba.isNull()) {
        return;
    }

    if (copyTightly(rgba.constBits(), rgba.bytesPerLine(),
                    rgba.width(), rgba.height(), false)) {
        m_swapRB = false;
        m_textureDirty = true;
        update();
    }
}

void VideoWidget::initializeGL()
{
    QOpenGLContext *ctx = context();
    if (!ctx || !ctx->isValid()) {
        return;
    }

    // Release old GL objects if the context is destroyed (e.g., fullscreen reparenting).
    if (m_contextDestroyConn) {
        disconnect(m_contextDestroyConn);
    }
    m_contextDestroyConn = connect(ctx, &QOpenGLContext::aboutToBeDestroyed,
                                   this, &VideoWidget::cleanupGL,
                                   Qt::DirectConnection);

    initializeOpenGLFunctions();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glDisable(GL_DEPTH_TEST);

    // Select shader variant matching the active OpenGL profile/version.
    const QSurfaceFormat fmt = ctx->format();
    const bool isGLES = ctx->isOpenGLES();
    const bool isCore = !isGLES && fmt.majorVersion() >= 3
                        && fmt.profile() == QSurfaceFormat::CoreProfile;

    const char *vertSrc = isGLES ? kVertexShaderGLES
                                 : (isCore ? kVertexShaderCore : kVertexShaderCompat);
    const char *fragSrc = isGLES ? kFragmentShaderGLES
                                 : (isCore ? kFragmentShaderCore : kFragmentShaderCompat);

    m_shaderProgram = std::make_unique<QOpenGLShaderProgram>();
    if (!m_shaderProgram->addShaderFromSourceCode(QOpenGLShader::Vertex, vertSrc)) {
        qWarning("VideoWidget: vertex shader compilation failed: %s",
                 qPrintable(m_shaderProgram->log()));
        m_shaderProgram.reset();
        return;
    }
    if (!m_shaderProgram->addShaderFromSourceCode(QOpenGLShader::Fragment, fragSrc)) {
        qWarning("VideoWidget: fragment shader compilation failed: %s",
                 qPrintable(m_shaderProgram->log()));
        m_shaderProgram.reset();
        return;
    }

    m_shaderProgram->bindAttributeLocation("a_position", kPosAttrLocation);
    m_shaderProgram->bindAttributeLocation("a_texCoord", kTexCoordAttrLocation);

    if (!m_shaderProgram->link()) {
        qWarning("VideoWidget: shader link failed: %s",
                 qPrintable(m_shaderProgram->log()));
        m_shaderProgram.reset();
        return;
    }

    m_scaleLoc = m_shaderProgram->uniformLocation("u_scale");
    m_textureLoc = m_shaderProgram->uniformLocation("u_texture");
    m_swapRBLoc = m_shaderProgram->uniformLocation("u_swapRB");

    if (m_vao.create()) {
        m_vao.bind();
    }

    if (m_vbo.create()) {
        m_vbo.bind();
        m_vbo.setUsagePattern(QOpenGLBuffer::StaticDraw);
        m_vbo.allocate(kQuadVertices, sizeof(kQuadVertices));
        configureVertexAttributes();
        m_vbo.release();
    } else {
        qWarning("VideoWidget: failed to create vertex buffer object");
    }

    if (m_vao.isCreated()) {
        m_vao.release();
    }

    m_textureAllocated = false;
    m_textureSize = QSize();
    m_textureDirty = !m_frameData.empty();
}

void VideoWidget::resizeGL(int w, int h)
{
    if (!context() || !context()->isValid()) {
        return;
    }

    const qreal dpr = devicePixelRatioF();
    const int physW = std::max(1, qRound(w * dpr));
    const int physH = std::max(1, qRound(h * dpr));
    glViewport(0, 0, physW, physH);
}

void VideoWidget::paintGL()
{
    if (!context() || !context()->isValid()) {
        return;
    }

    const qreal dpr = devicePixelRatioF();
    const int physW = std::max(1, qRound(width() * dpr));
    const int physH = std::max(1, qRound(height() * dpr));
    glViewport(0, 0, physW, physH);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    if (!m_shaderProgram || !m_vbo.isCreated()) {
        return;
    }

    uploadFrameIfNeeded();

    if (m_textureId == 0 || !m_textureAllocated || m_frameSize.isEmpty()) {
        return;
    }

    // Preserve aspect ratio (letterbox/pillarbox) within current viewport.
    const float videoAspect = static_cast<float>(m_frameSize.width())
                              / static_cast<float>(m_frameSize.height());
    const float viewAspect = static_cast<float>(physW)
                             / static_cast<float>(physH);
    float scaleX = 1.0f;
    float scaleY = 1.0f;
    if (viewAspect > videoAspect) {
        scaleX = videoAspect / viewAspect;
    } else if (viewAspect > 0.0f) {
        scaleY = viewAspect / videoAspect;
    }

    m_shaderProgram->bind();
    m_shaderProgram->setUniformValue(m_scaleLoc, QVector2D(scaleX, scaleY));
    m_shaderProgram->setUniformValue(m_textureLoc, 0);
    m_shaderProgram->setUniformValue(m_swapRBLoc, m_swapRB ? 1 : 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_textureId);

    if (m_vao.isCreated()) {
        m_vao.bind();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        m_vao.release();
    } else {
        m_vbo.bind();
        configureVertexAttributes();
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        m_vbo.release();
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    m_shaderProgram->release();
}

void VideoWidget::cleanupGL()
{
    if (m_contextDestroyConn) {
        disconnect(m_contextDestroyConn);
        m_contextDestroyConn = {};
    }

    const bool hasResources = m_shaderProgram
                              || m_textureId != 0
                              || m_vbo.isCreated()
                              || m_vao.isCreated();
    if (!hasResources) {
        m_textureAllocated = false;
        m_textureSize = QSize();
        m_textureDirty = !m_frameData.empty();
        return;
    }

    QOpenGLContext *ctx = context();
    if (!ctx || !ctx->isValid()) {
        m_shaderProgram.reset();
        m_textureId = 0;
        m_textureAllocated = false;
        m_textureSize = QSize();
        m_textureDirty = !m_frameData.empty();
        return;
    }

    makeCurrent();
    if (QOpenGLContext::currentContext() == ctx) {
        if (m_textureId != 0) {
            glDeleteTextures(1, &m_textureId);
            m_textureId = 0;
        }
        if (m_vbo.isCreated()) {
            m_vbo.destroy();
        }
        if (m_vao.isCreated()) {
            m_vao.destroy();
        }
        m_shaderProgram.reset();
    } else {
        m_shaderProgram.reset();
        m_textureId = 0;
    }
    doneCurrent();

    m_textureAllocated = false;
    m_textureSize = QSize();
    // Preserve last CPU frame so reparenting (fullscreen toggle) re-uploads it immediately.
    m_textureDirty = !m_frameData.empty();
}

void VideoWidget::configureVertexAttributes()
{
    constexpr int stride = static_cast<int>(4 * sizeof(float));
    m_shaderProgram->enableAttributeArray(kPosAttrLocation);
    m_shaderProgram->setAttributeBuffer(kPosAttrLocation, GL_FLOAT,
                                        0, 2, stride);
    m_shaderProgram->enableAttributeArray(kTexCoordAttrLocation);
    m_shaderProgram->setAttributeBuffer(kTexCoordAttrLocation, GL_FLOAT,
                                        static_cast<int>(2 * sizeof(float)), 2, stride);
}

bool VideoWidget::copyTightly(const std::uint8_t *src,
                              int srcBytesPerLine,
                              int frameWidth,
                              int frameHeight,
                              bool flipVertically)
{
    if (!src || frameWidth <= 0 || frameHeight <= 0) {
        return false;
    }

    const std::size_t rowBytes = static_cast<std::size_t>(frameWidth) * 4u;
    if (srcBytesPerLine < 0 || static_cast<std::size_t>(srcBytesPerLine) < rowBytes) {
        return false;
    }

    const std::size_t totalBytes = rowBytes * static_cast<std::size_t>(frameHeight);
    if (m_frameData.size() != totalBytes) {
        m_frameData.resize(totalBytes);
    }

    const std::size_t srcStride = static_cast<std::size_t>(srcBytesPerLine);
    if (!flipVertically && srcStride == rowBytes) {
        std::memcpy(m_frameData.data(), src, totalBytes);
    } else {
        for (int row = 0; row < frameHeight; ++row) {
            const int srcRow = flipVertically ? (frameHeight - 1 - row) : row;
            const std::uint8_t *srcLine = src + static_cast<std::size_t>(srcRow) * srcStride;
            std::uint8_t *dstLine = m_frameData.data() + static_cast<std::size_t>(row) * rowBytes;
            std::memcpy(dstLine, srcLine, rowBytes);
        }
    }

    m_frameSize = QSize(frameWidth, frameHeight);
    return true;
}

void VideoWidget::uploadFrameIfNeeded()
{
    if (!m_textureDirty || m_frameData.empty() || m_frameSize.isEmpty()) {
        return;
    }

    if (m_textureId == 0) {
        glGenTextures(1, &m_textureId);
        if (m_textureId == 0) {
            return;
        }
    }

    glBindTexture(GL_TEXTURE_2D, m_textureId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    if (!m_textureAllocated || m_textureSize != m_frameSize) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     m_frameSize.width(), m_frameSize.height(), 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, m_frameData.data());
        m_textureSize = m_frameSize;
        m_textureAllocated = true;
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
                        m_frameSize.width(), m_frameSize.height(),
                        GL_RGBA, GL_UNSIGNED_BYTE, m_frameData.data());
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    m_textureDirty = false;
}
