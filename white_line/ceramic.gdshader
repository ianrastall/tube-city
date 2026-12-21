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
uniform float wave;
uniform float bend_start;
uniform vec3 side;
uniform float amplitude;
uniform bool transfer;
uniform bool receiving;
uniform bool colored;
uniform float span;
uniform float guide_start;
uniform vec2 shift;
uniform float motion;

void vertex() {
	float s=UV.y*length_m;
	UV.y=s;
	if (transfer) {
		float z=guide_start+s;
		float u=z/span;
		VERTEX.xy+=shift*(u*u*u*(10.+u*(6.*u-15.)));
		VERTEX.z=-z;
	} else {
		// Rotate each radial ring into the normal plane of the centerline.
		float t=clamp((s-bend_start)*wave,0.,3.14159265);
		float a=sin(t);
		float slope=4.*wave*amplitude*a*a*a*cos(t);
		float c=inversesqrt(1.+slope*slope);
		float offset=dot(VERTEX,side);
		VERTEX+=side*(amplitude*a*a*a*a+offset*(c-1.));
		VERTEX.z=-s+offset*slope*c;
	}
}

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
	float x=u*25.13274;
	vec3 to=body;
	bool turn=false;
	if (merge || takes(lane,lane_a)) { to=exit_a; turn=true; }
	if (takes(lane,lane_b)) { to=exit_b; turn=true; }
	float lead=has_gap ? 1.-smoothstep(9000.,min(89000.,length_m*.97),ahead) : 0.;
	float paint=lead*(turn ? 1. : .18);
	if(transfer) paint=receiving ? .60*(1.-smoothstep(0.,length_m,m)) : (colored ? 1. : .18);
	vec3 tint=mix(body,to,lead);

	// Glazed 2:1 running bond, with a half-tile offset every other course.
	float row=floor(m*1.591549);
	float block=u*20.+mod(row,2.)*.5;
	float ax=20.*dx;
	float ay=1.591549*ds;
	float gx=repeat_d(block,1.);
	float gy=repeat_d(m*1.591549,1.);
	float tx=line(gx,.009,ax);
	float ty=line(gy,.016,ay);
	// Average the two courses as they move through the exposure. Leave the
	// lane edging and long induction strips sharp at express speeds.
	float running_bond=.5*(tx+line(repeat_d(block+.5,1.),.009,ax));
	float grout=mix(max(tx,ty),.032+.968*running_bond,.69*motion);
	float fine=(1.-smoothstep(.24,.96,max(ax,ay)))*(1.-.77*motion);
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
	float lamp=repeat_d(m,384.);
	float arch=abs(repeat_d(m-192.,768.));
	float pool=exp(-abs(rail)*.96-abs(lamp)*.013);
	float shine=abs(rail+.12*grain+.042*ripple);
	vec3 gold=vec3(1.,.708,.365);
	vec3 light=vec3(.71,.67,.635)+vec3(.48,.386,.252)*pool;
	light+=vec3(.093,.072,.059)*cos(m*.01636)*(1.-.67*motion);
	// Slow helical pools of light give the long coasting stretches a scale
	// independent of the rapid rhythm of individual tiles and lamps.
	float phase=m*.00034;
	float wave_lamp=.5+.5*cos(lane*.2513274+phase+1.6*sin(phase*.44));
	light+=vec3(.06,.10,.14)*pow(wave_lamp,4.)+.035*cos(phase*.37+u*.1256637);
	light*=1.-.29*exp(-arch*.054);
	vec3 col=porcelain*light;
	float sheen=.32*exp(-shine*4.1)+.52*exp(-shine*23.);
	float flare=exp(-abs(lamp+13.+8.*grain+3.*ripple)*.132);
	float glint=abs(repeat_d(u+.5,1.)+.21*grain+.074*ripple);
	float spec=exp(-glint*14.)*pow(.5+.5*cos(m*.28+grain*1.1+ripple),4.)*.43;
	col+=vec3(1.,.88,.64)*(spec+sheen*(.42+flare*2.2)+.085*pool)*(1.-grout);
	col+=gold*line(edge-.038,.004,dx)*.40;
	// Recessed bronze expansion rings with a riveted trim and inset lighting.
	float rib=line(arch,2.4,max(ds,4.*motion));
	col=mix(col,vec3(.155,.113,.087)+gold*(.43*line(arch-.57,.085,ds)
			+.47*line(repeat_d(x,2.1),.11,dx*25.13)*line(arch,.17,ds)),rib);
	float strip=line(rail,.075,dx);
	float lamp_mask=line(lamp,23.,ds);
	col=mix(col,vec3(.17,.127,.08)+gold*.54*line(abs(rail)-.059,.009,dx),strip);
	col+=vec3(1.,.81,.5)*(line(rail,.045,dx)*lamp_mask*2.1+1.15*exp(-abs(rail)*6.-abs(lamp)*.045));
	// Paired linear-motor rails under glass, with illuminated spacing marks.
	float rail_edge=abs(edge-.105);
	col=mix(col,tint*.34,line(rail_edge,.021,dx));
	col+=mix(tint,vec3(.67,.94,1.),.48)*line(rail_edge,.005,dx)*(.48+.52*line(repeat_d(m,256.),82.,ds));
	if(transfer){
		float lip_d=receiving ? m : ahead;
		float glow=1.-smoothstep(40.,2600.,lip_d);
		col+=tint*glow*(.18+.64*line(repeat_d(lip_d,192.),7.,ds));
		col+=vec3(.64,.91,1.)*line(lip_d-7.,5.,ds);
	}
	if(has_gap) {
		col=mix(col,to*.8,line(ahead-4.,3.,ds));
		col+=gold*line(ahead-1.,.7,ds);
	}
	vec3 mist=vec3(.255,.227,.196);
	ALBEDO=mix(col,mist,smoothstep(620.,19300.,d));
}
