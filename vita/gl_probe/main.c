/* GLES2 probe on vitaGL: shader program + one triangle. Our code, written for this repo.
 * CI only compiles and links it (see .github/workflows/vitagl-check.yml). */
#include <stdint.h>
#include <stddef.h>
#include <GLES2/gl2.h>
#include <psp2/kernel/processmgr.h>

/* vitaGL's own entry points. vitaGL.h is not included: it brings its own GL types, which clash with GLES2. */
void vglInit(int legacy_pool_size);
void vglWaitVblankStart(unsigned char enable);
void vglSwapBuffers(unsigned char has_vblank);

static const char *VS =
    "attribute vec2 aPos;\n"
    "void main() { gl_Position = vec4(aPos, 0.0, 1.0); }\n";
static const char *FS =
    "precision mediump float;\n"
    "uniform vec4 uTint;\n"
    "void main() { gl_FragColor = uTint; }\n";

static GLuint build(GLenum type, const char *src)
{
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    return s;
}

int main(void)
{
    vglInit(0x800000);
    vglWaitVblankStart(GL_TRUE);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, build(GL_VERTEX_SHADER, VS));
    glAttachShader(prog, build(GL_FRAGMENT_SHADER, FS));
    glBindAttribLocation(prog, 0, "aPos");
    glLinkProgram(prog);
    glUseProgram(prog);

    GLuint vbo;
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    static const float tri[6] = { 0.0f, 0.6f, -0.6f, -0.6f, 0.6f, -0.6f };
    glBufferData(GL_ARRAY_BUFFER, sizeof tri, tri, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);

    glViewport(0, 0, 960, 544);
    for (int frame = 0; frame < 180; frame++) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glUniform4f(glGetUniformLocation(prog, "uTint"), 1.0f, 0.8f, 0.0f, 1.0f);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        vglSwapBuffers(GL_FALSE);
    }
    sceKernelExitProcess(0);
    return 0;
}
