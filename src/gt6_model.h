#pragma once
#include "blur_model.h"
#include <QVector3D>
#include <QFloat16>
#include <bit>

namespace GT6 {
inline constexpr auto profile="native-gt6-pacb";
inline bool fits(QByteArrayView b,qint64 at,qint64 length){
    return at>=0&&length>=0&&at<=b.size()&&length<=b.size()-at;
}
inline quint32 word(QByteArrayView b,qint64 p){return qFromBigEndian<quint32>(b.data()+p);}
inline quint16 half(QByteArrayView b,qint64 p){return qFromBigEndian<quint16>(b.data()+p);}
struct Shape {qint64 positions,indices;int stride,vertices,faces,material,section;QString id; bool halfPrecision=false;};
inline QVector<Shape> inspect(const QByteArray &bytes,const std::atomic_bool &cancel){
    QVector<Shape> result;QByteArrayView file(bytes);
    if(!file.startsWith("PACB")||!fits(file,0,0x50))return {};
    const auto entries=word(file,60);
    if(!entries||!fits(file,64,16LL*entries))return {};
    const qint64 base=word(file,72),size=word(file,76);
    if(!fits(file,base,size)||size<12||base<64+16LL*entries)return {};
    const auto resource=file.sliced(base,size);
    const auto first=word(resource,4);
    if(!fits(resource,first,4)||resource.sliced(first,4)!="MDL3")return {};
    QVector<qsizetype> offsets;
    for(qsizetype pos=first;(pos=resource.indexOf("MDL3",pos))>=0;pos+=4){
        if(offsets.size()>=256||cancel.load())return {};
        if(pos%16==0&&fits(resource,pos,0xe4)&&half(resource,pos+12)==14)offsets.append(pos);
    }
    offsets.append(size);
    for(int model=0;model+1<offsets.size();++model){
        auto b=resource.sliced(offsets[model],offsets[model+1]-offsets[model]);
        if(b.size()<0xe4)continue;
        int count=half(b,20),layouts=half(b,24);qint64 table=word(b,56),fvf=word(b,64);
        if(!fits(b,table,48LL*count)||!fits(b,fvf,120LL*layouts))continue;
        for(int i=0;i<count;++i){
            if(cancel.load())return {};
            qint64 s=table+48*i;int layout=half(b,s+2);qint64 v=word(b,s+12),idx=word(b,s+24);
            int faces=half(b,s+38);auto vertices=word(b,s+8);
            if(!v||!idx||layout>=layouts||!vertices||vertices>65536||!faces||!fits(b,idx,6LL*faces))continue;
            qint64 def=fvf+120*layout,fields=word(b,def+8);
            int nf=quint8(b[def+24]),stride=quint8(b[def+25]),xyz=-1;
            if(!fits(b,fields,8*nf)||!fits(b,v,qint64(stride)*vertices))continue;
            for(int j=0;j<nf;++j){
                qint64 e=fields+8*j,name=word(b,e);
                if(fits(b,name,9)&&b.sliced(name,9)==QByteArrayView("position\0",9)&&b[e+5]==3&&b[e+6]==2&&b[e+7]==0)xyz=quint8(b[e+4]);
            }
            if(xyz<0||xyz+12>stride)continue;
            bool valid=true;
            for(int j=0;j<3*faces&&valid;++j)valid=half(b,idx+2*j)<vertices;
            for(quint32 j=0;j<vertices&&valid;++j)for(int k=0;k<3;++k)if(!std::isfinite(qFromBigEndian<float>(b.data()+v+j*stride+xyz+4*k)))valid=false;
            if(valid)result.append({base+offsets[model]+v+xyz,base+offsets[model]+idx,stride,int(vertices),faces,half(b,s+4),i,QString("%1/%2").arg(base+offsets[model],0,16).arg(i)});
        }
    }
    return result;
}
}
#include <QFile>
#include <QSet>
#include <QCryptographicHash>
#ifdef WORKBENCH_QT_ZLIB
#include <QtZlib/zlib.h>
#else
#include <zlib.h>
#endif
namespace GT6 {
inline QString companion(QString path){
    if(path.endsWith('x',Qt::CaseInsensitive)) path.chop(1);
    return path+".shapestream";
}
inline QByteArray unpack(QFile &file,qint64 start,int length,int capacity=131072){
    if(start<0||length<=0||length>262144||!file.seek(start))return {};
    auto packed=file.read(length);
    if(packed.size()!=length)return {};
    QByteArray data(capacity,Qt::Uninitialized);
    z_stream z{};
    if(inflateInit2(&z,-15)!=Z_OK)return {};
    z.next_in=reinterpret_cast<Bytef*>(packed.data());
    z.avail_in=length;
    z.next_out=reinterpret_cast<Bytef*>(data.data());
    z.avail_out=data.size();
    bool valid=inflate(&z,Z_FINISH)==Z_STREAM_END&&!z.avail_in;
    inflateEnd(&z);
    if(!valid)return {};
    data.resize(z.total_out);
    return data;
}
inline float coordinate(const char *ptr,int axis,bool halfPrecision){
    if(halfPrecision)return float(std::bit_cast<qfloat16>(qFromBigEndian<quint16>(ptr+2*axis)));
    return qFromBigEndian<float>(ptr+4*axis);
}
inline QJsonObject diffuseBinding(QByteArrayView b,int material,qint64 bankEnd){
    qint64 m=word(b,68),tx=word(b,72);
    if(!fits(b,m,24)||!fits(b,tx,32)||b.sliced(tx,4)!="TXS3"||material>=half(b,m))return {};
    qint64 def=word(b,m+8)+52LL*material;
    if(!fits(b,def,52))return {};
    qint64 keys=word(b,def+12);
    int count=half(b,def+10);
    if(!fits(b,keys,8LL*count))return {};
    for(int i=0;i<count;++i){
        qint64 key=keys+8*i,name=word(b,key),param=word(b,key+4);
        if(!fits(b,name,18)||b.sliced(name,18)!=QByteArrayView("diffuseMapSampler\0",18)||param>=half(b,m+6))continue;
        qint64 info=word(b,m+20)+68*param;
        if(!fits(b,info,68))continue;
        int n=half(b,tx+22);
        qint64 id=word(b,info+56),table=word(b,tx+28);
        if(id>=n||!fits(b,table,32LL*n))continue;
        qint64 record=table+32*id,last=table+32*(n-1);
        int format=quint8(b[record+9]),width=half(b,record+12),height=half(b,record+14);
        if(format<134||format>136||width!=half(b,info+28)||height!=half(b,info+30))continue;
        qint64 offset=bankEnd-word(b,last)-word(b,last+4)+word(b,record);
        QJsonObject map{{"id",int(id)},{"width",width},{"height",height},{"format",format},{"offset",offset},{"size",int(word(b,record+4))}};
        qint64 stream=word(b,record+24);
        if(stream&&fits(b,stream,32)){
            qint64 parts=word(b,stream),num=word(b,stream+4);
            if(num>0&&num<=256&&fits(b,parts,num*16)){
                QJsonArray chunks;
                for(int j=0;j<num;++j){
                    qint64 at=parts+16*j;
                    chunks.append(QJsonArray{qint64(word(b,at+4)),int(word(b,at+8)),int(word(b,at+12))});
                }
                map["chunks"]=chunks;
                map["fullW"]=half(b,stream+18);
                map["fullH"]=half(b,stream+20);
            }
        }
        return map;
    }
    return {};
}
inline void applyDiffuse(const ReadRequest &source,const PatchList &patches,const QJsonObject &row,MeshSurface &surface,const std::atomic_bool &cancel){
    auto map=row["diffuse"].toObject();
    if(map.isEmpty())return;
    ImageRecipe recipe;
    recipe.format=map["format"].toInt()==134?"BC1":map["format"].toInt()==135?"BC2":"BC3";
    QString path=companion(source.path);
    path.chop(12);
    QFile file(path+".texstream");
    QString error;
    for(bool high:{true,false}){
        recipe.width=map[high?"fullW":"width"].toInt();
        recipe.height=map[high?"fullH":"height"].toInt();
        if(recipe.width<=0||recipe.height<=0||recipe.width>4096||recipe.height>4096)continue;
        error.clear();
        auto span=imageSpan(recipe,error);
        if(!error.isEmpty()||span<=0||span>16777216)continue;
        QByteArray pixels;
        if(high){
            if(!file.open(QIODevice::ReadOnly))continue;
            for(auto item:map["chunks"].toArray()){
                if(cancel.load())return;
                auto part=item.toArray();
                int expected=part.at(2).toInt();
                if(expected<=0||expected>1048576)break;
                auto data=unpack(file,part.at(0).toInteger(),part.at(1).toInt(),expected);
                if(data.size()!=expected)break;
                pixels+=data;
                if(pixels.size()>=span)break;
            }
        }else{
            auto request=source;
            request.offset=map["offset"].toInteger();
            request.length=span;
            if(span>map["size"].toInt()||request.offset<0||request.offset>source.expectedSize-span)continue;
            auto page=readPage(request);
            if(!page.error.isEmpty())continue;
            pixels=page.bytes;
            applyPatches(pixels,request.offset,patches);
        }
        if(pixels.size()<span)continue;
        surface.texture=decodeTextureData(pixels.left(span),{},recipe,error,cancel);
        if(surface.texture.isNull())continue;
        surface.textureName=QString("GT6_diffuse_%1").arg(map["id"].toInt());
        surface.textureLibrary[surface.textureName]=surface.texture;
        surface.material.sourceBindings={{"textureAssigned",true},{"textureSource",high?"texstream":"PACB"},{"uvVFlipped",true},{"textureWrapU","Repeat"},{"textureWrapV","Repeat"}};
        return;
    }
}

inline bool validShape(QByteArrayView data,const Shape &s){
    if(s.stride<12||s.stride>255||s.vertices<=0||s.vertices>65536||s.faces<=0||s.faces>65535||
       !fits(data,s.positions,qint64(s.vertices)*s.stride)||!fits(data,s.indices,6LL*s.faces))return false;
    for(int i=0;i<3*s.faces;++i)
        if(half(data,s.indices+2*i)>=s.vertices)return false;
    for(int i=0;i<s.vertices;++i)
        for(int k=0;k<3;++k)
            if(!std::isfinite(coordinate(data.data()+s.positions+i*s.stride,k,s.halfPrecision)))return false;
    return true;
}
inline void streamRows(QJsonArray &rows,const QByteArray &bytes,const QString &path,const std::atomic_bool &cancel){
    QFile file(companion(path));
    QByteArrayView data(bytes);
    if(path.isEmpty()||!file.open(QIODevice::ReadOnly)||!fits(data,0,80))return;
    qint64 base=word(data,72),length=word(data,76);
    if(!fits(data,base,length)||length<8)return;
    auto resource=data.sliced(base,length);
    auto first=word(resource,4);
    if(!fits(resource,first,176))return;
    auto b=resource.sliced(first);
    if(!b.startsWith("MDL3")||half(b,12)!=14)return;
    qint64 manager=word(b,172),table=word(b,56),layouts=word(b,64);
    if(!manager||!fits(b,manager,12)||!fits(b,table,48LL*half(b,20))||!fits(b,layouts,120LL*half(b,24)))return;
    qint64 count=word(b,manager),directory=word(b,manager+4);
    if(count>65536||!fits(b,directory,count*32))return;
    QSet<int> seen;
    for(int i=0;i<count&&!cancel.load();++i){
        qint64 chunk=directory+32*i,entries=word(b,chunk+12),start=word(b,chunk+4);
        int n=half(b,chunk+16),lengthPacked=word(b,chunk+8);
        if(!fits(b,entries,8LL*n))continue;
        auto raw=unpack(file,start,lengthPacked);
        if(raw.isEmpty())continue;
        auto hash=QString::fromLatin1(QCryptographicHash::hash(raw,QCryptographicHash::Sha256).toHex());
        for(int j=0;j<n&&!cancel.load();++j){
            qint64 entry=entries+8*j,at=word(b,entry);
            int id=half(b,entry+4);
            if(id>=half(b,20)||seen.contains(id)||!fits(raw,at,32))continue;
            qint64 shape=table+48*id,layout=half(b,shape+2);
            if(layout>=half(b,24))continue;
            qint64 def=layouts+120*layout,fields=word(b,def+8);
            int nf=quint8(b[def+24]),stride=quint8(b[def+25]);
            if(!fits(b,fields,8*nf))continue;
            int positionFormat=0,uvOffset=-1,uvType=0;
            for(int k=0;k<nf;++k){
                qint64 field=fields+8*k,name=word(b,field);
                if(fits(b,name,6)&&(b.sliced(name,6)==QByteArrayView("map12\0",6)||b.sliced(name,5)==QByteArrayView("map1\0",5))&&b[field+7]==0&&b[field+5]>=2){
                    uvOffset=quint8(b[field+4]);
                    uvType=quint8(b[field+6]);
                }
                if(fits(b,name,9)&&b.sliced(name,9)==QByteArrayView("position\0",9))positionFormat=word(b,field+4);
            }
            qint64 size=word(raw,at);
            if((positionFormat!=0x30200&&positionFormat!=0x30300)||!fits(raw,at,size)||size<32)continue;
            Shape s{word(raw,at+12),word(raw,at+16),stride,int(word(b,shape+8)),half(b,shape+38),half(b,shape+4),id,QString("stream/%1").arg(id)};
            s.halfPrecision=positionFormat==0x30300;
            if(!validShape(QByteArrayView(raw).sliced(at,size),s))continue;
            seen.insert(id);
            QJsonObject diffuse;
            if(fits(data,80,16)&&word(data,60)>1&&fits(data,word(data,88),word(data,92)))
                diffuse=diffuseBinding(b,s.material,qint64(word(data,88))+word(data,92));
            rows.append(QJsonObject{{"profileId",profile},{"nativeDecoder",true},{"profileName","GT6 PACB / MDL3"},{"name","GT6 / MDL3 "+s.id},{"objectOffset",s.id},
                {"triangleCount",s.faces},{"vertexCount",s.vertices},{"uvOffset",uvOffset},{"uvType",uvType},{"diffuse",diffuse},{"chunkStart",double(start)},{"packed",lengthPacked},{"digest",hash},{"halfPrecision",s.halfPrecision},{"stride",stride},{"material",s.material},
                {"positions",int(at+s.positions)},{"indices",int(at+s.indices)},{"settings",QJsonObject{{"vertexOffset",QString::number(base+first+shape)},{"vertexCount",s.vertices},{"indexCount",3*s.faces}}}});
        }
    }
}

inline QJsonArray scan(const QByteArray &bytes,const std::atomic_bool &cancel,const QString &path={}){
    QJsonArray rows;
    for(auto s:inspect(bytes,cancel))rows.append(QJsonObject{{"profileId",profile},{"nativeDecoder",true},{"profileName","GT6 PACB / MDL3"},{"name","GT6 / MDL3 "+s.id},{"objectOffset",s.id},{"triangleCount",s.faces},{"vertexCount",s.vertices},{"settings",QJsonObject{{"vertexOffset",QString::number(s.positions)},{"vertexCount",s.vertices},{"indexCount",3*s.faces}}}});
    streamRows(rows,bytes,path,cancel);
    return rows;
}
inline MeshResult decode(ReadRequest source,const PatchList &patches,const QJsonObject &candidate,const std::atomic_bool &cancel){
    MeshResult out;out.error="GT6 shape unavailable or source changed.";QByteArray bytes;
    QVector<Shape> shapes;
    const bool streamed=candidate.contains("chunkStart");
    if(streamed){
        QFile file(companion(source.path));
        if(cancel.load()||!file.open(QIODevice::ReadOnly))return out;
        bytes=unpack(file,candidate["chunkStart"].toInteger(-1),candidate["packed"].toInt());
        if(bytes.isEmpty()||QCryptographicHash::hash(bytes,QCryptographicHash::Sha256).toHex()!=candidate["digest"].toString().toLatin1())return out;
        Shape s{candidate["positions"].toInt(),candidate["indices"].toInt(),candidate["stride"].toInt(),candidate["vertexCount"].toInt(),candidate["triangleCount"].toInt(),candidate["material"].toInt(),0,candidate["objectOffset"].toString()};
        s.halfPrecision=candidate["halfPrecision"].toBool();
        if(!validShape(bytes,s))return out;
        shapes.append(s);
    }else{
    if(source.expectedSize>AssetMemory::bytes()/4)return out;
    while(bytes.size()<source.expectedSize&&!cancel.load()){
        auto req=source;req.offset=bytes.size();req.length=qMin<qint64>(1048576,source.expectedSize-req.offset);
        auto page=readPage(req);if(!page.error.isEmpty()||page.bytes.size()!=req.length)return out;
        applyPatches(page.bytes,req.offset,patches);bytes+=page.bytes;
    }
    shapes=inspect(bytes,cancel);
    }
    for(auto s:shapes)if(s.id==candidate["objectOffset"].toString()){
        auto mesh=std::make_shared<MeshData>();mesh->vertices.resize(s.vertices);
        int uv=candidate["uvOffset"].toInt(-1),type=candidate["uvType"].toInt();
        int step=type==2?4:type==4?1:2;
        mesh->hasUvs=streamed&&uv>=0&&uv<=s.stride-2*step&&type>=1&&type<=4;
        QVector<QVector3D> normals(s.vertices);
        for(int j=0;j<s.vertices;++j){auto at=s.positions+j*s.stride;if(!streamed)mesh->vertexOffsets.append(at);
            if(mesh->hasUvs){
                for(int axis=0;axis<2;++axis){
                    auto ptr=bytes.constData()+at+uv+axis*step;
                    float value=type==1?qFromBigEndian<qint16>(ptr)/16384.f:type==4?quint8(*ptr)/255.f:coordinate(ptr,0,type==3);
                    if(!std::isfinite(value)){mesh->hasUvs=false;break;}
                    mesh->vertices[j].uv[axis]=axis?1.f-value:value;
                }
            }
            for(int k=0;k<3;++k)mesh->vertices[j].position[k]=coordinate(bytes.constData()+at,k,s.halfPrecision);}
        for(int j=0;j<s.faces;++j){if(cancel.load())return out;int ids[3];QVector3D p[3];
            for(int k=0;k<3;++k){ids[k]=half(bytes,s.indices+6*j+2*k);mesh->triangles.append(ids[k]);auto xyz=mesh->vertices[ids[k]].position;p[k]={xyz[0],xyz[1],xyz[2]};}
            auto n=QVector3D::crossProduct(p[1]-p[0],p[2]-p[0]);for(int id:ids)normals[id]+=n;}
        for(int j=0;j<s.vertices;++j){auto n=normals[j].normalized();for(int k=0;k<3;++k)mesh->vertices[j].normal[k]=n[k];}
        out.mesh=mesh;out.surface=std::make_shared<MeshSurface>();out.surface->material.name=QString("GT6 material %1").arg(s.material);if(mesh->hasUvs)applyDiffuse(source,patches,candidate,*out.surface,cancel);
        out.error.clear();break;
    }return out;
}
}
