#pragma once
#include "blur_model.h"
#include <QVector3D>
#include <QFileInfo>

namespace GroupS {
inline constexpr auto profile="native-groups-xbm";
inline quint32 word(QByteArrayView b,qint64 i){return qFromLittleEndian<quint32>(b.data()+i);}
struct Layout {qint64 vertices,indices,draws; int count,faces;};
struct Batch { int faces=0; QSet<int> vertices; };
inline QImage texture(QByteArrayView b,int id,const std::atomic_bool &cancel){
    if(id<0||id>=int(word(b,0)))return {};
    int desc=4+24*id;
    const auto format=word(b,desc+16);
    if(format!=12&&format!=15)return {};
    qint64 at=4+24LL*word(b,0);
    for(int i=0;i<id;++i)at+=word(b,24+i*24);
    const qint64 end=at+word(b,desc+20),size=word(b,desc);
    if(end>b.size()||size>32*1024*1024)return {};
    QByteArray raw;
    raw.reserve(size);
    while(at<end){
        if(cancel.load())return {};
        int code=quint8(b[at++]);
        if(code<128){
            int length=code+1;
            if(at+length>end||raw.size()+length>size)return {};
            raw.append(b.data()+at,length);
            at+=length;
        }else{
            if(at==end)return {};
            int token=((code&127)<<8)|quint8(b[at++]);
            int distance=token>>4,length=3+(token&15);
            if(!distance||distance>raw.size()||raw.size()+length>size)return {};
            for(int j=0;j<length;++j)raw.append(raw.at(raw.size()-distance));
        }
    }
    if(raw.size()!=size)return {};
    ImageRecipe recipe;
    recipe.width=word(b,desc+4);
    recipe.height=word(b,desc+8);
    recipe.format=format==12?"BC1":"BC3";
    QString error;
    return decodeTextureData(raw,{},recipe,error,cancel);
}
inline Layout inspect(QByteArrayView b,const std::atomic_bool &cancel,MeshData *mesh=nullptr,int selected=-1,QMap<int,Batch> *groups=nullptr){
    if(b.size()<100||word(b,0)<3||word(b,0)>4096)return {};
    qint64 start=4+24LL*word(b,0);
    if(start>b.size())return {};
    for(int i=0;i<int(word(b,0));++i)start+=word(b,24+24*i);
    if(start+4>b.size())return {};
    start+=4+80LL*word(b,start);
    if(start+12>b.size())return {};
    start+=12+64LL*word(b,start);
    // Locate the draw count duplicated before the five range pairs and after the indices.
    for(qint64 pos=start;pos+36<=b.size()&&pos-start<4194304;pos+=2){
        if(cancel.load())return {};
        const auto draws=word(b,pos);
        if(!draws||draws>65535||(word(b,pos+4)&65535)+(word(b,pos+4)>>16)!=draws)continue;
        qint64 v=pos+32,count=word(b,v-4),t=v+20*count+4;
        if(!count||count>4000000||t>b.size())continue;
        qint64 total=word(b,t-4),d=t+2*total+4;
        if(!total||d+24LL*draws>b.size()||word(b,d-4)!=draws)continue;
        QHash<int,int> remap;
        auto vertexIndex=[&](int original){
            auto found=remap.constFind(original);
            if(found!=remap.cend())return found.value();
            MeshVertex vertex{};
            auto ptr=b.data()+v+20LL*original;
            for(int k=0;k<3;++k){
                vertex.position[k]=qFromLittleEndian<float>(ptr+4*k);
                if(!std::isfinite(vertex.position[k]))return -1;
                vertex.normal[k]=0;
            }
            vertex.uv[0]=qFromLittleEndian<qint16>(ptr+12)/8192.f;
            vertex.uv[1]=1.f-qFromLittleEndian<qint16>(ptr+14)/8192.f;
            int local=mesh->vertices.size();
            remap.insert(original,local);
            mesh->vertices.append(vertex);
            mesh->vertexOffsets.append(v+20LL*original);
            return local;
        };
        int faces=0;
        qint64 cursor=0;
        for(quint32 j=0;j<draws;++j){
            if(cancel.load())return {};
            qint64 r=d+24*j,base=word(b,r+8),first=word(b,r+12),length=word(b,r+16);
            auto type=word(b,r+20);
            if(first!=cursor||first+length>total||length<3||
               (type!=5&&type!=6&&type!=8)||(type==5&&length%3)||(type==8&&length%4))return {};
            cursor+=length;
            int slot=word(b,r+4)>>16;
            if(selected>=0&&slot!=selected)continue;
            auto index=[&](int k){return base+qFromLittleEndian<quint16>(b.data()+t+2*(first+k));};
            auto face=[&](qint64 x,qint64 y,qint64 z){
                if(x>=count||y>=count||z>=count)return false;
                if(x==y||y==z||x==z)return true;
                ++faces;
                if(groups){
                    auto &batch=(*groups)[slot];
                    ++batch.faces;
                    for(auto id:{x,y,z})batch.vertices.insert(id);
                }
                if(mesh){
                    x=vertexIndex(x);
                    y=vertexIndex(y);
                    z=vertexIndex(z);
                    if(x<0||y<0||z<0)return false;
                    auto point=[&](int id){auto p=mesh->vertices[id].position;return QVector3D(p[0],p[1],p[2]);};
                    auto n=QVector3D::crossProduct(point(y)-point(x),point(z)-point(x));
                    for(auto id:{x,y,z}){
                        mesh->triangles.append(id);
                        for(int k=0;k<3;++k)mesh->vertices[id].normal[k]+=n[k];
                    }
                }
                return true;
            };
            for(int k=0;k+2<length;k+=type==6?1:type==8?4:3){
                auto x=index(k),y=index(k+1),z=index(k+2);
                if(type==6&&(k&1))std::swap(x,y);
                if(!face(x,y,z)||(type==8&&!face(x,z,index(k+3))))return {};
            }
        }
        if(cursor!=total||!faces)return {};
        if(mesh)for(auto &vertex:mesh->vertices){
            auto p=vertex.normal;
            auto normal=QVector3D(p[0],p[1],p[2]).normalized();
            for(int k=0;k<3;++k)p[k]=normal[k];
        }
        return {v,t,d,int(count),faces};
    }
    return {};
}
inline QJsonArray scan(QByteArrayView b,QString filename,const std::atomic_bool &cancel){
    QJsonArray rows;
    auto add=[&](QString name,qint64 offset,qint64 size){
        if(size<100||size>128*1024*1024||offset<0||offset>b.size()-size)return;
        QMap<int,Batch> groups;
        auto layout=inspect(b.sliced(offset,size),cancel,nullptr,-1,offset==0?&groups:nullptr);
        if(!layout.faces)return;
        if(offset==0){
            for(auto it=groups.cbegin();it!=groups.cend();++it){
                int slot=it.key(),count=it->vertices.size();
                rows.append(QJsonObject{{"profileId",profile},{"nativeDecoder",true},{"profileName","Group S Challenge"},
                    {"name",QString("Group S / %1 / texture %2").arg(name).arg(slot)},{"objectOffset",QString::number(slot)},
                    {"textureSlot",slot},{"xbmSize",size},{"triangleCount",it->faces},{"vertexCount",count},
                    {"settings",QJsonObject{{"vertexOffset",QString::number(layout.vertices+20LL*(*it->vertices.cbegin()))},{"vertexCount",count},{"indexCount",3*it->faces}}}});
            }
            return;
        }
        rows.append(QJsonObject{{"profileId",profile},{"nativeDecoder",true},{"profileName","Group S Challenge"},{"name","Group S / "+name},{"objectOffset",QString::number(offset)},{"xbmSize",size},{"triangleCount",layout.faces},{"vertexCount",layout.count},{"settings",QJsonObject{{"vertexOffset",QString::number(offset+layout.vertices)},{"vertexCount",layout.count},{"indexCount",3*layout.faces}}}});
    };
    if(filename.endsWith(".xbm",Qt::CaseInsensitive))add(filename,0,b.size());
    if(b.size()<36||word(b,0)>65535||word(b,16)!=20+16*word(b,0)||word(b,4)!=0)return rows;
    qint64 name=word(b,16),end=name+word(b,8);
    if(end>b.size()||word(b,8)!=word(b,12))return rows;
    for(int i=0;i<int(word(b,0))&&!cancel.load();++i){
        auto len=b.sliced(name,end-name).indexOf(char(0));
        if(len<0||len>512)return {};
        auto file=QString::fromLatin1(b.sliced(name,len));
        name+=len+1;
        int r=20+16*i;
        if(file.contains("_course")&&file.endsWith(".xbm")&&!word(b,r)&&word(b,r+4)==word(b,r+8))
            add(file,word(b,r+12),word(b,r+4));
    }
    return rows;
}
inline MeshResult decode(ReadRequest source,const PatchList &patches,const QJsonObject &row,const std::atomic_bool &cancel){
    MeshResult out;
    out.error="Invalid Group S Challenge course";
    qint64 offset=row["objectOffset"].toString().toLongLong(),size=row["xbmSize"].toInteger();
    int slot=row["textureSlot"].toInt(-1);
    if(slot>=0)offset=0;
    if(size<100||size>128*1024*1024||offset<0||offset>source.expectedSize-size)return out;
    QByteArray data;
    struct CachedFile { QString path; QDateTime modified; QByteArray bytes; };
    static thread_local CachedFile cache;
    const bool reusable=slot>=0&&!source.memory&&patches.isEmpty()&&source.expectedModified.isValid()&&
        source.expectedSize==size&&size<=32*1024*1024&&QFileInfo(source.path).lastModified()==source.expectedModified;
    if(reusable&&cache.path==source.path&&cache.modified==source.expectedModified&&cache.bytes.size()==size)data=cache.bytes;
    while(data.size()<size){
        if(cancel.load())return out;
        source.offset=offset+data.size();
        source.length=qMin<qint64>(1048576,size-data.size());
        auto page=readPage(source);
        if(!page.error.isEmpty()||page.bytes.size()!=source.length)return out;
        applyPatches(page.bytes,source.offset,patches);
        data+=page.bytes;
    }
    if(reusable)cache={source.path,source.expectedModified,data};
    auto mesh=std::make_shared<MeshData>();
    auto layout=inspect(data,cancel,mesh.get(),slot);
    if(!layout.faces)return out;
    for(auto &at:mesh->vertexOffsets)at+=offset;
    mesh->hasUvs=true;
    out.mesh=mesh;
    out.surface=std::make_shared<MeshSurface>();
    out.surface->material.name=row["name"].toString();
    if(slot>=0){
        auto &surface=*out.surface;
        surface.texture=texture(data,slot,cancel);
        if(!surface.texture.isNull()){
            surface.textureName=QString("XBM_%1").arg(slot);
            surface.textureLibrary.insert(surface.textureName,surface.texture);
            surface.material.sourceBindings={{"textureAssigned",true},{"textureWrapU","Repeat"},{"textureWrapV","Repeat"},{"uvVFlipped",true}};
        }
    }
    out.error.clear();
    return out;
}
}
