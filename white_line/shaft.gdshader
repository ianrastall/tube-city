shader_type spatial;
render_mode unshaded,cull_disabled;
uniform bool end_wall = false;
uniform float radius;
uniform float depth;
uniform float bore;
uniform vec2 center0;
uniform vec2 center1 = vec2(6000.);
uniform vec2 center2 = vec2(6000.);
uniform vec3 tint0;
uniform vec3 tint1;
uniform vec3 tint2;
varying vec2 plane;
void vertex() {
	if (!end_wall) {
		VERTEX.xy=normalize(VERTEX.xy)*radius;
		VERTEX.z=-UV.y*depth;
		UV.y*=depth;
	}
	plane = VERTEX.xy;
}
float repeat_d(float x,float p) { return abs(fract(x/p+0.5)-0.5)*p; }
float line(float x,float w,float aa) {
	return (1.-smoothstep(w-aa,w+aa,abs(x)))*min(1.,w/aa);
}
void fragment() {
	vec2 v = end_wall ? plane : vec2(UV.x*radius*.06283185,UV.y);
	float d = max(0.04,fwidth(v.x)+fwidth(v.y))*0.4;
	vec3 brass = vec3(.76,.47,.205);
	vec3 glow = vec3(1.,.76,.39);
	vec3 col = vec3(.13,.101,.093);
	float x = repeat_d(v.x,141.37167);
	float y = repeat_d(v.y,end_wall ? 128. : 512.);
	float stone = line(repeat_d(v.x+mod(floor(v.y/6.),2.)*6.,12.),.16,d)+line(repeat_d(v.y,6.),.14,d);
	col *= 1.-.35*stone;
	col += vec3(.15,.103,.056)*exp(-x*.07-y*.07);
	col *= 1.-.68*line(x,3.,d);
	col += brass*.65*line(x-3.,.5,d);
	col += brass*.46*line(y,1.2,d);
	float lights = line(x-10.,2.,d)*line(y,9.,d);
	col += glow*(lights*1.9+.5*exp(-abs(x-10.)*.2-y*.09));
	if(!end_wall) {
		float band=repeat_d(v.y,2048.);
		col*=1.-.7*line(band,40.,d);
		col+=vec3(.26,.55,.8)*line(band-32.,3.,d);
		col+=glow*line(band-12.,7.,d)*line(x,40.,d);
	}
	if (end_wall) {
		vec2 q = v-center0;
		vec3 tint = tint0;
		if (length(v-center1)<length(q)) { q=v-center1; tint=tint1; }
		if (length(v-center2)<length(q)) { q=v-center2; tint=tint2; }
		float r = length(q)-bore;
		float phi = atan(q.y,q.x);
		float bolts = repeat_d(phi*40./3.14159265,1.);
		if (r < 0.) {discard;}
		col += tint*exp(-r*.016)*.53;
		col *= 1.-.68*line(r-13.,11.,d);
		col += tint*(line(r-4.,4.,d)*1.2+line(r-15.,2.9,d)*.92);
		col += glow*line(r-22.,1.9,d)*line(bolts,.25,d*.05);
		col += brass*(line(r-27.,1.7,d)+line(r-10.,.82,d));
	}
	ALBEDO = mix(col,vec3(.255,.227,.196),smoothstep(1900.,21700.,length(VERTEX)));
}
