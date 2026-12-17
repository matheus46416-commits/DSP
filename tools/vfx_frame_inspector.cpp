#include "LegacyBed.h"
#include <QApplication>
#include <QFile>
#include <QKeyEvent>
#include <QOpenGLBuffer>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLWidget>
#include <QTimer>
#include <memory>
using namespace dsp::legacy;
class Inspector final : public QOpenGLWidget, protected QOpenGLFunctions {
    Layer data;
    int index = 0;
    std::unique_ptr<QOpenGLShaderProgram> program;
    std::unique_ptr<QOpenGLTexture> atlas;
    QOpenGLBuffer buffer;

  public:
    explicit Inspector(Layer value) : data(std::move(value)) {
        resize(512, 512);
    }
    ~Inspector() override {
        if (!context())
            return;
        makeCurrent();
        buffer.destroy();
        atlas.reset();
        program.reset();
        doneCurrent();
    }
    void keyPressEvent(QKeyEvent *event) override {
        if (event->key() != Qt::Key_Left && event->key() != Qt::Key_Right)
            return;
        const int n = int(data.frames.size());
        index = (index + n + (event->key() == Qt::Key_Right ? 1 : -1)) % n;
        update();
    }
    void initializeGL() override {
        initializeOpenGLFunctions();
        program = std::make_unique<QOpenGLShaderProgram>();
        if (!program->addShaderFromSourceCode(
                QOpenGLShader::Vertex, "attribute vec4 a; varying vec2 uv; void main(){ uv=a.zw; "
                                       "gl_Position=vec4(a.x/40.,-a.y/40.,0.,1.); }") ||
            !program->addShaderFromSourceCode(QOpenGLShader::Fragment,
                                              "uniform sampler2D tex; varying vec2 uv; void "
                                              "main(){gl_FragColor=texture2D(tex,uv);}") ||
            !program->link() || !buffer.create())
            qFatal("GL initialization failed");
        atlas = std::make_unique<QOpenGLTexture>(data.atlas, QOpenGLTexture::DontGenerateMipMaps);
        atlas->setWrapMode(QOpenGLTexture::ClampToEdge);
        atlas->setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
    }
    void paintGL() override {
        glClearColor(.08f, .08f, .08f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        program->bind();
        atlas->bind(0);
        buffer.bind();
        buffer.allocate(data.frames[index].data(), sizeof(Quad));
        program->enableAttributeArray("a");
        program->setAttributeBuffer("a", GL_FLOAT, 0, 4, sizeof(Vertex));
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
        program->disableAttributeArray("a");
        buffer.release();
        atlas->release();
        program->release();
        setWindowTitle(QString("P2A  %1/%2").arg(index + 1).arg(data.frames.size()));
    }
};
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (argc < 3)
        return 1;
    QFile file(QString::fromLocal8Bit(argv[1]));
    bool ok = false;
    const int slot = QString::fromLatin1(argv[2]).toInt(&ok);
    if (!ok || !file.open(QIODevice::ReadOnly) || file.size() > 67108864)
        return 2;
    auto data = layer(file.readAll(), slot);
    if (!data)
        return 3;
    Inspector view(std::move(*data));
    view.show();
    if (app.arguments().contains("--check"))
        QTimer::singleShot(300, &view, [&] {
            const auto img = view.grabFramebuffer();
            if (!img.isNull()) {
                for (int y = 0; y < img.height(); ++y)
                    for (int x = 0; x < img.width(); ++x)
                        if (img.pixel(x, y) != img.pixel(0, 0)) {
                            app.exit(0);
                            return;
                        }
            }
            app.exit(4);
        });
    return app.exec();
}
