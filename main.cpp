#include <bits/stdc++.h>
#include <SDL2/SDL.h>
#include "PerlinNoise.hpp"
#include <GL/glew.h>
#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_IMPLEMENTATION
#define NK_SDL_GL3_IMPLEMENTATION
#include "nuklear.h"
#include "nuklear_sdl_gl3.h"

const char* v_src = R"(
	#version 330 core
	out vec2 uv;
	void main() {
		vec2 pos=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
		uv=vec2(pos.x,1.0-pos.y);
		gl_Position=vec4(pos*2.0-1.0,0.0,1.0);
	}
)";

using namespace std;
using namespace chrono;
random_device rd;  
mt19937 mt(rd());
siv::PerlinNoise::seed_type seed;
siv::PerlinNoise::seed_type cloud_seed=mt();
const int w_w=160*3;
const int w_h=120*3;
const int c_sz=3;
array<array<double,w_w+1>,w_h+1> waterh={};
array<array<double,w_w+1>,w_h+1> landh={};
array<array<double,w_w+1>,w_h+1> cloudh={};

const char* f_src;
string f_str;
void load_shader() {
	string line;
	f_str.clear();
	ifstream in("shader.glsl");
	while (getline(in, line)) {
		f_str+=line+"\n";
	}
	f_src=f_str.c_str();
}
void updt_water() {
	for (int y=1; y<=w_h; y++) {
		for (int x=1; x<=w_w; x++) {
			if (waterh[y][x]<0.0001) {
				waterh[y][x]=0;
				continue;
			}
			if (landh[y][x]>0.7) {
				continue;
			}
			if (landh[y][x]<-0.2) {
				waterh[y][x]*=0.99999;
			} else {
				waterh[y][x]*=0.9999;
			}
			double v=0;
			double f=waterh[y][x];
			for (int dy=-1; dy<=1; dy++) {
				for (int dx=-1; dx<=1; dx++) {
					int yy=y+dy;
					int xx=x+dx;
					if (yy>=1&&yy<=w_h&&xx>=1&&xx<=w_w) {
						double k=landh[y][x]+waterh[y][x]-(landh[yy][xx]+waterh[yy][xx]);
						if (k>0) {
							v+=k;
						}
					}
				}
			}
			if (v==0) continue;
			for (int dy=-1; dy<=1; dy++) {
				for (int dx=-1; dx<=1; dx++) {
					int yy=y+dy;
					int xx=x+dx;
					if (yy>=1&&yy<=w_h&&xx>=1&&xx<=w_w) {
						double k=landh[y][x]+waterh[y][x]-(landh[yy][xx]+waterh[yy][xx]);
						if (k>0&&waterh[yy][xx]<1.0) {
							double m=min(f,v*0.5)*(k/v);
							waterh[y][x]-=m;
							waterh[yy][xx]+=m*0.999;
							landh[y][x]-=0.001*m;
							landh[yy][xx]-=0.001*m;
							landh[y][x]=max(-1.0,landh[y][x]);
							landh[yy][xx]=max(-1.0,landh[yy][xx]);
						}
					}
				}
			}
		}
	}
}

void gen_land(vector<float> &land_buf) {
	seed=mt();
	const siv::PerlinNoise perlin{seed};
	for (int y=1; y<=w_h; y++) {
		for (int x=1; x<=w_w; x++) {
			double noise=perlin.octave2D_01((x*0.012),(y*0.012),4);
			noise=pow(noise,0.75);
			landh[y][x]=clamp((noise*2.0)-1.0,-1.0,1.0);
			landh[y][x]=clamp((noise*2.0)-1.0,-1.0,1.0);
			land_buf[(y-1)*w_w+(x-1)]=landh[y][x];
		}
	}
}
double cloudx=0;
double cloudy=0;
void gen_cloud() {
	seed=cloud_seed;
	const siv::PerlinNoise perlin{seed};
	for (int y=1; y<=w_h; y++) {
		for (int x=1; x<=w_w; x++) {
			double noise=perlin.octave2D_01(((x+cloudx)*0.01),((y+cloudy)*0.01),4);
			if (noise<0.7)
				cloudh[y][x]=0.0;
			else {
				cloudh[y][x]=noise;
			}
		}
	}
	cloudy+=0.1;
	cloudx+=0.3;
}
int main(int argc, char* argv[]) {
	load_shader();
	SDL_Init(SDL_INIT_VIDEO);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
	SDL_Window* window=SDL_CreateWindow("Terra",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,w_w*c_sz,w_h*c_sz,SDL_WINDOW_OPENGL);
	SDL_GLContext ctx=SDL_GL_CreateContext(window);
	SDL_GL_SetSwapInterval(1);

	glewExperimental=GL_TRUE;
	glewInit();
	struct nk_context* nk=nk_sdl_init(window);
	struct nk_font_atlas* atlas;
	nk_sdl_font_stash_begin(&atlas);
	nk_sdl_font_stash_end();

	GLuint vs=glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vs,1,&v_src,nullptr);
	glCompileShader(vs);

	GLuint fs=glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fs,1,&f_src,nullptr);
	glCompileShader(fs);

	GLuint prog=glCreateProgram();
	glAttachShader(prog,vs);
	glAttachShader(prog,fs);
	glLinkProgram(prog);
	glUseProgram(prog);

	GLuint vao;
	glGenVertexArrays(1,&vao);
	glBindVertexArray(vao);

	vector<float> land_buf(w_w*w_h);
	vector<float> water_buf(w_w*w_h);
	vector<float> cloud_buf(w_w*w_h);

	GLuint landTex, waterTex, cloudTex;
	glGenTextures(1,&landTex);
	glBindTexture(GL_TEXTURE_2D,landTex);
	glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,w_w,w_h,0,GL_RED,GL_FLOAT,nullptr);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);

	glGenTextures(1,&waterTex);
	glBindTexture(GL_TEXTURE_2D,waterTex);
	glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,w_w,w_h,0,GL_RED,GL_FLOAT,nullptr);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);

	glGenTextures(1,&cloudTex);
	glBindTexture(GL_TEXTURE_2D,cloudTex);
	glTexImage2D(GL_TEXTURE_2D,0,GL_R32F,w_w,w_h,0,GL_RED,GL_FLOAT,nullptr);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);

	glUniform1i(glGetUniformLocation(prog,"landTex"),0);
	glUniform1i(glGetUniformLocation(prog,"waterTex"),1);
	glUniform1i(glGetUniformLocation(prog, "cloudTex"),2);
	glUniform2f(glGetUniformLocation(prog,"texelSize"),1.0f/w_w,1.0f/w_h);

	bool exit=false;
	gen_land(land_buf);
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D,landTex);
	glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w_w,w_h,GL_RED,GL_FLOAT,land_buf.data());

	SDL_Event event;
	int msx=0;
	int msy=0;
	bool down=false;
	int btn=0;
	const double step=1.0/240;
	double acc=0;
	auto last=steady_clock::now();
	while (!exit) {
		auto start_cloud=high_resolution_clock::now();
		gen_cloud();
		auto stop_cloud=high_resolution_clock::now();
		nk_input_begin(nk);
		while (SDL_PollEvent(&event)) {
			nk_sdl_handle_event(&event);
			if (event.type==SDL_QUIT) {
				exit=true;
			}
			if (event.type==SDL_MOUSEMOTION) {
				msx=event.motion.x;
				msy=event.motion.y;
			}
			if (event.type==SDL_MOUSEBUTTONDOWN&&!nk_window_is_any_hovered(nk)) {
				down=true;
				btn=event.button.button;
			}
			if (event.type==SDL_MOUSEBUTTONUP) {
				down=false;
			}
			if (event.type==SDL_MOUSEBUTTONDOWN||event.type==SDL_MOUSEMOTION) {
				if (down) {
					for (int i=msy; i<=msy+10*c_sz; i++) {
						for (int j=msx; j<=msx+10*c_sz; j++) {
							int wy=i/c_sz+1;
							int wx=j/c_sz+1;
							if (wy>=1&&wy<=w_h&&wx>=1&&wx<=w_w) {
								if (btn==SDL_BUTTON_RIGHT) {
									landh[wy][wx]=min(landh[wy][wx]+0.02,1.0);
								} else if (btn==SDL_BUTTON_MIDDLE) {
									landh[wy][wx]=max(landh[wy][wx]-0.02,-1.0);
								} else if (btn==SDL_BUTTON_LEFT) {
									if (waterh[wy][wx]<0.5)
									waterh[wy][wx]=min(waterh[wy][wx]+0.02,0.5);
								}
							}
						}
					}
				}
			} 
		}
		nk_input_end(nk);
		auto start_draw=high_resolution_clock::now();
		for (int y=1; y<=w_h; y++) {
			for (int x=1; x<=w_w; x++) {
				land_buf[(y-1)*w_w+(x-1)]=landh[y][x];
				water_buf[(y-1)*w_w+(x-1)]=waterh[y][x];
				cloud_buf[(y-1)*w_w+(x-1)]=cloudh[y][x];
			}
		}
		glUseProgram(prog);
		glBindVertexArray(vao);
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D,landTex);
		glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w_w,w_h,GL_RED,GL_FLOAT,land_buf.data());
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D,waterTex);
		glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w_w,w_h,GL_RED,GL_FLOAT,water_buf.data());
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D,cloudTex);
		glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w_w,w_h,GL_RED,GL_FLOAT,cloud_buf.data());
		glDrawArrays(GL_TRIANGLES,0,3);
		auto stop_draw=high_resolution_clock::now();
		auto start_water=high_resolution_clock::now();
		auto now=steady_clock::now();
		acc+=duration<double>(now-last).count();
		last=now;
		acc=min(acc,0.05);
		while (acc>=step) {
			updt_water();
			acc-=step;
		}
		for (int y=1; y<=w_h; y++) {
			for (int x=1; x<=w_w; x++) {
				if (cloudh[y][x]>0.0) {
					waterh[y][x]+=cloudh[y][x]*0.0005;
				}
			}
		}
		auto stop_water=high_resolution_clock::now();
		if (nk_begin(nk,"Debug",nk_rect(10,10,200,120),NK_WINDOW_BORDER|NK_WINDOW_TITLE|NK_WINDOW_MOVABLE|NK_WINDOW_MINIMIZABLE)) {
			nk_layout_row_dynamic(nk,25,1);
			nk_label(nk,("Draw: "+to_string(duration_cast<microseconds>(stop_draw-start_draw).count())+"us").c_str(),NK_TEXT_LEFT);
			nk_label(nk,("Water: "+to_string(duration_cast<microseconds>(stop_water-start_water).count())+"us").c_str(),NK_TEXT_LEFT);
			nk_label(nk,("Clouds: "+to_string(duration_cast<microseconds>(stop_cloud-start_cloud).count())+"us").c_str(),NK_TEXT_LEFT);
		}
		nk_end(nk);
		nk_sdl_render(NK_ANTI_ALIASING_ON,512*1024,128*1024);;
		SDL_GL_SwapWindow(window);
	}
	SDL_GL_DeleteContext(ctx);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}