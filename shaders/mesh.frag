#version 450
layout(location=0) in vec3 n;
layout(location=1) in vec2 tex;
layout(location=2) in vec3 mappedColor;
layout(location=0) out vec4 outputColor;
layout(location=4) in vec3 worldPosition;
layout(location=3) flat in uint material;
layout(set=0,binding=0,std430) readonly buffer TextureData { uint pixels[]; } textureData;
layout(push_constant) uniform Settings { mat4 mvp; vec4 color; vec4 light; vec4 environment; vec4 view; } settings;
float wrapCoordinate(float v,uint mode){return mode==1u?clamp(v,0.,1.):mode==2u?1.-abs(mod(v,2.)-1.):fract(v);}
void main(){
    float shade=1.,specular=0.;bool lit=mod(settings.light.w,2.)>.5;
    if(lit && length(n)>.0001){
        vec3 normal=normalize(n),light=normalize(settings.light.xyz);
        bool finish = material>0u && textureData.pixels[material+4u]>0u;
        vec3 eye=normalize(settings.view.xyz-worldPosition);
        if(finish && settings.view.w<.5 && textureData.pixels[material+6u]>0u && !any(isnan(tex)) && !any(isinf(tex))){
            vec2 uv=vec2(tex.x,1.-tex.y);
            vec2 du=dFdx(uv),dv=dFdy(uv);
            vec3 tx=cross(dFdy(worldPosition),normal),ty=cross(normal,dFdx(worldPosition));
            vec3 tangent=tx*du.x+ty*dv.x,bitangent=tx*du.y+ty*dv.y;
            float basis=max(dot(tangent,tangent),dot(bitangent,bitangent));
            uvec2 cell=uvec2(fract(uv)*128.);
            uint index=cell.y*128u+cell.x;
            uint packed=textureData.pixels[textureData.pixels[material+6u]+index/2u]>>((index%2u)*16u);
            vec2 xy=vec2(packed&255u,(packed>>8u)&255u)/127.5-1.;
            float strength=float(textureData.pixels[material+7u])/1024.;
            if(basis>1e-14)normal=normalize(normal*sqrt(max(.001,1.-dot(xy,xy)))+(tangent*xy.x+bitangent*xy.y)*strength*inversesqrt(basis));
        }
        int style=int(settings.view.w+.5);
        float diffuse=max(dot(normal,light),0.);
        if(style==1)diffuse=diffuse<.25?.12:diffuse<.65?.5:1.;
        shade=settings.environment.x+settings.environment.y*diffuse;
        if(style==0){vec3 direction=settings.view.xyz-worldPosition;vec3 halfway=light+normalize(length(direction)>.0001?direction:light);halfway=length(halfway)>.0001?normalize(halfway):light;specular=.18*settings.environment.y*pow(max(dot(normal,halfway),0.),32.)*step(.0001,diffuse);}
        if(finish && style==0){
            float rough=float(textureData.pixels[material+4u]-1u)/255.;
            float highlight=max(dot(normal,normalize(light+eye)),0.);
            specular=settings.environment.y*mix(.36,.065,rough)*pow(highlight,exp2(mix(8.,2.,rough)))*step(.0001,diffuse);
            if(textureData.pixels[material+5u]!=0u)specular+=.15*pow(1.-clamp(abs(dot(normal,eye)),0.,1.),2.)*(.25+.75*diffuse);
        }
    }
    vec3 color=settings.light.w>=2?mappedColor:settings.color.rgb;vec4 sampled=vec4(color,settings.color.a);
if(material>0u && textureData.pixels[material]>0u && settings.environment.w>.5 && !any(isnan(tex)) && !any(isinf(tex))){uint w=textureData.pixels[material],h=textureData.pixels[material+1u],offset=textureData.pixels[material+2u];
uint wrap=textureData.pixels[material+3u];vec2 coords=vec2(wrapCoordinate(tex.x,wrap&3u),wrapCoordinate(tex.y,(wrap>>2u)&3u));uint x=min(w-1u,uint(coords.x*float(w))),y=min(h-1u,uint((1.0-coords.y)*float(h)));
uint pixel=textureData.pixels[offset+y*w+x];sampled=unpackUnorm4x8(pixel);if(settings.environment.z>.5)sampled.rgb*=color;if(settings.environment.w>1.5)sampled.a=1.;else if(sampled.a<0.01)discard;}
outputColor=vec4(sampled.rgb*shade+vec3(specular),sampled.a);}

