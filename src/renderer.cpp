#include "renderer.hpp"
#include "atlas.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <stdexcept>
#include <zlib.h>
#if defined(__ANDROID__) || defined(__linux__)
#include <GLES3/gl3.h>
#define VERSION "#version 300 es\nprecision highp float;\n"
#else
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#define VERSION "#version 150\n"
#endif
namespace vrs {
static const char *backdropVS = R"(
out vec2 ndc;
void main(){
    ndc=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    gl_Position=vec4(ndc,1.,1.);
})";
static const char *backdropFS = R"(
in vec2 ndc;
uniform mat4 invVP;
uniform vec3 eye,center;
uniform float radius;
void main(){
    vec4 farPoint=invVP*vec4(ndc,1.,1.);
    vec3 ray=normalize(farPoint.xyz/farPoint.w-eye);
    float glow=exp(-4.*length(ray.xy-vec2(0.,.035)));
    vec3 c=mix(vec3(.036,.064,.10),vec3(.14,.234,.29),glow+.28*max(ray.y,0.));
    if(ray.y<-.001){
        vec2 p=(eye+ray*((-.42-eye.y)/ray.y)).xz;
        vec2 grid=p*6.;
        vec2 dist=abs(fract(grid-.5)-.5)/max(fwidth(grid),vec2(.001));
        float line=1.-min(min(dist.x,dist.y),1.);
        c+=vec3(.06,.12,.14)*line*exp(-length(p)*.92)*smoothstep(.04,.45,-ray.y);
        c+=vec3(.02,.045,.06)*smoothstep(.05,.8,-ray.y);
    }
    if(ray.y<-.01&&eye.y>center.y-radius-.052){
        vec2 p=(eye+ray*((center.y-radius-.052-eye.y)/ray.y)).xz-center.xz;
        float r=length(p)/radius;
        float aa=max(fwidth(r),.001);
        float disk=1.-smoothstep(1.18-aa,1.18+aa,r);
        float rim=1.-smoothstep(.004,.004+aa,abs(r-1.125));
        c=mix(c,vec3(.13,.205,.245)*(1.-.84*exp(-r*r*2.)),disk);
        c+=vec3(.18,.54,.47)*rim*.62;
    }
    frag=outputColor(c,1.);
})";
static const char *clayVS = R"(
in vec3 a,b;
uniform mat4 vp,model;
out vec3 normal,world,local;
void main(){
    vec4 p=model*vec4(a,1.);
    world=p.xyz; local=a; normal=mat3(model)*b; gl_Position=vp*p;
})";
static const char *clayFS = R"(
in vec3 normal,world,local;
uniform vec3 eye,albedo,hit,accent;
uniform float brush,mirror;
float ring(vec3 center){
    float d=length(local-center)/brush;
    float aa=max(fwidth(d),.002);
    return 1.-smoothstep(.012,.016+aa,abs(d-1.));
}
void main(){
    vec3 N=normalize(normal),V=normalize(eye-world);
    vec3 L=normalize(vec3(-.55,.78,.52));
    float key=max(0.,(dot(N,L)+.25)/1.25);
    float fill=max(0.,dot(N,normalize(vec3(.7,.28,.6))));
    float rim=pow(1.-max(0.,dot(N,V)),3.);
    float shine=pow(max(0.,dot(N,normalize(V+L))),24.);
    vec3 c=albedo*(vec3(.32,.29,.30)+.69*key+vec3(.11,.16,.2)*fill);
    c+=vec3(.17,.15,.13)*shine+vec3(.33,.47,.5)*rim*(.62+.35*N.y);
    c+=vec3(.32,.48,.53)*pow(max(0.,dot(N,normalize(vec3(.65,.65,-.46)))),4.);
    if(brush>0.){
        float mark=max(ring(hit),mirror*.75*ring(vec3(-hit.x,hit.yz)));
        c=mix(c,accent,mark);
    }
    frag=outputColor(c,1.);
})";
static const char *hudVS = R"(
in vec3 a,b;
in vec4 c,d;
uniform mat4 vp;
out vec3 color;
out vec4 tex,shape;
void main(){gl_Position=vp*vec4(a,1.);color=b;tex=c;shape=d;}
)";
static const char *hudFS = R"(
in vec3 color;
in vec4 tex,shape;
uniform sampler2D atlas;
void main(){
    float alpha;
    if(shape.w>.5) alpha=texture(atlas,tex.xy).r;
    else{
        vec2 q=abs(tex.zw)-shape.xy+shape.z;
        float sd=length(max(q,0.))+min(max(q.x,q.y),0.)-shape.z;
        alpha=clamp(.5-sd/max(.001,fwidth(sd)),0.,1.);
    }
    frag=outputColor(color,alpha);
})";

static GLuint program(const char *vs, const char *fs, bool srgb) {
    GLuint p = glCreateProgram();
    for (GLenum type : {GL_VERTEX_SHADER, GL_FRAGMENT_SHADER}) {
        GLuint s = glCreateShader(type);
        const char *header =
            srgb ? "out vec4 frag; vec4 outputColor(vec3 c,float a){return "
                   "vec4(pow(max(c,vec3(0)),vec3(2.2)),a);}\n"
                 : "out vec4 frag; vec4 outputColor(vec3 c,float a){return vec4(c,a);}\n";
        const char *source[] = {VERSION, type == GL_VERTEX_SHADER ? "" : header,
                                type == GL_VERTEX_SHADER ? vs : fs};
        glShaderSource(s, 3, source, nullptr);
        glCompileShader(s);
        GLint ok;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[2048];
            glGetShaderInfoLog(s, sizeof(msg), nullptr, msg);
            throw std::runtime_error(msg);
        }
        glAttachShader(p, s);
        glDeleteShader(s);
    }
    glBindAttribLocation(p, 0, "a");
    glBindAttribLocation(p, 1, "b");
    glBindAttribLocation(p, 2, "c");
    glBindAttribLocation(p, 3, "d");
    glLinkProgram(p);
    GLint ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048];
        glGetProgramInfoLog(p, sizeof(msg), nullptr, msg);
        throw std::runtime_error(msg);
    }
    return p;
}
static void matrix(unsigned prog, const char *name, mat4 m) {
    glUniformMatrix4fv(glGetUniformLocation(prog, name), 1, GL_FALSE, value_ptr(m));
}
static void color(unsigned prog, const char *name, vec3 v) {
    glUniform3fv(glGetUniformLocation(prog, name), 1, value_ptr(v));
}
static void scalar(unsigned prog, const char *name, float v) {
    glUniform1f(glGetUniformLocation(prog, name), v);
}
Renderer::Renderer(bool srgb) {
    bg = program(backdropVS, backdropFS, srgb);
    clay = program(clayVS, clayFS, srgb);
    hud = program(hudVS, hudFS, srgb);
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &normalBuffer);
    glGenBuffers(1, &indices);
    glGenBuffers(1, &stream);
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    std::vector<unsigned char> pixels(1024 * 512);
    uLongf bytes = pixels.size();
    if (uncompress(pixels.data(), &bytes, compressed, sizeof(compressed)) != Z_OK)
        throw std::runtime_error("atlas");
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 1024, 512, 0, GL_RED, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

struct Vertex {
    vec3 pos, color;
    vec4 uv, shape;
};
void Renderer::draw(const Studio &s, mat4 vp, vec3 eye) {
    glBindVertexArray(vao);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(bg);
    matrix(bg, "invVP", inverse(vp));
    color(bg, "eye", eye);
    color(bg, "center", s.pos);
    scalar(bg, "radius", s.scale);
    for (int i = 0; i < 4; i++)
        glDisableVertexAttribArray(i);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST);
    glUseProgram(clay);
    matrix(clay, "vp", vp);
    matrix(clay, "model", s.model());
    color(clay, "eye", eye);
    color(clay, "albedo", Studio::clay(s.material));
    color(clay, "hit", s.hit.p);
    scalar(clay, "brush", s.hit.valid ? s.size : -1.f);
    scalar(clay, "mirror", float(s.mirror));
    vec3 accent = s.brush == Cut ? vec3(1, .35, .25) : vec3(.45, 1, .84);
    color(clay, "accent", accent);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, indices);
    if (!revision)
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, s.mesh.faces.size() * sizeof(uvec3), s.mesh.faces.data(),
                     GL_STATIC_DRAW);
    for (unsigned i = 0; i < 2; i++) {
        glBindBuffer(GL_ARRAY_BUFFER, i ? normalBuffer : vbo);
        if (revision != s.mesh.revision) {
            auto &v = i ? s.mesh.n : s.mesh.p;
            glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(vec3), v.data(), GL_DYNAMIC_DRAW);
        }
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, 3, GL_FLOAT, GL_FALSE, 0, nullptr);
    }
    revision = s.mesh.revision;
    glDrawElements(GL_TRIANGLES, GLsizei(s.mesh.faces.size() * 3), GL_UNSIGNED_INT, nullptr);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(hud);
    matrix(hud, "vp", vp);
    glBindTexture(GL_TEXTURE_2D, atlas);
    std::vector<Vertex> data;
    data.reserve(6 * s.ui.size() + 12);
    auto quad = [&](vec3 center, vec3 right, vec3 down, vec2 size, vec3 color, float r, int id) {
        vec2 cell(id % 16, id / 16);
        for (int i : {0, 1, 2, 2, 1, 3}) {
            vec2 uv(i & 1, i >> 1), q = (uv - .5f) * size;
            data.push_back({center + right * q.x + down * q.y, color,
                            vec4((cell + uv) / vec2(16, 8), q), vec4(size * .5f, r, float(id >= 0))});
        }
    };
    for (auto &q : s.ui)
        quad(q.model[3], q.model[0], q.model[1], q.size, q.color, q.corner, q.glyph);
    if (s.distance > 0) {
        auto end = s.pointer.o + s.pointer.d * s.distance;
        if (s.vr) {
            vec3 lateral = cross(s.pointer.d, eye - end);
            if (length(lateral) > .0001f)
                quad((s.pointer.o + end) * .5f, normalize(lateral), s.pointer.d, {.0013f, s.distance},
                     vec3(.48, .71, .73), 0, -1);
        }
        vec3 forward = normalize(eye - end);
        vec3 right = cross(vec3(0, 1, 0), forward);
        if (length(right) > .001f) {
            right = normalize(right);
            for (float r : {.0043f, .0027f})
                quad(end, right, cross(forward, right), vec2(2 * r),
                     r > .003f ? vec3(.05, .1, .12) : accent, r, -1);
        }
    }
    glBindBuffer(GL_ARRAY_BUFFER, stream);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STREAM_DRAW);
    const size_t offsets[] = {0, offsetof(Vertex, color), offsetof(Vertex, uv),
                              offsetof(Vertex, shape)};
    for (int i = 0; i < 4; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, i < 2 ? 3 : 4, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void *)offsets[i]);
    }
    glDrawArrays(GL_TRIANGLES, 0, GLsizei(data.size()));
}
} // namespace vrs
