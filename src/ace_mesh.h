#pragma once
#include "blur_model.h"
#include <QDir>
#include <QFileInfo>
namespace AceMesh {
struct Field {int id; QByteArrayView data; quint32 value;};
inline bool number(QByteArrayView b,qsizetype &p,quint32 &v){
    v=0;
    for(int shift=0;shift<=28 && p<b.size();shift+=7){
        quint8 c=b[p++]; if(shift==28 && c>15)return false;
        v|=quint32(c&127)<<shift;if(!(c&128))return true;
    }
    return false;
}
inline bool fields(QByteArrayView b,QVector<Field>&out){
    for(qsizetype p=0;p<b.size();){
        quint32 tag,n;if(out.size()>=65536||!number(b,p,tag)||!(tag>>3))return false;
        int wire=tag&7;
        if(wire==0){if(!number(b,p,n))return false;out.append({int(tag>>3),{},n});continue;}
        if(wire==2){if(!number(b,p,n))return false;}else if(wire==5)n=4;else if(wire==1)n=8;else return false;
        if(n>quint64(b.size()-p))return false;
        out.append({int(tag>>3),b.sliced(p,n),0});p+=n;
    }
    return true;
}
inline QJsonArray parse(const QByteArray &b,const std::atomic_bool &cancel,QString target={},MeshResult *result=nullptr){
    QJsonArray rows;if(!b.startsWith(QByteArray::fromHex("10011801")))return rows;
    QVector<Field> roots;if(!fields(b,roots))return rows;
    int group=0;
    for(auto root:roots){if(root.id!=5)continue;++group;QVector<Field> f;
        if(!fields(root.data,f))return {};
        QByteArrayView pos,norm,uv,indices;QVector<Field> parts;
        for(auto x:f){if(x.id==4)parts.append(x);if(x.id==5)pos=x.data;if(x.id==6)norm=x.data;if(x.id==7)uv=x.data;if(x.id==11)indices=x.data;}
        if(pos.isEmpty()||pos.size()%12||pos.size()!=norm.size()||indices.isEmpty())continue;
        qsizetype cursor=0;quint32 ordinal=0;int part=0;
        for(auto record:parts){++part;QVector<Field> m;if(!fields(record.data,m))return {};
            quint32 start=0,count=0;QString name,path;for(auto x:m){if(x.id==1)name=QString::fromUtf8(x.data);if(x.id==2)start=x.value;if(x.id==3)count=x.value;if(x.id==4)path=QString::fromUtf8(x.data);}
            if(!path.endsWith(".material")||count%3||!count||start<ordinal||quint64(start)+count>quint64(indices.size()))break;
            QString id=QString("%1/%2").arg(group).arg(part);bool load=result&&target==id;
            auto mesh=load?std::make_shared<MeshData>():nullptr;QHash<quint32,quint32> remap;
            while(ordinal<start+count){quint32 index;if(!(ordinal%4096)&&cancel.load())return {};
                if(!number(indices,cursor,index)||index>=pos.size()/12)return {};
                if(ordinal++<start||!load)continue;
                if(!remap.contains(index)){MeshVertex v{};auto read=[&](QByteArrayView a,qsizetype i){return qFromLittleEndian<float>(a.data()+i*4);};
                    for(int k=0;k<3;++k){v.position[k]=read(pos,3*qsizetype(index)+k);v.normal[k]=read(norm,3*qsizetype(index)+k);if(!std::isfinite(v.position[k])||!std::isfinite(v.normal[k]))return {};}
                    mesh->hasUvs=uv.size()/8==pos.size()/12&&uv.size()%8==0;if(mesh->hasUvs)for(int k=0;k<2;++k)v.uv[k]=read(uv,2*qsizetype(index)+k);
                    remap.insert(index,mesh->vertices.size());if(mesh->hasUvs)v.uv[1]=1.f-v.uv[1];mesh->vertices.append(v);mesh->vertexOffsets.append(pos.data()-b.constData()+12*qsizetype(index));
                }mesh->triangles.append(remap.value(index));
            }
            if(load){result->mesh=mesh;result->surface=std::make_shared<MeshSurface>();result->surface->material.name=name;result->surface->material.sourceBindings={{"materialPath",path}};return rows;}
            rows.append(QJsonObject{{"profileId","native-ace-mesh"},{"profileName","Assetto Corsa EVO"},{"nativeDecoder",true},{"objectOffset",id},{"name",QString("Group %1 / %2").arg(group).arg(name)},{"vertexCount",pos.size()/12},{"triangleCount",qint64(count/3)},{"settings",QJsonObject{{"vertexOffset",QString::number(pos.data()-b.constData())},{"vertexCount",pos.size()/12},{"indexCount",qint64(count)}}}});
        }
    }return rows;
}
inline void resolveMaterial(const QString &source, MeshResult &result,const std::atomic_bool &cancel){
    auto &surface=*result.surface;
    auto &bindings=surface.material.sourceBindings;
    QDir root=QFileInfo(source).absoluteDir();
    if(root.dirName().compare("meshes",Qt::CaseInsensitive)||!root.cdUp()||!root.cdUp()||!root.cdUp()||root.dirName().compare("content",Qt::CaseInsensitive))return;
    const auto base=root.canonicalPath();
    auto resolve=[&](QString ref,QString suffix){
        ref.replace('\\','/');
        if(base.isEmpty()||!ref.startsWith("content/cars/",Qt::CaseInsensitive)||!ref.endsWith(suffix,Qt::CaseInsensitive)||ref.contains("..")||ref.contains(':'))return QString();
        QString file=QFileInfo(root.filePath(ref.mid(8))).canonicalFilePath();
        return file.startsWith(base+"/",Qt::CaseInsensitive)?file:QString();
    };
    auto metadata=[](const QString &file){QFile f(file);return !file.isEmpty()&&f.open(QIODevice::ReadOnly)&&f.size()<=1024*1024?f.readAll():QByteArray();};
    auto material=metadata(resolve(bindings["materialPath"].toString(),".material"));
    QVector<Field> records;if(!fields(material,records))return;
    QJsonObject maps, parameters;
    for(const auto &record:records){
        if(record.id!=4)continue;
        QVector<Field> parameter;if(!fields(record.data,parameter))continue;
        QString name;QByteArrayView payload;
        for(auto item:parameter){if(item.id==1)name=QString::fromUtf8(item.data);if(item.id==2)payload=item.data;}
        QVector<Field> values;if(name.isEmpty()||!fields(payload,values))continue;
        for(auto value:values){
            if(value.id==1&&value.data.size()==4){
                float n=qFromLittleEndian<float>(value.data.data());if(std::isfinite(n))parameters.insert(name,n);
            }
            if(value.id==4){
                QVector<Field> components;if(!fields(value.data,components))continue;
                QJsonArray rgba{0.,0.,0.,1.};bool valid=!components.isEmpty();
                for(auto component:components){
                    if(component.id<1||component.id>4||component.data.size()!=4){valid=false;break;}
                    float n=qFromLittleEndian<float>(component.data.data());if(!std::isfinite(n)){valid=false;break;}rgba[component.id-1]=n;
                }
                if(valid)parameters.insert(name,rgba);
            }
        }
    }
    bindings["shaderParameters"]=parameters;
    auto rgba=parameters["Base_Basecolor"].toArray();
    if(rgba.size()==4 && parameters["Base_HasBaseColorMap"].toDouble()==0){
        auto mask=parameters["Splatmap_Constant"].toArray();
        if(parameters["Splatmap_UseConstant"].toDouble()==1 && mask.size()==4){
            const QStringList layers={"Red","Green","Blue"};
            for(int index=0;index<layers.size();++index){
                const auto &layer=layers[index];
                const auto tint=parameters[layer+"_Basecolor"].toArray();
                if(parameters[layer+"_Enable"].toDouble()!=1 || tint.size()!=4)continue;
                const double weight=qBound(0.,mask[index].toDouble(),1.);
                bool replace=parameters[layer+"OverrideReplace_BaseColor"].toDouble()==1;
                bool multiply=parameters[layer+"OverrideMultiply_BaseColor"].toDouble()==1;
                if(!replace&&!multiply)continue;
                for(int c=0;c<3;++c){
                    double base=rgba[c].toDouble(),target=tint[c].toDouble();
                    rgba[c]=base+weight*((replace?target:base*target)-base);
                }
            }
        }
        auto channel=[&](int i){return qBound(0.,rgba[i].toDouble(),1.);};
        // The preview uses display RGB. Keep alpha and source shader parameters linear.
        auto displayChannel=[&](int i){
            const double x=channel(i);
            return x<=0.0031308?12.92*x:1.055*std::pow(x,1.0/2.4)-0.055;
        };
        surface.material.baseColor=QColor::fromRgbF(displayChannel(0),displayChannel(1),displayChannel(2),channel(3));
    }
    for(auto rec:records){
        if(rec.id!=5)continue;
        QVector<Field> slot;if(!fields(rec.data,slot))continue;
        QString name,ref;
        for(auto x:slot){if(x.id==1)name=QString::fromUtf8(x.data);if(x.id==2){QVector<Field> value;if(fields(x.data,value))for(auto y:value)if(y.id==2)ref=QString::fromUtf8(y.data);}}
        if(!name.isEmpty()&&ref.endsWith(".texture",Qt::CaseInsensitive))maps.insert(name,ref);
    }
    bindings["textureSlots"]=maps;
    auto decodeMap=[&](const QString &ref,int expectedFormat)->QImage {
    auto file=resolve(ref,".texture");if(file.isEmpty())return {};
    auto header=metadata(file);QVector<Field> desc;if(!fields(header,desc))return {};
    int w=0,h=0,fmt=0,tw=0,th=0;
    for(auto x:desc){if(x.id==1)w=x.value;if(x.id==2)h=x.value;if(x.id==4)fmt=x.value;if(x.id==12){QVector<Field> grid;if(fields(x.data,grid))for(auto y:grid){if(y.id==1)tw=y.value;if(y.id==2)th=y.value;}}}
    if(fmt!=expectedFormat||tw!=256||th!=256||w<=0||h<=0||w>8192||h>8192||w%tw||h%th||qint64(w)*h*6>AssetMemory::bytes()/4)return {};
    const auto mips=resolve(ref+"mips",".texturemips");if(mips.isEmpty())return {};QFile f(mips);if(!f.open(QIODevice::ReadOnly))return {};
    auto tiled=f.read(qint64(w)*h);if(tiled.size()!=qint64(w)*h)return {};
    QByteArray linear(tiled.size(),Qt::Uninitialized);
    for(int y=0;y<h/4;++y){if(cancel.load())return {};for(int x=0;x<w/256;++x){
        auto tile=(y/64)*(w/256)+x;
        memcpy(linear.data()+(y*(w/4)+x*64)*16,tiled.constData()+tile*65536+(y%64)*1024,1024);
    }}
    ImageRecipe recipe;recipe.width=w;recipe.height=h;recipe.format=fmt==34?"BC7":"BC5";QString error;
    auto image=decodeTextureData(linear,{},recipe,error,cancel);
    return image;
    };
    // A compact preview of the source normal field travels with the existing material metadata.
    for(const QString &layer:{QString("Green"),QString("Red"),QString("Base")}){
        if(layer!="Base" && parameters[layer+"_Enable"].toDouble()!=1)continue;
        if(parameters[layer+"_HasNormalMap"].toDouble()!=1)continue;
        QString normalRef=maps[layer+"_NormalMap"].toString();
        if(normalRef.isEmpty())continue;
        double strength=parameters[layer+"_NormalScale"].toDouble(1.);
        if(layer!="Base" && parameters["Splatmap_UseConstant"].toDouble()==1){
            auto weights=parameters["Splatmap_Constant"].toArray();
            int channel=layer=="Red"?0:1;
            if(weights.size()>channel)strength*=qBound(0.,weights[channel].toDouble(),1.);
        }
        if(strength<=0)continue;
        QImage normal=decodeMap(normalRef,26);
        if(normal.isNull())continue;
        normal=normal.scaled(128,128,Qt::IgnoreAspectRatio,Qt::SmoothTransformation);
        QByteArray xy;xy.reserve(128*128*2);
        for(int y=0;y<128;++y)for(int x=0;x<128;++x){auto pixel=normal.pixel(x,y);xy.append(char(qRed(pixel)));xy.append(char(qGreen(pixel)));}
        bindings["previewNormalXY"]=QString::fromLatin1(xy.toBase64());
        bindings["previewNormalSource"]=normalRef;
        bindings["previewNormalStrength"]=strength;
        break;
    }
    const QString ref=maps["Base_BaseColorMap"].toString();
    auto image=decodeMap(ref,34);
    if(!image.isNull()){surface.texture=image;surface.textureName=QFileInfo(resolve(ref,".texture")).completeBaseName();bindings["textureAssigned"]=true;bindings["baseColorTexture"]=ref;}
}
inline MeshResult decode(ReadRequest source,const PatchList &patches,const QJsonObject &candidate,const std::atomic_bool &cancel){
    MeshResult result;QByteArray bytes;
    if(source.expectedSize<=AssetMemory::bytes()/4)for(qint64 p=0;p<source.expectedSize&&!cancel.load();){auto req=source;req.offset=p;req.length=qMin<qint64>(1048576,source.expectedSize-p);auto page=readPage(req);if(!page.error.isEmpty()||page.bytes.size()!=req.length)break;applyPatches(page.bytes,p,patches);bytes+=page.bytes;p+=req.length;}
    if(bytes.size()==source.expectedSize)parse(bytes,cancel,candidate["objectOffset"].toString(),&result);
    if(result.mesh)resolveMaterial(source.path,result,cancel);else result.error="Invalid or incomplete Assetto Corsa EVO mesh.";return result;
}
}
