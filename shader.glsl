#version 330 core
in vec2 uv;
out vec4 FragColor;

uniform sampler2D landTex;
uniform sampler2D waterTex;
uniform sampler2D textTex;
uniform ivec4 textRect;
uniform vec2 texelSize;

vec3 get_land_col(float h) {
	float nr=255.0;
	float ng=0.0;
	float nb=255.0;
	if (h<-0.2) {
		// 101,83,83->45,44,44
		float d=(h+1.0)/1.2;
		nr=45.0+d*56.0;
		ng=44.0+d*39.0;
		nb=44.0+d*39.0;
	} else if (h<0.4) {
		// 82,173,49->59,125,35
		float d=(h+1.0)/1.4;
		nr=59.0+d*23.0;
		ng=125.0+d*48.0;
		nb=35.0+d*14.0;
	} else if (h<0.7) {
		// 45,44,44->101,83,83 (+30)
		float d=(h+1.0)/1.7;
		nr=45.0+30.0+d*56.0;
		ng=44.0+30.0+d*39.0;
		nb=44.0+30.0+d*39.0;
	} else {
		// 45,44,44->101,83,83 (+120)
		float d=(h+1.0)/1.7;
		nr=45.0+120.0+d*56.0;
		ng=44.0+120.0+d*39.0;
		nb=44.0+120.0+d*39.0;
	}
	return clamp(vec3(nr,ng,nb)/255.0,0.0,1.0);
}

vec4 get_water_col(float h) {
	float nr=0.0;
	float ng=0.0;
	float nb=255.0;
	float na=0.0;
	if (h>0.001) {
		nr=max(0.0,40.0-h*30.0-40);
		ng=max(40.0,190.0-h*120.0-40);
		nb=max(120.0,255.0-h*80.0-40);
		na=min(240.0,100.0+h*250.0);
	}
	return vec4(nr,ng,nb,na)/255.0;
}

void main() {
	float h=texture(landTex,uv).r;
	float w=texture(waterTex,uv).r;
	float h_tl=texture(landTex,uv-texelSize).r;
	float light=clamp(1.0+(h-h_tl)*2.5,0.6,1.3);
	vec3 col=get_land_col(h)*light;
	vec4 colw=get_water_col(w);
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
	ivec2 sp=ivec2(gl_FragCoord.x,float(sz.y*2)-gl_FragCoord.y); //2=c_sz
	if (sp.x>=textRect.x && sp.x<textRect.x+textRect.z && sp.y>=textRect.y && sp.y<textRect.y+textRect.w) {
		vec2 tuv=vec2(sp-textRect.xy)/vec2(textRect.zw);
		vec4 tcol=texture(textTex,tuv);
		col=mix(col,tcol.rgb,tcol.a);
	}
	FragColor=vec4(col,1.0);
}