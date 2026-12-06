#include "gl_utils.hpp"
#include "scene.hpp"

#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <algorithm>

// 0 = accumulation temporelle (approche A), 1 = vecteur vitesse (approche B)
static int gMode = 1;
static float gAlpha = 0.25f;
static float gIntensity = 1.0f;

void keyCallback(GLFWwindow*, int key, int, int action, int)
{
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    if (key == GLFW_KEY_1) gMode = 0;
    if (key == GLFW_KEY_2) gMode = 1;
    if (key == GLFW_KEY_EQUAL || key == GLFW_KEY_KP_ADD)
    {
        if (gMode == 0) gAlpha = std::min(1.f, gAlpha * 1.15f);
        else gIntensity *= 1.15f;
    }
    if (key == GLFW_KEY_MINUS || key == GLFW_KEY_KP_SUBTRACT)
    {
        if (gMode == 0) gAlpha = std::max(0.05f, gAlpha / 1.15f);
        else gIntensity = std::max(0.05f, gIntensity / 1.15f);
    }
}

int main()
{
    const int W = 1280;
    const int H = 720;
    int testing = 0;
    GLFWwindow* window = initWindow(W, H, "TP1 exercice 3 - motion blur (A/B)");
    if (!window) return 1;
    glfwSetKeyCallback(window, keyCallback);

    Scene scene;
    scene.init(false);
    GLuint temporalProg = loadRenderProgram("fullscreen.vert", "temporal.frag");
    GLuint velocityProg = loadRenderProgram("fullscreen.vert", "velocity.frag");
    GLuint emptyVao = makeEmptyVAO();

    GLuint color = createColorTexture(W, H, GL_RGBA8);
    GLuint depth = createDepthTexture(W, H);
    GLuint fbo = createFBOColorDepth(color, depth, true);

    // Historique pour l'approche A (une frame precedente)
    GLuint history1 = createColorTexture(W, H, GL_RGBA8);
    GLuint history2 = createColorTexture(W, H, GL_RGBA8);
    GLuint history3 = createColorTexture(W, H, GL_RGBA8);
    GLuint history4 = createColorTexture(W, H, GL_RGBA8);
    GLuint history5 = createColorTexture(W, H, GL_RGBA8);
    GLuint history6 = createColorTexture(W, H, GL_RGBA8);
    GLuint history7 = createColorTexture(W, H, GL_RGBA8);
    GLuint history8 = createColorTexture(W, H, GL_RGBA8);
    bool hasHistory = false;

    glm::mat4 prevViewProj(1.f);
    bool hasPrev = false;

    while (!glfwWindowShouldClose(window))
    {
        float time = static_cast<float>(glfwGetTime());
        float aspect = static_cast<float>(W) / static_cast<float>(H);
        glm::mat4 view = scene.defaultView(time);
        glm::mat4 proj = scene.defaultProj(aspect);
        glm::mat4 viewProj = proj * view;

        // Passe scene -> FBO
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, W, H);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.08f, 0.09f, 0.12f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        scene.draw(view, proj, time);

        // Post-process -> ecran
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, W, H);
        glDisable(GL_DEPTH_TEST);
        glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray(emptyVao);

        if (gMode == 0)
        {
            // Approche A : accumulation temporelle
            glUseProgram(temporalProg);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, color);
            glUniform1i(glGetUniformLocation(temporalProg, "uCurrent"), 0);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, history1);
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_2D, history2);
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, history3);
            glActiveTexture(GL_TEXTURE4);
            glBindTexture(GL_TEXTURE_2D, history4);
            glActiveTexture(GL_TEXTURE5);
            glBindTexture(GL_TEXTURE_2D, history5);
            glActiveTexture(GL_TEXTURE6);
            glBindTexture(GL_TEXTURE_2D, history6);
            glActiveTexture(GL_TEXTURE7);
            glBindTexture(GL_TEXTURE_2D, history7);
            glActiveTexture(GL_TEXTURE8);
            glBindTexture(GL_TEXTURE_2D, history8);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory1"), 1);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory2"), 2);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory3"), 3);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory4"), 4);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory5"), 5);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory6"), 6);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory7"), 7);
            glUniform1i(glGetUniformLocation(temporalProg, "uHistory8"), 8);
            glUniform1f(glGetUniformLocation(temporalProg, "uAlpha"), gAlpha);
            glUniform1i(glGetUniformLocation(temporalProg, "uHasHistory"), hasHistory ? 1 : 0);
            glDrawArrays(GL_TRIANGLES, 0, 3);

            // DONE : copier color -> history pour la frame suivante
            //        (glCopyImageSubData, ou blit via un FBO)
            // Exemple attendu :
            //   glCopyImageSubData(color, GL_TEXTURE_2D, 0, 0, 0, 0,
            //                      history, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
            //   hasHistory = true;
            if (testing == 0)
            {
                glCopyImageSubData(history7, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history8, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history6, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history7, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history5, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history6, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history4, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history5, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history3, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history4, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history2, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history3, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(history1, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history2, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                glCopyImageSubData(color, GL_TEXTURE_2D, 0, 0, 0, 0,
                               history1, GL_TEXTURE_2D, 0, 0, 0, 0, W, H, 1);
                hasHistory = true;
                testing = 5;
            }
            testing --;
        }
        else
        {
            // Approche B : vecteur vitesse
            glUseProgram(velocityProg);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, color);
            glUniform1i(glGetUniformLocation(velocityProg, "uColor"), 0);
            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, depth);
            glUniform1i(glGetUniformLocation(velocityProg, "uDepth"), 1);
            glm::mat4 invProj = glm::inverse(proj);
            glm::mat4 invView = glm::inverse(view);
            glUniformMatrix4fv(glGetUniformLocation(velocityProg, "uInvProj"), 1, GL_FALSE,
                               glm::value_ptr(invProj));
            glUniformMatrix4fv(glGetUniformLocation(velocityProg, "uInvView"), 1, GL_FALSE,
                               glm::value_ptr(invView));
            glUniformMatrix4fv(glGetUniformLocation(velocityProg, "uPrevViewProj"), 1, GL_FALSE,
                               glm::value_ptr(hasPrev ? prevViewProj : viewProj));
            glUniform1f(glGetUniformLocation(velocityProg, "uIntensity"), gIntensity);
            glUniform1i(glGetUniformLocation(velocityProg, "uSamples"), 12);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }

        prevViewProj = viewProj;
        hasPrev = true;
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    return 0;
}
