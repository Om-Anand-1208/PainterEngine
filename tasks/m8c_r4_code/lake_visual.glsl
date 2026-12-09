// R4 opt-in helpers: append after environmentSkyBase, before environmentFog.
// No scene colour/depth sampling: opaque approximation, not refraction.
float r4Radius(vec2 p) {
    vec2 q=p/vec2(8.0,6.6);float angle=dot(q,q)>1e-10?atan(q.y,q.x):0.0;
    return length(q)/(1.0+.045*sin(3.0*angle+.7)+.03*cos(5.0*angle-.4));
}
vec3 r4Mist(vec3 lit, vec3 world) {
    vec3 delta=world-frame.eyeDensity.xyz;float dist=length(delta);
    if(dist<1e-5)return lit;
    bool underwater=frame.environmentEffects.w>3.5;
    if(underwater){
        // Approximate submerged ray length until it crosses the horizontal surface.
        float fraction=world.y>-.02?clamp((-.02-frame.eyeDensity.y)/max(delta.y,1e-5),0.,1.):1.;
        float len=dist*fraction;
        vec3 transmission=exp(-min(vec3(60.),vec3(.48,.19,.13)*len));
        vec2 q=world.xz;float t=frame.environmentEffects.x;
        float band=1.-smoothstep(.5,2.,max(fwidth(q.x),fwidth(q.y))*8.);
        if(world.y<-.02 && r4Radius(world.xz)<1.) {
            float a=sin(7.*q.x+5.*q.y+3.*t),b=sin(5.*q.x-8.*q.y-2.*t);
            float c=pow(max(0.,1.-abs(a+b)*.65),6.);
            lit+=vec3(.07,.16,.12)*c*band*exp(-.5*max(0.,-.02-world.y));
        }
        return clamp(lit*transmission+vec3(.012,.21,.23)*(1.-transmission),0.,1.);
    }
    // Background haze starts at 6 m; local lake mist remains close to the water.
    float haze=1.-exp(-.012*max(0.,dist-6.));
    vec3 fogged=mix(lit,environmentSkyBase(delta/dist),haze);
    float density=0.;
    for(int i=0;i<6;++i){
        vec3 p=frame.eyeDensity.xyz+delta*((float(i)+.5)/6.);
        density+=(1.-smoothstep(.87,1.06,r4Radius(p.xz)))*exp(-abs(p.y-.20)*4.5);
    }
    float mist=min(.18,1.-exp(-.065*dist*density/6.));
    return mix(fogged,vec3(.55,.72,.69),mist);
}
vec3 r4Water(vec3 base,vec3 n,float visibility) {
    vec2 p=worldPosition.xz;float t=frame.environmentEffects.x;
    float r=r4Radius(p);float shallow=smoothstep(.78,1.01,r);
    float a=dot(p,vec2(4.1,2.7))+5.*t;
    float b=dot(p,vec2(-2.8,6.2))-3.*t;
    float fa=1.-smoothstep(.65,2.7,fwidth(a)),fb=1.-smoothstep(.65,2.7,fwidth(b));
    vec3 wn=normalize(vec3(-.055*cos(a)*fa-.035*cos(b)*fb,1.,-.04*cos(a)*fa-.07*cos(b)*fb));
    if(n.y<0.)wn=-wn;
    vec3 offset=frame.eyeDensity.xyz-worldPosition;
    vec3 v=offset*inversesqrt(max(dot(offset,offset),1e-8));
    float f=.02+.98*pow(1.-clamp(dot(wn,v),0.,1.),5.);
    vec3 body=mix(vec3(.012,.18,.22),vec3(.20,.55,.42),shallow);
    body=mix(body,base,.25)*(1.+.07*sin(a)*fa+.05*sin(b)*fb);
    body*=clamp(frame.ambient.rgb+frame.direct.rgb*max(wn.y,0.)*visibility,0.,1.);
    vec3 refl=environmentSkyBase(reflect(-v,wn));
    float lines=smoothstep(.84,.98,sin(a+.7*sin(b))*fa)*smoothstep(.15,.7,sin(b)*fb+.5);
    // Intermittent shoreline highlights, not a continuous white border.
    float edge=(1.-smoothstep(.0,.023,abs(r-.975)))*smoothstep(-.3,.5,sin(p.x*3.+p.y*4.+t));
    float splash=0.;
    if(frame.lakeSplash.w>.5){
        float distanceFromEntry=length(p-frame.lakeSplash.xy),age=frame.lakeSplash.z;
        splash=(1.-smoothstep(.045,.13,abs(distanceFromEntry-age*1.5)))*exp(-age*1.8);
    }
    if(n.y<0.) return clamp(mix(vec3(.045,.38,.42),refl,.22)+vec3(.22,.34,.33)*lines*.35,0.,1.);
    return clamp(mix(body,refl,f*.85)+vec3(.52,.84,.80)*(lines*.13*visibility+edge*.22+splash*.36),0.,1.);
}
