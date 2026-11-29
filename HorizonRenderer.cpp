#include "HorizonView.h"
#include "matrices.h"

#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QQuickOpenGLUtils>
#include <QtMath>

#include <jibbs/mesh/AssimpMeshManager.h>
#include <jibbs/mesh/meshloader.h>

#include <algorithm>
#include <cmath>

namespace {

class HorizonRenderer final : public QQuickFramebufferObject::Renderer, private QOpenGLFunctions
{
public:
    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override;
    void synchronize(QQuickFramebufferObject* item) override;
    void render() override;

private:
    void initialize();

    std::shared_ptr<QtTextureManager> _textures = std::make_shared<QtTextureManager>("horizon");
    std::shared_ptr<AssimpMeshManager> _meshes = std::make_shared<AssimpMeshManager>();
    std::unique_ptr<meshLoader> _scene;
    OpenGLShaderProgram _shaderProgram;
    matrices _pipeline;
    float _pitch = 0.0f;
    float _bank = 0.0f;
    bool _loading = true;
    bool _shaderReady = false;
};

QOpenGLFramebufferObject* HorizonRenderer::createFramebufferObject(const QSize& size)
{
    QOpenGLFramebufferObjectFormat format;
    format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
    return new QOpenGLFramebufferObject(size, format);
}

void HorizonRenderer::synchronize(QQuickFramebufferObject* item)
{
    const auto* horizon = static_cast<const HorizonView*>(item);
    _pitch = horizon->pitch();
    _bank = horizon->bank();
}

void HorizonRenderer::initialize()
{
    initializeOpenGLFunctions();
    _shaderReady = _shaderProgram.loadSrc(readAllRP("shaders/vertex.vert"),
                                          readAllRP("shaders/fragment.frag"));
    const QString modelPath = ResourcePath("aiHorizon/output.obj");
    _scene = std::make_unique<meshLoader>(_textures, _meshes);
    _scene->load(modelPath);
    auto model = _meshes->getSceneIfExist(modelPath);
    if (model) {
        QObject::connect(model.get(), &sceneLoader::onLoaded, _scene.get(),
                         [this] { _loading = false; });
    } else {
        _loading = false;
    }
}

void HorizonRenderer::render()
{
    if (!_scene)
        initialize();

    const QSize size = framebufferObject()->size();
    glViewport(0, 0, size.width(), size.height());
    glDisable(GL_SCISSOR_TEST);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.055f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

    if (_loading) {
        // Keep frames flowing so the render thread can receive the model load completion.
        update();
    }

    const auto& meshes = _scene->getMeshes();
    if (!_shaderReady || meshes.empty()) {
        QQuickOpenGLUtils::resetOpenGLState();
        return;
    }

    const float aspect = float(size.width()) / size.height();
    // Fit the instrument to the shorter side in both portrait and landscape.
    const float verticalFov = qRadiansToDegrees(2.0f * std::atan(
        std::tan(qDegreesToRadians(37.5f)) / std::min(aspect, 1.0f)));
    _pipeline.perspective(verticalFov, aspect, 1.0f, 1000.0f);
    static const QVector3D cameraPosition(-3, 10, 25);

    _shaderProgram.use();

    _pipeline.matrixMode(matrixModes::VIEW_MATRIX);
    _pipeline.loadIdentity();

    glUniform3f(glGetUniformLocation(_shaderProgram.getProgramID(), "lightPos"), 0, 1, 2 );

    glUniform3f(glGetUniformLocation(_shaderProgram.getProgramID(), "cameraPosition"),
                cameraPosition.x(), cameraPosition.y(), cameraPosition.z());

    _pipeline.matrixMode(matrixModes::MODEL_MATRIX);
    _pipeline.loadIdentity();

    _pipeline.translate(0, 0, -6.8f);
    _pipeline.updateMatrices(_shaderProgram.getProgramID());

    for( const auto& mesh: meshes)
    {
        bool transformationChanged(false);

        if( mesh->name() == "secondary_ai_color_Disk")
        {
            transformationChanged = true;

            _pipeline.pushMatrix();

            _pipeline.rotateZ(-_bank);
            _pipeline.translate(0, _pitch / 20.0f, 0);
        }

        if( mesh->name() == "secondary_ai_color_Housing__Orange")
        {
            transformationChanged = true;
            _pipeline.pushMatrix();
            _pipeline.rotateZ(-_bank);
        }

        if(transformationChanged)
        {
            _pipeline.updateMatrices(_shaderProgram.getProgramID());
        }

        mesh.draw(_shaderProgram);

        if(transformationChanged)
        {
            _pipeline.popMatrix();
            _pipeline.updateMatrices(_shaderProgram.getProgramID());
        }
    }

    _shaderProgram.useDefault();

    QQuickOpenGLUtils::resetOpenGLState();
}

} // namespace

QQuickFramebufferObject::Renderer* HorizonView::createRenderer() const
{
    return new HorizonRenderer;
}
