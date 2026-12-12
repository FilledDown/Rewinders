// Programs that run on the graphics card.
#pragma once

inline const char* GLSL_COMMON = R"(#version 330 core
layout(std140) uniform Frame {
    mat4 VP, LVP; vec4 uCam, uRight, uUp, uFwd, uTop, uHor, uSun, uSunDir, uAmb, uBounce, uMisc, uSpare;
};
#define TIME uCam.w
float h31(vec3 p){ p = fract(p*0.3183099+0.1); p *= 17.0; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }
float ns(vec3 x){ vec3 i=floor(x), f=fract(x); f=f*f*(3.0-2.0*f);
    return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),
               mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z); }
float fbm(vec3 p){ float s=0.0,a=0.5; for(int i=0;i<4;i++){ s+=a*ns(p); p=p*2.07+1.3; a*=0.5; } return s; }
float sunAngle(vec3 d){ return acos(clamp(dot(d,uSunDir.xyz),-1.0,1.0)); }
vec3 skyBase(vec3 d){
    vec3 c = mix(uHor.rgb, uTop.rgb, smoothstep(-0.05,0.7,d.y));
    return c + uSun.rgb * exp(-sunAngle(d)*3.0) * 0.5;
}
vec3 fogged(vec3 c, vec3 wp){
    float l = length(wp-uCam.xyz);
    return mix(c, uHor.rgb*0.75, 1.0-exp(-pow(l*uMisc.w,1.6)));
}
)";

inline const char* SKY_VS = R"(
out vec3 vd;
void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2)*2.0-1.0;
    vd = uFwd.xyz + uRight.xyz*p.x*uRight.w + uUp.xyz*p.y*uUp.w; gl_Position = vec4(p,0,1); })";
inline const char* SKY_FS = R"(
in vec3 vd; out vec4 o;
void main(){
    vec3 d = normalize(vd); vec3 e = normalize(vec3(d.x,max(d.y,0.0),d.z)); vec3 c = skyBase(e);
    float cl = fbm(vec3(d.xz/(max(d.y,0.0)+0.22)*1.15+vec2(TIME*0.012,0.0), 2.0));
    c = mix(c, uHor.rgb*0.8+uSun.rgb*0.10, smoothstep(0.44,0.62,cl)*smoothstep(0.0,0.2,d.y)*0.92);
    float a = sunAngle(d);
    c += uSun.rgb*exp(-max(a-0.05,0.0)*9.0)*0.6;
    c = mix(c, uSun.rgb*5.0, 1.0-smoothstep(0.05,0.055,a));
    o = vec4(c,1);
})";

// Everything solid.
inline const char* SOLID_VS = R"(
layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec3 k;
layout(location=3) in vec4 r0; layout(location=4) in vec4 r1; layout(location=5) in vec4 r2;
layout(location=6) in vec3 x; // how open to the sky, material, lamp light
layout(location=7) in vec4 bi; layout(location=8) in vec4 bw; uniform mat4 uBones[28];
void bend(inout vec4 q, inout vec3 m){ // skin follows its bones
    if(bw.x <= 0.0) return;
    mat4 B = uBones[int(bi.x+0.5)]*bw.x + uBones[int(bi.y+0.5)]*bw.y + uBones[int(bi.z+0.5)]*bw.z + uBones[int(bi.w+0.5)]*bw.w;
    q = B*q; m = mat3(B)*m;
}
uniform mat4 uM;
out vec3 wp, wn, lp, vk; out vec2 al; flat out int mat;
void main(){
    vec4 q = vec4(p,1); vec3 nn = n; bend(q, nn);
    vec3 l = vec3(dot(r0,q),dot(r1,q),dot(r2,q)), m = vec3(dot(r0.xyz,nn),dot(r1.xyz,nn),dot(r2.xyz,nn));
    vk = k; lp = p; al = x.xz; mat = int(x.y+0.5);
    vec4 w = uM*vec4(l,1); wp = w.xyz; wn = mat3(uM)*m; gl_Position = VP*w;
})";
inline const char* DEPTH_VS = R"(
layout(location=0) in vec3 p; layout(location=3) in vec4 r0; layout(location=4) in vec4 r1; layout(location=5) in vec4 r2;
uniform mat4 uM;
layout(location=7) in vec4 bi; layout(location=8) in vec4 bw; uniform mat4 uBones[28];
void bend(inout vec4 q, inout vec3 m){ // skin follows its bones
    if(bw.x <= 0.0) return;
    mat4 B = uBones[int(bi.x+0.5)]*bw.x + uBones[int(bi.y+0.5)]*bw.y + uBones[int(bi.z+0.5)]*bw.z + uBones[int(bi.w+0.5)]*bw.w;
    q = B*q; m = mat3(B)*m;
}
void main(){ vec4 q = vec4(p,1); vec3 nn = vec3(0); bend(q, nn); gl_Position = LVP*uM*vec4(dot(r0,q),dot(r1,q),dot(r2,q),1); })";
inline const char* DEPTH_FS = R"(void main(){})";
inline const char* SOLID_FS = R"(
in vec3 wp, wn, lp, vk; in vec2 al; flat in int mat; out vec4 o;
uniform vec4 uA, uB, uC, uD; uniform sampler2DShadow uShadow; // uD: a glove skin's metal colour, and how much of it
// uA: player's paint, uB: glow and its strength, uC: hit flash, ghost, is it in your hands
float sunlit(vec3 N){
    vec4 l = LVP*vec4(wp+N*uMisc.y,1); vec3 q = l.xyz*0.5+0.5;
    if(any(lessThan(q,vec3(0.0)))||any(greaterThan(q,vec3(1.0)))) return 1.0;
    float s = 0.0; float t = uMisc.x;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) s += texture(uShadow, vec3(q.xy+vec2(x,y)*t, q.z-0.0008));
    return s/9.0;
}
void main(){
    vec3 N = normalize(wn), V = normalize(uCam.xyz-wp), L = uSunDir.xyz;
    float rim = pow(1.0-max(dot(N,V),0.0),2.0);
    if(uC.y>0.0){ o = vec4(uB.rgb*(0.25+rim*1.6)*uC.y*(0.75+0.25*sin(wp.y*40.0+TIME*30.0)),1); return; }
    float burn = 0.0; // how close this is to crumbling away
    if(uC.w>0.0){ float h = ns(lp*16.0)*0.7+ns(lp*47.0)*0.3; if(h<uC.w) discard; burn = 1.0-smoothstep(0.0,0.09,h-uC.w); }
    vec3 alb = vk.r>1.5 ? uA.rgb*vk.g : vk, em = vec3(0);
    if(uD.a>0.0 && vk.r<=1.5) alb = mix(alb, uD.rgb*(0.4+1.4*dot(vk, vec3(0.3,0.59,0.11))), uD.a); // skins recolour the bare metal too
    float gloss = 0.12, metal = 0.0;
    vec2 u = abs(N.x)>0.5 ? wp.zy : abs(N.z)>0.5 ? wp.xy : wp.xz;
    bool top = abs(N.y)>0.5;
    if(mat==0){ // enamelled tin, chipped here and there
        float c = ns(lp*13.0)*0.6+ns(lp*41.0)*0.4;
        alb *= 0.93+0.12*ns(lp*5.0);
        alb = mix(alb, vec3(0.10,0.09,0.08), smoothstep(0.86,0.88,c)*0.7);
        gloss = 0.55;
    } else if(mat==1){ // floor tiles
        if(top){
            vec2 g = floor(u), f = abs(fract(u)-0.5);
            float ch = mod(g.x+g.y,2.0);
            alb *= mix(0.86,1.0,ch)*(0.92+0.14*h31(vec3(g,1.0)));
            alb *= 1.0-0.35*smoothstep(0.475,0.495,max(f.x,f.y));
            alb *= 0.8+0.3*ns(vec3(u*1.7,0.0));
            gloss = 0.75+0.25*ns(vec3(u*0.6,7.0)); // still wet
        } else alb *= 0.6;
    } else if(mat==2){ // walls: glazed tiles below, plaster above, tall windows at the top
        if(wp.y<2.2){
            vec2 t = u/vec2(0.5,0.25); t.x += 0.5*mod(floor(t.y),2.0); vec2 f = fract(t);
            float grout = min(min(f.x,1.0-f.x)*2.0,min(f.y,1.0-f.y));
            alb *= (0.75+0.3*h31(vec3(floor(t),2.0)))*mix(0.6,1.0,smoothstep(0.03,0.09,grout)); gloss = 0.5;
        } else if(wp.y<2.42) { alb = vec3(0.05,0.045,0.04); gloss = 0.3; }
        else {
            vec3 base = alb;
            alb = (base*0.35+vec3(0.15,0.155,0.17))*(0.8+0.3*fbm(vec3(u*0.6,1.0)));
            vec2 sl = abs(fract(u/vec2(3.0,1.4))-0.5); alb *= 1.0-0.35*smoothstep(0.485,0.495,max(sl.x,sl.y)); // concrete slabs
            if(!top && wp.y>4.6 && wp.y<10.2){
                float x = abs(fract(u.x/6.0)-0.5)*6.0, y = wp.y-5.2, arch = 8.2-5.2;
                float lim = y>arch ? sqrt(max(0.0,2.2*2.2-(y-arch)*(y-arch)*2.0)) : 2.2;
                float inw = step(x,lim)*step(0.0,y), frm = step(x,lim+0.25)*step(-0.25,y);
                vec2 pn = abs(fract(vec2(u.x,wp.y)/vec2(1.1,1.1))-0.5);
                float bars = smoothstep(0.44,0.46,max(pn.x,pn.y));
                alb = mix(alb, base, frm);
                alb = mix(alb, vec3(0.03), inw*bars);
                float pane = h31(vec3(floor(vec2(u.x,wp.y)/1.1),3.0)); em = uSpare.rgb*inw*(1.0-bars)*(pane>0.62 ? 0.35*pane : 0.03);
            }
        }
    } else if(mat==3){ // wooden boards
        float b = floor(u.y/0.3+(top?0.0:0.0)); float f = abs(fract(u.y/0.3)-0.5);
        alb *= 0.78+0.3*h31(vec3(b,4.0,0.0));
        alb *= 0.85+0.3*ns(vec3(u.x*1.2+b*7.0,u.y*26.0,0.0));
        alb *= 1.0-0.5*smoothstep(0.45,0.49,f); gloss = 0.2;
    } else if(mat==4){ gloss = 1.0; metal = 1.0; alb *= 0.85+0.2*ns(lp*20.0); }
    else if(mat==5){ gloss = 0.45; metal = 0.4; alb *= 0.85+0.25*ns(wp*3.0);
        vec2 f = fract(u*2.0)-0.5; alb *= 1.0+0.5*(1.0-smoothstep(0.06,0.09,length(f)))*(1.0-uC.z); }
    else if(mat==6){ em = alb*(vk.r>1.5 ? 3.2 : 2.6); alb *= 0.3; }
    else if(mat==8){ // cloth: a fine weave, soft at the edges
        vec3 w = lp*420.0; alb *= 0.9+0.12*ns(lp*60.0)+0.06*sin(w.x+w.y)*sin(w.y-w.z); alb += alb*rim*0.45; gloss = 0.06; }
    else if(mat==9){ alb *= 0.9+0.2*ns(lp*40.0); gloss = 0.35; }
    else if(mat==10){ // worn armour
        float c = ns(lp*22.0)*0.6+ns(lp*70.0)*0.4; alb *= 0.9+0.15*ns(lp*9.0); alb = mix(alb, vec3(0.35), smoothstep(0.80,0.84,c)*0.4); gloss = 0.75; metal = 0.35; }
    else if(mat==11){ alb *= 0.94+0.1*ns(lp*30.0); em = alb*vec3(0.5,0.12,0.06)*rim*0.12; gloss = 0.22; }
    else { alb *= 0.82+0.28*fbm(wp*1.3); vec2 f = abs(fract(u/vec2(1.2,0.6))-0.5); if(!top) alb *= 1.0-0.25*smoothstep(0.46,0.49,max(f.x,f.y)); gloss = 0.15; }

    float ao = al.x, nl = max(dot(N,L),0.0), sh = nl>0.0 ? sunlit(N) : 0.0;
    vec3 amb = mix(uBounce.rgb, uAmb.rgb, N.y*0.5+0.5)*ao;
    vec3 sun = uSun.rgb*nl*sh*2.2;
    vec3 c = alb*(1.0-metal*0.75)*(amb + sun + uSpare.rgb*al.y);
    vec3 H = normalize(L+V), R = reflect(-V,N), tint = mix(vec3(1), alb*1.6, metal);
    c += uSun.rgb*tint*gloss*pow(max(dot(N,H),0.0),mix(30.0,90.0,gloss))*sh*1.5;
    float fr = mix(0.04,0.55,metal)+0.4*pow(1.0-max(dot(N,V),0.0),5.0);
    vec3 env = mix(uBounce.rgb*0.8, skyBase(vec3(R.x,abs(R.y),R.z)), smoothstep(-0.3,0.4,R.y));
    c += env*tint*gloss*fr*ao*0.75;
    c += em + uB.rgb*uB.a*(0.05+rim*rim*1.7) + uB.rgb*burn*7.0;
    c = mix(c, vec3(1.6,1.5,1.3), uC.x);
    o = vec4(uC.z>0.0 ? c : fogged(c,wp),1);
})";

inline const char* FX_VS = R"(
layout(location=0) in vec3 p; layout(location=1) in vec4 c; layout(location=2) in vec2 t;
out vec4 vc; out vec2 uv; void main(){ vc=c; uv=t; gl_Position = VP*vec4(p,1); })";
inline const char* FX_FS = R"(
in vec4 vc; in vec2 uv; out vec4 o;
void main(){ if(uv.x>1.5){ o = vc; return; } float r = max(0.0,1.0-dot(uv,uv)); o = vec4(vc.rgb,vc.a*r*r); })";

// After effects
inline const char* POST_VS = R"(
out vec2 uv; void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2); uv = p; gl_Position = vec4(p*2.0-1.0,0,1); })";
inline const char* DOWN_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D uT; uniform vec4 uA;
void main(){ vec3 c = vec3(0);
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){ vec3 s = min(texture(uT,uv+vec2(x,y)*uA.xy).rgb,vec3(20.0)); c += s*(x==0&&y==0?4.0:x==0||y==0?2.0:1.0)/16.0; }
    float l = max(c.r,max(c.g,c.b)); o = vec4(c*max(l-uA.z,0.0)/max(l,0.001),1); })";
inline const char* UP_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D uT; uniform vec4 uA;
void main(){ vec3 c = vec3(0);
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) c += texture(uT,uv+vec2(x,y)*uA.xy*1.2).rgb*(x==0&&y==0?4.0:x==0||y==0?2.0:1.0)/16.0;
    o = vec4(c*uA.z,1); })";
inline const char* RAYS_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D uT; uniform vec4 uA;
void main(){ vec2 d = (uA.xy-uv)/56.0, p = uv+d*h31(vec3(gl_FragCoord.xy,1.0)); vec3 c = vec3(0); float w = 1.0;
    for(int i=0;i<56;i++){ p += d; c += min(texture(uT,p).rgb,vec3(4.0))*w*step(0.0,p.x)*step(p.x,1.0)*step(0.0,p.y)*step(p.y,1.0); w *= 0.965; }
    o = vec4(c/30.0*uA.z,1); })";
inline const char* FINAL_FS = R"(
in vec2 uv; out vec4 o; uniform sampler2D uT, uBloom, uRays; uniform vec4 uA;   // edge blur, hurt, rewinding, low clock
void main(){
    vec2 q = uv-0.5; float r = dot(q,q); vec3 c = vec3(0);
    float j = h31(vec3(gl_FragCoord.xy,2.0));
    for(int i=0;i<10;i++){ float s = uA.x*(float(i)+j)/10.0; vec2 w = uv-q*r*s; c += vec3(texture(uT,w+q*r*uA.z*0.02).r, texture(uT,w).g, texture(uT,w-q*r*uA.z*0.02).b); }
    c = c/10.0 + texture(uBloom,uv).rgb*0.07 + texture(uRays,uv).rgb;
    float g = dot(c,vec3(0.3,0.55,0.15));
    c = mix(c, vec3(g)*vec3(1.12,0.95,0.68), uA.z*0.8);
    c *= 1.0-r*(0.35+uA.z*0.5);
    c *= 1.0-clamp(uA.w*smoothstep(0.12,0.5,r),0.0,0.7);
    c = mix(c, vec3(0.75,0.05,0.02), clamp(uA.y*smoothstep(0.1,0.5,r),0.0,0.75));
    float lum = dot(c,vec3(0.3,0.55,0.15)); c = max(mix(vec3(lum), c, 1.28-uA.z*0.28), 0.0);
    c *= 0.66; c = clamp((c*(2.51*c+0.03))/(c*(2.43*c+0.59)+0.14),0.0,1.0);
    c = pow(c,vec3(1.0/2.2));
    o = vec4(c+(h31(vec3(gl_FragCoord.xy,fract(TIME)))-0.5)/160.0,1);
})";

inline const char* UI_VS = R"(
layout(location=0) in vec2 p; layout(location=1) in vec2 t; layout(location=2) in vec4 c;
uniform vec4 uA; out vec2 uv; out vec4 vc; void main(){ uv=t; vc=c; gl_Position = vec4(p.x/uA.x*2.0-1.0, 1.0-p.y/uA.y*2.0,0,1); })";
inline const char* UI_FS = R"(
in vec2 uv; in vec4 vc; out vec4 o; uniform sampler2D uT, uBloom, uAva;
void main(){
    if(uv.x>=6.0){ o = texture(uAva, uv-vec2(6,0))*vc; return; } // a profile picture
    if(uv.x>=4.0){ o = vec4(texture(uBloom, uv-vec2(4,0)).rgb*vc.rgb, vc.a); return; } // a photo
    if(uv.x>=2.0){ // a 3D picture, with a thick ink outline like a sticker
        vec2 q = uv-vec2(2,0); vec4 t = texture(uBloom,q); float n = t.a;
        for(int i=0;i<12;i++){ float a = float(i)*0.5236; n = max(n, texture(uBloom,q+vec2(cos(a),sin(a))*0.0016).a); }
        vec3 c = t.rgb*0.95; c = clamp((c*(2.51*c+0.03))/(c*(2.43*c+0.59)+0.14),0.0,1.0); c = pow(c,vec3(1.0/2.2));
        o = vec4(mix(vec3(0.07,0.06,0.055),c,clamp(t.a,0.0,1.0)), clamp(n,0.0,1.0)*vc.a); return;
    }
    o = vec4(vc.rgb, vc.a*(uv.x<0.0?1.0:texture(uT,uv).r)); })";
