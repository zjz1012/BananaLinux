// Optional GLES2 postprocess for the DSCore KMS canvas. Load at runtime:
// the target supplies either private Mali libraries or system Mesa.
#pragma once
#include <sstream>

namespace dscore {
class Shader {
    using Ptr = void*;
    using U = unsigned;
    using I = int;
    Ptr egl{}, gl{}, display{}, context{}, surface{};
    U program{}, texture{};
    int width{}, height{};
    bool integer{}, failed{};
    std::vector<uint32_t> input, output;

    template<class T> bool load(T& fn, const char* name) {
        fn = reinterpret_cast<T>(dlsym(name[0] == 'e' ? egl : gl, name));
        return fn != nullptr;
    }
#define DS_API(F, R, ...) R (*F)(__VA_ARGS__){}
    DS_API(eglGetDisplay, Ptr, Ptr);
    DS_API(eglInitialize, U, Ptr,I*,I*);
    DS_API(eglChooseConfig, U, Ptr,const I*,Ptr*,I,I*);
    DS_API(eglCreateContext, Ptr, Ptr,Ptr,Ptr,const I*);
    DS_API(eglCreatePbufferSurface, Ptr, Ptr,Ptr,const I*);
    DS_API(eglMakeCurrent, U, Ptr,Ptr,Ptr,Ptr);
    DS_API(eglGetCurrentContext, Ptr);
    DS_API(eglGetCurrentDisplay, Ptr);
    DS_API(eglGetCurrentSurface, Ptr, I);
    DS_API(glCreateShader, U, U);
    DS_API(glShaderSource, void, U,I,const char* const*,const I*);
    DS_API(glCompileShader, void, U);
    DS_API(glGetShaderiv, void, U,U,I*);
    DS_API(glGetShaderInfoLog, void, U,I,I*,char*);
    DS_API(glCreateProgram, U);
    DS_API(glAttachShader, void, U,U);
    DS_API(glBindAttribLocation, void, U,U,const char*);
    DS_API(glLinkProgram, void, U);
    DS_API(glGetProgramiv, void, U,U,I*);
    DS_API(glUseProgram, void, U);
    DS_API(glGetUniformLocation, I, U,const char*);
    DS_API(glUniform1f, void, I,float);
    DS_API(glUniform2f, void, I,float,float);
    DS_API(glGenTextures, void, I,U*);
    DS_API(glBindTexture, void, U,U);
    DS_API(glTexParameteri, void, U,U,I);
    DS_API(glTexImage2D, void, U,I,I,I,I,I,U,U,const void*);
    DS_API(glTexSubImage2D, void, U,I,I,I,I,I,U,U,const void*);
    DS_API(glEnableVertexAttribArray, void, U);
    DS_API(glVertexAttribPointer, void, U,I,U,unsigned char,I,const void*);
    DS_API(glDrawArrays, void, U,I,I);
    DS_API(glReadPixels, void, I,I,I,I,U,U,void*);
    DS_API(glGetError, U);
    DS_API(glGetString, const unsigned char*, U);
#undef DS_API
    bool init(int w, int h) {
        egl = dlopen("/usr/lib/mali/libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
        if (egl) gl = dlopen("/usr/lib/mali/libGLESv2.so.2", RTLD_NOW | RTLD_LOCAL);
        else {
            egl = dlopen("libEGL.so.1", RTLD_NOW | RTLD_LOCAL);
            gl = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_LOCAL);
#ifdef DSCORE_SHADER_TEST
            if (!gl) gl = dlopen("libGL.so.1", RTLD_NOW | RTLD_LOCAL);
#endif
        }
        if (!egl || !gl) return false;
        if (!load(eglGetDisplay,"eglGetDisplay") ||
            !load(eglInitialize,"eglInitialize") ||
            !load(eglChooseConfig,"eglChooseConfig") ||
            !load(eglCreateContext,"eglCreateContext") ||
            !load(eglCreatePbufferSurface,"eglCreatePbufferSurface") ||
            !load(eglMakeCurrent,"eglMakeCurrent") ||
            !load(eglGetCurrentContext,"eglGetCurrentContext") ||
            !load(eglGetCurrentDisplay,"eglGetCurrentDisplay") ||
            !load(eglGetCurrentSurface,"eglGetCurrentSurface") ||
            !load(glCreateShader,"glCreateShader") ||
            !load(glShaderSource,"glShaderSource") ||
            !load(glCompileShader,"glCompileShader") ||
            !load(glGetShaderiv,"glGetShaderiv") ||
            !load(glGetShaderInfoLog,"glGetShaderInfoLog") ||
            !load(glCreateProgram,"glCreateProgram") ||
            !load(glAttachShader,"glAttachShader") ||
            !load(glBindAttribLocation,"glBindAttribLocation") ||
            !load(glLinkProgram,"glLinkProgram") ||
            !load(glGetProgramiv,"glGetProgramiv") ||
            !load(glUseProgram,"glUseProgram") ||
            !load(glGetUniformLocation,"glGetUniformLocation") ||
            !load(glUniform1f,"glUniform1f") ||
            !load(glUniform2f,"glUniform2f") ||
            !load(glGenTextures,"glGenTextures") ||
            !load(glBindTexture,"glBindTexture") ||
            !load(glTexParameteri,"glTexParameteri") ||
            !load(glTexImage2D,"glTexImage2D") ||
            !load(glTexSubImage2D,"glTexSubImage2D") ||
            !load(glEnableVertexAttribArray,"glEnableVertexAttribArray") ||
            !load(glVertexAttribPointer,"glVertexAttribPointer") ||
            !load(glDrawArrays,"glDrawArrays") ||
            !load(glReadPixels,"glReadPixels") ||
            !load(glGetError,"glGetError") ||
            !load(glGetString,"glGetString")) return false;
        display = eglGetDisplay(nullptr);
        if (!display || !eglInitialize(display,nullptr,nullptr)) {
            using GetPlatform = Ptr(*)(U,Ptr,const intptr_t*);
            GetPlatform platform;
            if (!load(platform,"eglGetPlatformDisplay")) return false;
            display = platform(0x31dd,nullptr,nullptr); // EGL_PLATFORM_SURFACELESS_MESA
            if (!display || !eglInitialize(display,nullptr,nullptr)) return false;
        }
        // ES2, pbuffer, RGBA8888
        const I attrs[] = {0x3040,4,0x3033,1,0x3024,8,0x3023,8,0x3022,8,0x3021,8,0x3038};
        Ptr config{};
        I count{};
        if (!eglChooseConfig(display,attrs,&config,1,&count) || !count) return false;
        const I version[] = {0x3098,2,0x3038}, size[] = {0x3057,w,0x3056,h,0x3038};
        context = eglCreateContext(display,config,nullptr,version);
        surface = eglCreatePbufferSurface(display,config,size);
        width = w;
        height = h;
        return context && surface;
    }

    U compile(U stage, const char* src) {
        U id = glCreateShader(stage);
        glShaderSource(id,1,&src,nullptr);
        glCompileShader(id);
        I ok{};
        glGetShaderiv(id,0x8b81,&ok);
        if (!ok) {
            char log[512]{};
            glGetShaderInfoLog(id,sizeof log,nullptr,log);
            fprintf(stderr,"DSCore GLSL: %s\n",log);
        }
        return ok ? id : 0;
    }

    bool prepare(const char* file) {
        struct stat st{};
        if (stat(file,&st) || !S_ISREG(st.st_mode) || st.st_size <= 0 || st.st_size > 262144) return false;
        std::ifstream in(file);
        std::string src(size_t(st.st_size),' ');
        if (!in.read(src.data(),st.st_size)) return false;
        integer = src.find("dsflip-viewport: integer") != std::string::npos;
        if (!integer && src.find("dsflip-viewport:") != std::string::npos) return false;
        for (size_t p = 0; (p = src.find("gl_FragCoord",p)) != std::string::npos; p += 12)
            src.replace(p,12,"dsf_coord()");
        // XRGB memory is BGRA. Read back RGBA and swap red/blue on copy.
        const std::string pre = "#define SWIZ(c) (c).bgra\nuniform highp float dsf_fch;\n"
            "#define dsf_coord() vec4(gl_FragCoord.x,dsf_fch-gl_FragCoord.y,gl_FragCoord.zw)\n";
        auto version = src.find_first_not_of(" \t\r\n");
        src.insert(version != std::string::npos && !src.compare(version,8,"#version") ?
                   src.find('\n',version)+1 : 0, pre);
        U vs = compile(0x8b31,"attribute vec2 pos,uv; varying vec2 v_texcoord;"
                               "void main(){gl_Position=vec4(pos,0.,1.);v_texcoord=uv;}");
        U fs = compile(0x8b30,src.c_str());
        if (!vs || !fs) return false;
        program = glCreateProgram();
        glAttachShader(program,vs);
        glAttachShader(program,fs);
        glBindAttribLocation(program,0,"pos");
        glBindAttribLocation(program,1,"uv");
        glLinkProgram(program);
        I linked{};
        glGetProgramiv(program,0x8b82,&linked);
        if (!linked) return false;
        glUseProgram(program);
        static const float quad[] = {-1,-1,0,0, 1,-1,1,0, -1,1,0,1, 1,1,1,1};
        for (U i=0;i<2;i++) {
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,2,0x1406,0,4*sizeof(float),quad+i*2);
        }
        glGenTextures(1,&texture);
        glBindTexture(0xde1,texture);
        for (U key : {0x2800,0x2801}) glTexParameteri(0xde1,key,0x2601); // linear
        for (U key : {0x2802,0x2803}) glTexParameteri(0xde1,key,0x812f); // clamp
        glTexImage2D(0xde1,0,0x1908,width,height,0,0x1908,0x1401,nullptr);
        glUniform2f(glGetUniformLocation(program,"u_texture_size"),width,height);
        // Full-panel touch coordinates: omit the inset on non-integral panels.
        int scale = std::max(1,std::min(width/256,height/192));
        glUniform2f(glGetUniformLocation(program,"u_output_size"),
                    integer ? scale*256 : width, integer ? scale*192 : height);
        glUniform1f(glGetUniformLocation(program,"dsf_fch"),height);
        output.resize(size_t(width)*height);
        fprintf(stderr,"DSCore GLSL: %s on %s\n",file,glGetString(0x1f01));
        return glGetError()==0;
    }

    bool render(const char* file, uint32_t* px,int w,int h,int pitch) {
        if (!context && !init(w,h)) return false;
        if (width!=w || height!=h) return false;
        Ptr old = eglGetCurrentContext(), d = eglGetCurrentDisplay();
        Ptr draw = eglGetCurrentSurface(0x3059), read = eglGetCurrentSurface(0x305a);
        if (!eglMakeCurrent(display,surface,surface,context)) return false;
        bool ok = program || prepare(file);
        if (ok) {
            if (pitch!=w) {
                input.resize(size_t(w)*h);
                for (int y=0;y<h;y++) memcpy(input.data()+y*w,px+y*pitch,w*4);
            }
            glTexSubImage2D(0xde1,0,0,0,w,h,0x1908,0x1401,pitch==w ? px : input.data());
            glDrawArrays(5,0,4);
            glReadPixels(0,0,w,h,0x1908,0x1401,output.data());
            ok = glGetError()==0;
        }
        if (!eglMakeCurrent(old ? d : display,draw,read,old) || !ok) return false;
        for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
            U v = output[y*w+x];
            px[y*pitch+x] = 0xff000000u | ((v&255)<<16) | (v&0xff00) | ((v>>16)&255);
        }
        return true;
    }
public:
    void apply(uint32_t* px,int w,int h,int pitch) {
        static const char* file = getenv("DSCORE_FRAG");
        if (!file || !*file || !px || w<=0 || h<=0 || pitch<w) return;
        static std::mutex lock;
        std::lock_guard<std::mutex> guard(lock);
        if (!failed && !render(file,px,w,h,pitch)) {
            failed = true;
            fprintf(stderr,"DSCore GLSL: bypassing %s, original canvas retained\n",file);
        }
    }
};
}
