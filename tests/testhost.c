// Host FFGL mínimo (Linux, EGL headless) para testar o PanelCut fora do Resolume.
// Uso: testhost <plugin.so> <input.rgba> <w> <h> <out.rgba> [idx=valor ...]
#include <GL/glew.h>
#include <EGL/egl.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

typedef union { uint32_t UIntValue; void* PointerValue; } FFMixed;
typedef FFMixed ( *PlugMain )( uint32_t, FFMixed, void* );
typedef struct { uint32_t ParameterNumber; FFMixed NewParameterValue; } SetParameterStruct;
typedef struct { char* address; uint32_t maxToWrite; } StrBuf;
typedef struct { uint32_t parameterNumber; StrBuf sb; } GetStr;
typedef struct { GLuint x, y, width, height; } Viewport;
typedef struct { uint32_t Width, Height, HardwareWidth, HardwareHeight; GLuint Handle; } Tex;
typedef struct { uint32_t numInputTextures; Tex** inputTextures; GLuint HostFBO; } ProcGL;

int main( int argc, char** argv )
{
	if( argc < 6 ) { fprintf( stderr, "args\n" ); return 1; }
	int W = atoi( argv[ 3 ] ), H = atoi( argv[ 4 ] );

	EGLDisplay dpy = eglGetDisplay( EGL_DEFAULT_DISPLAY );
	eglInitialize( dpy, NULL, NULL );
	EGLint ca[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
	EGLConfig cfg; EGLint n;
	eglChooseConfig( dpy, ca, &cfg, 1, &n );
	EGLint pa[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
	EGLSurface surf = eglCreatePbufferSurface( dpy, cfg, pa );
	eglBindAPI( EGL_OPENGL_API );
	EGLint cta[] = { EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 1,
	                 EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE };
	EGLContext ctx = eglCreateContext( dpy, cfg, EGL_NO_CONTEXT, cta );
	if( !ctx || !eglMakeCurrent( dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx ) ) { fprintf( stderr, "no ctx\n" ); return 1; }

	glewExperimental = GL_TRUE;
	GLenum ge = glewInit();
	if( ge != GLEW_OK && ge != 4 /*GLEW_ERROR_NO_GLX_DISPLAY*/ ) { fprintf( stderr, "glew %d\n", ge ); return 1; }
	glGetError();
	void* lib = dlopen( argv[ 1 ], RTLD_NOW );
	if( !lib ) { fprintf( stderr, "%s\n", dlerror() ); return 1; }
	PlugMain pm = (PlugMain)dlsym( lib, "plugMain" );
	FFMixed z = { 0 };
	pm( 34, z, NULL ); // INITIALISE_V2

	// textura de entrada
	unsigned char* in = malloc( W * H * 4 );
	FILE* f = fopen( argv[ 2 ], "rb" ); if( fread( in, 1, W * H * 4, f ) != (size_t)( W * H * 4 ) ) return 1; fclose( f );
	GLuint tin; glGenTextures( 1, &tin ); glBindTexture( GL_TEXTURE_2D, tin );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, in );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
	glBindTexture( GL_TEXTURE_2D, 0 );

	// FBO de saída
	GLuint tout, fbo;
	glGenTextures( 1, &tout ); glBindTexture( GL_TEXTURE_2D, tout );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	glBindTexture( GL_TEXTURE_2D, 0 );
	glGenFramebuffers( 1, &fbo ); glBindFramebuffer( GL_FRAMEBUFFER, fbo );
	glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tout, 0 );
	glViewport( 0, 0, W, H );
	glClearColor( 1, 0, 1, 1 ); glClear( GL_COLOR_BUFFER_BIT );

	Viewport vp = { 0, 0, (GLuint)W, (GLuint)H };
	FFMixed a; a.PointerValue = &vp;
	void* inst = pm( 18, a, NULL ).PointerValue; // INSTANTIATE_GL
	if( !inst || inst == (void*)(uintptr_t)0xFFFFFFFF ) { fprintf( stderr, "instantiate falhou (shader?)\n" ); return 2; }

	if( getenv( "VERBOSE" ) )
	{
		uint32_t np = pm( 4, z, NULL ).UIntValue;
		for( uint32_t i = 0; i < np; i++ )
		{
			char dn[ 64 ] = { 0 }, gr[ 64 ] = { 0 };
			GetStr g1 = { i, { dn, 63 } }, g2 = { i, { gr, 63 } };
			FFMixed a1; a1.UIntValue = i;
			FFMixed a2; a2.PointerValue = &g1;
			FFMixed a3; a3.PointerValue = &g2;
			const char* nm = (const char*)pm( 5, a1, NULL ).PointerValue;
			pm( 51, a2, inst ); pm( 50, a3, NULL );
			printf( "%2u %-14.16s | %-22s | %s\n", i, nm, dn, gr );
		}
	}
	for( int k = 6; k < argc; k++ )
	{
		unsigned idx; float v;
		if( sscanf( argv[ k ], "%u=%f", &idx, &v ) == 2 )
		{
			SetParameterStruct sp; sp.ParameterNumber = idx; memcpy( &sp.NewParameterValue.UIntValue, &v, 4 );
			FFMixed b; b.PointerValue = &sp;
			pm( 8, b, inst );
		}
	}

	Tex t = { (uint32_t)W, (uint32_t)H, (uint32_t)W, (uint32_t)H, tin };
	Tex* tp = &t;
	ProcGL pg = { 1, &tp, fbo };
	FFMixed c; c.PointerValue = &pg;
	uint32_t r = pm( 17, c, inst ).UIntValue;
	if( r != 0 ) { fprintf( stderr, "process falhou\n" ); return 3; }
	GLenum e = glGetError();
	if( e ) fprintf( stderr, "GL error 0x%x\n", e );

	unsigned char* out = malloc( W * H * 4 );
	glReadPixels( 0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, out );
	f = fopen( argv[ 5 ], "wb" ); fwrite( out, 1, W * H * 4, f ); fclose( f );
	pm( 19, z, inst );
	return 0;
}
