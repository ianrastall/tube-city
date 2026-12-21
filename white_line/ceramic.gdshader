shader_type spatial;
render_mode unshaded, cull_disabled;

uniform vec3 body;
uniform vec3 exit_a;
uniform vec3 exit_b;
uniform float lane_a = -1.;
uniform float lane_b = -1.;
uniform float length_m;
uniform bool has_gap;
uniform bool merge;

float line(float d,float w,float aa) {
	return (1.-smoothstep(w-aa,w+aa,abs(d)))*min(1.,w/aa);
}
float repeat_d(float t,float interval) {
	return (fract(t/interval+0.5)-0.5)*interval;
}
float noise2(vec2 p) {
	vec3 q=fract(p.xyx*vec3(.1031,.1030,.0973));
	q += dot(q,q.yzx+33.33);
	return fract((q.x+q.y)*q.z);
}
bool takes(float lane,float first) {
	return first >= 0. && mod(lane-first+100.,100.) < 10.;
}

void fragment() {
	float u=UV.x;
	float m=UV.y;
	float d=length(VERTEX);
	float ahead=length_m-m;
	float lane=mod(floor(u+.5),100.);
	float dx=max(fwidth(u)*.54,.00001);
	float ds=max(fwidth(m)*.54,.00001);
	float edge=.5-abs(repeat_d(u,1.));
	float x=u*12.56637;
	vec3 to=body;
	bool turn=false;
	if (merge || takes(lane,lane_a)) { to=exit_a; turn=true; }
	if (takes(lane,lane_b)) { to=exit_b; turn=true; }
	float lead=has_gap ? 1.-smoothstep(650.,min(6200.,length_m*.97),ahead) : 0.;
	float paint=lead*(turn ? 1. : .18);
	vec3 tint=mix(body,to,lead);

	// Glazed 2:1 running bond, with a half-tile offset every other course.
	float row=floor(m*1.591549);
	float block=u*10.+mod(row,2.)*.5;
	float ax=10.*dx;
	float ay=1.591549*ds;
	float gx=repeat_d(block,1.);
	float gy=repeat_d(m*1.591549,1.);
	float tx=line(gx,.009,ax);
	float ty=line(gy,.016,ay);
	float grout=max(tx,ty);
	float fine=1.-smoothstep(.24,.96,max(ax,ay));
	float grain=(noise2(vec2(row,floor(block)))-.5)*fine;
	float lip=(line(gx+.018,.009,ax)-line(gx-.018,.009,ax)
			+line(gy+.037,.015,ay)-line(gy-.037,.015,ay))*fine;
	float ripple=(sin(37.*x+2.*sin(12.*m))+sin(25.*m+sin(46.*x)))*.5*fine;
	float glaze=.86+grain*.093+.014*ripple+lip*.27;
	vec3 cream=vec3(1.,.888,.745);
	vec3 porcelain=mix(cream,tint,.25+.70*paint)*glaze;
	// Single rows of darker glazed edging, flush with the driving surface.
	float trim=line(edge,.029,dx);
	porcelain=mix(porcelain,tint*(.36+.31*paint),trim);
	porcelain*=1.-.66*grout;
	porcelain+=.085*lip;

	// Warm lamp pools and elongated highlights in the uneven glaze.
	float rail=repeat_d(u+.5,5.);
	float lamp=repeat_d(m,96.);
	float arch=abs(repeat_d(m-48.,192.));
	float pool=exp(-abs(rail)*.96-abs(lamp)*.051);
	float shine=abs(rail+.12*grain+.042*ripple);
	vec3 gold=vec3(1.,.708,.365);
	vec3 light=vec3(.71,.67,.635)+vec3(.48,.386,.252)*pool;
	light+=vec3(.093,.072,.059)*cos(m*.06545);
	light*=1.-.29*exp(-arch*.13);
	vec3 col=porcelain*light;
	float sheen=.32*exp(-shine*4.1)+.52*exp(-shine*23.);
	float flare=exp(-abs(lamp+13.+8.*grain+3.*ripple)*.132);
	float glint=abs(repeat_d(u+.5,1.)+.21*grain+.074*ripple);
	float spec=exp(-glint*14.)*pow(.5+.5*cos(m*.28+grain*1.1+ripple),4.)*.43;
	col+=vec3(1.,.88,.64)*(spec+sheen*(.42+flare*2.2)+.085*pool)*(1.-grout);
	col+=gold*line(edge-.038,.004,dx)*.40;
	// Recessed bronze expansion rings with a riveted trim and inset lighting.
	float rib=line(arch,.8,ds);
	col=mix(col,vec3(.155,.113,.087)+gold*(.43*line(arch-.57,.085,ds)
			+.47*line(repeat_d(x,2.1),.11,dx*12.57)*line(arch,.17,ds)),rib);
	float strip=line(rail,.075,dx);
	float lamp_mask=line(lamp,6.,ds);
	col=mix(col,vec3(.17,.127,.08)+gold*.54*line(abs(rail)-.059,.009,dx),strip);
	col+=vec3(1.,.81,.5)*(line(rail,.045,dx)*lamp_mask*2.1+1.15*exp(-abs(rail)*6.-abs(lamp)*.17));
	if(has_gap) {
		col=mix(col,to*.8,line(ahead-4.,3.,ds));
		col+=gold*line(ahead-1.,.7,ds);
	}
	vec3 mist=vec3(.255,.227,.196);
	ALBEDO=mix(col,mist,smoothstep(260.,4900.,d));
}
