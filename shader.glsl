#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform sampler2D landTex;
uniform sampler2D waterTex;
uniform sampler2D cloudTex;
uniform vec2 texelSize;

vec3 get_land_col(float h) {
	float nr=255.0;
	float ng=0.0;
	float nb=255.0;
	if (h<0.1) {
		// 101,83,83->45,44,44
		float d=(h+1.0)/1.1;
		nr=45.0+d*56.0;
		ng=44.0+d*39.0;
		nb=44.0+d*39.0;
	} else if (h<0.5) {
		// 82,173,49->59,125,35
		float d=(h+1.0)/1.5;
		nr=59.0+d*23.0;
		ng=125.0+d*48.0;
		nb=35.0+d*14.0;
	} else {
		// 45,44,44->101,83,83 (+30)
		float d=(h+1.0)/1.8;
		nr=45.0+30.0+d*56.0;
		ng=44.0+30.0+d*39.0;
		nb=44.0+30.0+d*39.0;
	}
	return clamp(vec3(nr,ng,nb)/255.0,0.0,1.0);
}

vec4 get_water_col(float h, float lh) {
	float nr=0.0;
	float ng=0.0;
	float nb=255.0;
	float na=0.0;
	ivec2 sz=textureSize(landTex,0);
	ivec2 pos=ivec2(uv*vec2(sz));
	if (h>0.001) {
		if (lh>0.7) {
			nr=255.0;
			ng=255.0;
			nb=255.0;
			na=min(245.0,165.0+h*250.0);
		} else {
			nr=max(25.0,70.0-h*56.0);
			ng=max(75.0,185.0-h*137.5);
			nb=max(140.0,195.0-h*68.75);
			na=min(245.0,165.0+h*250.0);
		}
	}
	return vec4(nr,ng,nb,na)/255.0;
}

void main() {
	float h=texture(landTex,uv).r;
	float w=texture(waterTex,uv).r;
	float p=texture(cloudTex,uv).r;
	float h_tl=texture(landTex,uv-texelSize).r;
	float light=clamp(1.0+(h-h_tl)*2.5,0.6,1.3);
	vec3 col=get_land_col(h)*light;
	vec4 colw=get_water_col(w,h);
	ivec2 sz=textureSize(landTex,0);
	ivec2 pos=ivec2(uv*vec2(sz));
	if (colw.a>0.0) {
		col=mix(col,colw.rgb,colw.a);
	} else {
    	for (int s=1; s<3; s++) {
			if (pos.x+s>=sz.x||pos.y+s>=sz.y) continue;
			if (texelFetch(landTex,ivec2(pos.x+s,pos.y+s),0).r>texelFetch(landTex,ivec2(pos.x,pos.y),0).r) {
				col=mix(col,vec3(0,0,0),0.2);
				break;
			}
		}
	}
	if (pos.x+10>=sz.x||pos.y-10<0) {} else {
		if (texelFetch(cloudTex,ivec2(pos.x+10,pos.y-10),0).r>0.35)
    		col=mix(col,vec3(0,0,0),0.3);
	}
	if (texelFetch(cloudTex,pos,0).r>0.35) {
    	col=mix(col,vec3(1,1,1),max(0.0,texelFetch(cloudTex,ivec2(pos.x,pos.y),0).r-0.3));
	}
	FragColor=vec4(col,1.0);
}