/* shaders.h - GLSL 330. One lighting model shared by stone and flesh. */
#define GL_HEAD "#version 330\n"
#define GL_LIGHT \
"uniform vec3 uEye; uniform vec3 uTorch; uniform vec3 uTorchCol; uniform vec4 uL[8]; uniform vec3 uLC[8]; uniform int uNL;\n" \
"uniform vec4 uRoom; uniform float uGlow; uniform float uTime; uniform float uDark;\n" \
"float hash13(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}\n" \
"float vnoise(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);\n" \
" return mix(mix(mix(hash13(i),hash13(i+vec3(1,0,0)),f.x),mix(hash13(i+vec3(0,1,0)),hash13(i+vec3(1,1,0)),f.x),f.y),\n" \
"  mix(mix(hash13(i+vec3(0,0,1)),hash13(i+vec3(1,0,1)),f.x),mix(hash13(i+vec3(0,1,1)),hash13(i+vec3(1,1,1)),f.x),f.y),f.z);}\n" \
"float inroom(vec3 p){vec2 a=smoothstep(uRoom.xy-.02,uRoom.xy+.02,p.xz)*(1.-smoothstep(uRoom.zw-.02,uRoom.zw+.02,p.xz));return a.x*a.y*uGlow;}\n" \
"vec3 lightat(vec3 p, vec3 n, float gloss, out float spec){\n" \
" vec3 v=normalize(uEye-p); spec=0.;\n" \
" float r=inroom(p);\n" \
" vec3 c=vec3(.030,.034,.050)*(1.-uDark);\n" \
" c+=r*mix(vec3(.36,.27,.20),vec3(.62,.54,.44),n.y*.5+.5)*(.86+.14*dot(n,normalize(vec3(.4,.3,.7))));\n" \
" vec3 l=uTorch-p; float d=length(l); l/=d;\n" \
" float a=smoothstep(7.5,1.,d)/(1.+.32*d+.30*d*d);\n" \
" float df=max(dot(n,l)*.78+.22,0.);\n" \
" c+=uTorchCol*a*df*(1.-.55*r);\n" \
" vec3 h=normalize(l+v); spec+=pow(max(dot(n,h),0.),mix(8.,70.,gloss))*gloss*a*2.2;\n" \
" for(int i=0;i<uNL;i++){ l=uL[i].xyz-p; d=length(l); l/=d; a=smoothstep(uL[i].w,0.,d)/(1.+2.2*d*d);\n" \
"  c+=uLC[i]*a*max(dot(n,l)*.7+.3,0.); h=normalize(l+v); spec+=pow(max(dot(n,h),0.),mix(8.,70.,gloss))*gloss*a*dot(uLC[i],vec3(.33)); }\n" \
" return c;}\n" \
"vec3 fogit(vec3 c, vec3 p){ float d=length(uEye-p); float r=max(inroom(p),0.); return c*exp(-d*mix(.16,.022,r)); }\n"

static const char *VS_WORLD = GL_HEAD
"in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal; in vec4 vertexColor;\n"
"uniform mat4 mvp; uniform mat4 matModel; out vec3 vP; out vec2 vT; out vec3 vN; out vec4 vC;\n"
"void main(){ vec4 p=matModel*vec4(vertexPosition,1.); vP=p.xyz; vT=vertexTexCoord; vN=mat3(matModel)*vertexNormal; vC=vertexColor; gl_Position=mvp*vec4(vertexPosition,1.); }\n";

/* Stone: the texture's alpha is a height map, turned into bumps with screen-space derivatives. */
static const char *FS_WORLD = GL_HEAD
"in vec3 vP; in vec2 vT; in vec3 vN; in vec4 vC; out vec4 o; uniform sampler2D texture0; uniform float uBump; uniform float uHue; uniform float uWet;\n"
GL_LIGHT
"void main(){ vec4 t=texture(texture0,vT); vec3 n=normalize(vN);\n"
" vec2 e=vec2(1.5/256.,0.); float hu=texture(texture0,vT+e.xy).a-texture(texture0,vT-e.xy).a, hv=texture(texture0,vT+e.yx).a-texture(texture0,vT-e.yx).a;\n"
" vec3 T=abs(n.y)>.5?vec3(1,0,0):abs(n.x)>.5?vec3(0,0,1):vec3(1,0,0), B=abs(n.y)>.5?vec3(0,0,1):vec3(0,-1,0);\n"
" float near=1.-smoothstep(3.,9.,length(uEye-vP)); vec3 nb=normalize(n-uBump*near*(hu*T+hv*B));\n"
" float sp; vec3 l=lightat(vP,nb,uWet,sp);\n"
" float ao=vC.g; if(abs(vN.y)<.5) ao*=mix(.5,1.,smoothstep(0.,.25,vP.y));\n"
" vec3 c=t.rgb; if(uHue>0.){ float a=uHue*6.28+vP.x*.7+vP.z*.5; c*=.7+.6*vec3(sin(a),sin(a+2.1),sin(a+4.2)); }\n"
" c=c*l*ao+sp*.35*ao; c*=vC.r; o=vec4(fogit(c,vP),1.); }\n";

static const char *VS_FLESH = GL_HEAD
"in vec3 vertexPosition; in vec2 vertexTexCoord; in vec3 vertexNormal; in vec4 vertexColor;\n"
"uniform mat4 mvp; uniform mat4 matModel; uniform float uShell; uniform float uTime; uniform vec4 uBend; uniform float uFur;\n"
"out vec3 vP; out vec3 vL; out vec3 vN; out vec4 vC; out vec2 vM;\n"
"void main(){ vec3 q=vertexPosition; vec3 n=vertexNormal; vL=q;\n"
" float f=vertexColor.a*.125*uFur; q+=n*f*uShell; q.y-=f*uShell*uShell*.55;\n"
" float h=q.y; q.x+=uBend.x*h*h+uBend.w*sin(uTime*3.+h*6.)*h; q.z+=uBend.y*h*h; q.xz*=1.+uBend.z*sin(uTime*2.2+h*4.);\n"
" vec4 p=matModel*vec4(q,1.); vP=p.xyz; vN=mat3(matModel)*n; vC=vertexColor; vM=vertexTexCoord; gl_Position=mvp*vec4(q,1.); }\n";

static const char *FS_FLESH = GL_HEAD
"in vec3 vP; in vec3 vL; in vec3 vN; in vec4 vC; in vec2 vM; out vec4 o;\n"
"uniform float uShell; uniform float uFur; uniform float uEmis; uniform float uFlash; uniform float uHue; uniform float uAlpha; uniform float uDissolve; uniform int uStyle;\n"
"uniform sampler2D texture1; uniform vec2 uRes; uniform vec4 colDiffuse;\n"
GL_LIGHT
"vec3 hue(vec3 c,float a){ const vec3 k=vec3(.57735); float s=sin(a),q=cos(a); return c*q+cross(k,c)*s+k*dot(k,c)*(1.-q); }\n"
"void main(){ vec3 n=normalize(vN); vec3 v=normalize(uEye-vP); if(dot(n,v)<0.&&uShell<=0.) n=n; \n"
" if(uDissolve>0.){ float k=vnoise(vL*22.)*.7+vL.y*.3; if(k<uDissolve) discard; }\n"
" vec3 c=vC.rgb*colDiffuse.rgb;\n"
" if(uShell>0.){ if(vC.a*uFur<.03) discard; vec3 q=mat3(.36,.48,-.80,-.80,.60,0.,.48,.64,.60)*vL*95.; vec3 i=floor(q); vec3 f=fract(q)-.5; float h=hash13(i);\n"
"  float r=length(f)*1.15; float len=.35+.65*h; if(uShell>len||r>mix(.80,.12,uShell/len)) discard; c*=mix(.55,1.25,uShell)*(.8+.4*h); }\n"
" else if(vC.a*uFur>.03) c*=.45;\n"
" if(uHue>0.) c=max(hue(c,uHue*6.28),0.);\n"
" float fres=pow(1.-max(dot(n,v),0.),2.5);\n"
" if(uStyle==1){ o=vec4(vec3(.25,.95,.75)*(fres*.9+.12)*(.75+.25*sin(uTime*4.+vP.y*20.)),1.)*uAlpha; return; }\n"
" if(uStyle==2){ vec2 uv=gl_FragCoord.xy/uRes; float w=.018+.02*fres; vec2 of=vec2(n.x+sin(uTime*5.+vP.y*18.)*.5,n.y+cos(uTime*4.+vP.x*15.)*.4)*w;\n"
"  vec3 s=texture(texture1,uv+of).rgb; s=s*1.12+vec3(.05,.065,.085)*(fres*1.5+.15); s+=vC.rgb*vM.x*.35; o=vec4(s,1.); return; }\n"
" float sp; vec3 l=lightat(vP,n,vM.y,sp);\n"
" vec3 r=c*l+sp*vec3(1.,.95,.85)+fres*c*.25*l;\n"
" r=fogit(r,vP); r+=c*vM.x*(uEmis+1.)*1.3; r=mix(r,vec3(1.,.25,.15)*(.6+l),uFlash*.55);\n"
" o=vec4(r,uAlpha); }\n";

static const char *FS_POST = GL_HEAD
"in vec2 fragTexCoord; in vec4 fragColor; out vec4 o; uniform sampler2D texture0; uniform float uTime,uHurt,uDrain,uBlind,uFade,uHallu,uCrisp; uniform vec2 uRes;\n"
"float h(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}\n"
"void main(){ vec2 uv=fragTexCoord; if(uHallu>0.) uv+=vec2(sin(uv.y*14.+uTime*1.7),cos(uv.x*11.+uTime*1.3))*.006*uHallu;\n"
" vec3 c=texture(texture0,uv).rgb;\n"
" c=c/(1.+max(max(c.r,c.g),c.b)*.22)*1.12; c=pow(max(c,0.),vec3(.80));\n"
" if(uCrisp<.5){ vec2 px=floor(uv*uRes); float b=mod(px.x+px.y*2.,4.)/4.-.375; c=floor(c*30.+b+.5)/30.; }\n"
" vec2 q=uv-.5; float vg=1.-dot(q,q)*.75; c*=vg;\n"
" float g=dot(c,vec3(.3,.59,.11)); c=mix(c,vec3(g)*vec3(.8,.85,1.),uDrain);\n"
" c=mix(c,vec3(.55,.03,.02)*(g*1.5+.25),uHurt*smoothstep(.12,.62,length(q)));\n"
" c*=1.-uBlind; c+=uBlind*vec3(.012,.008,.02)*(h(floor(uv*uRes*.5)+floor(uTime*9.)))*1.5; c*=1.-uFade; o=vec4(c,1.); }\n";
