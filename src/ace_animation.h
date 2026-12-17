#pragma once
#include "ace_mesh.h"
#include <QDialog>
#include <QDirIterator>
#include <QFileDialog>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QMessageBox>
#include <QSaveFile>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QPushButton>
#include <QtConcurrent/QtConcurrentRun>
#include <array>

namespace AceAnimation {
using Matrix = std::array<float,16>;
struct Track { QString node; QVector<Matrix> samples; };
struct Clip { QString path; float fps=0; int frames=0; QVector<Track> tracks; };

inline Clip readClip(const QString &path,bool keep=false){
    QFile file(path);
    if(!file.open(QIODevice::ReadOnly)||file.size()>64*1024*1024)return {};
    const auto bytes=file.readAll();
    QVector<AceMesh::Field> root,fields,track,values;
    if(!AceMesh::fields(bytes,root)||root.size()!=2||root[0].id!=1||root[1].id!=2||
       !AceMesh::fields(root[1].data,fields))return {};
    Clip clip;
    clip.path=path;
    int count=0;
    for(const auto &field:fields){
        if(field.id==2&&field.data.size()==4)clip.fps=qFromLittleEndian<float>(field.data.data());
        if(field.id!=3)continue;
        track.clear();
        if(!AceMesh::fields(field.data,track)||track.size()<2||track.front().id!=1||
           track.front().data.isEmpty()||track.front().data.size()>1024)return {};
        if(count&&count!=track.size()-1)return {};
        count=int(track.size()-1);
        Track channel;
        channel.node=QString::fromUtf8(track.front().data);
        for(int i=1;i<=count;++i){
            values.clear();
            if(track[i].id!=2||!AceMesh::fields(track[i].data,values))return {};
            Matrix matrix{};
            for(const auto &v:values){
                if(v.id<1||v.id>16||v.data.size()!=4)return {};
                float x=qFromLittleEndian<float>(v.data.data());
                if(!std::isfinite(x))return {};
                matrix[v.id-1]=x;
            }
            if(matrix[15]!=1.f)return {};
            if(keep)channel.samples.append(matrix);
        }
        clip.tracks.append(std::move(channel));
    }
    if(!std::isfinite(clip.fps)||clip.fps<=0||clip.fps>1000||!count)return {};
    clip.frames=count;
    return clip;
}

inline bool exportClip(const QString &source,const QString &output){
    const auto clip=readClip(source,true);
    if(clip.tracks.isEmpty()||QFileInfo(source)==QFileInfo(output))return false;
    QSaveFile file(output);
    if(!file.open(QIODevice::WriteOnly))return false;
    QTextStream csv(&file);
    csv.setRealNumberPrecision(9);
    csv<<"node,frame,seconds";
    for(int i=1;i<=16;++i)csv<<",m"<<i;
    csv<<'\n';
    for(const auto &track:clip.tracks){
        QString node=track.node;
        node.replace('"',"\"\"");
        for(int i=0;i<clip.frames;++i){
            csv<<'"'<<node<<"\","<<i<<','<<double(i)/clip.fps;
            for(float x:track.samples[i])csv<<','<<x;
            csv<<'\n';
        }
    }
    csv.flush();
    return csv.status()==QTextStream::Ok&&file.commit();
}

inline QVector<Clip> catalog(QString path){
    QVector<Clip> result;
    if(path.isEmpty())return result;
    QDir dir=QFileInfo(path).absoluteDir();
    for(int i=0;i<4;++i){
        if(dir.dirName().compare("animations",Qt::CaseInsensitive)==0)break;
        if(dir.exists("animations")){dir.cd("animations");break;}
        if(!dir.cdUp())break;
    }
    if(dir.dirName().compare("animations",Qt::CaseInsensitive)!=0)return result;
    QDirIterator files(dir.path(),{"*.animation"},QDir::Files,QDirIterator::Subdirectories);
    while(files.hasNext()){
        auto clip=readClip(files.next());
        if(!clip.tracks.isEmpty())result.append(std::move(clip));
    }
    return result;
}

inline void show(QWidget *parent,QString path){
    auto dialog=new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("AC EVO animations — scanning…");
    dialog->resize(860,480);
    auto layout=new QVBoxLayout(dialog);
    auto tree=new QTreeWidget;
    tree->setHeaderLabels({"Clip / node","Frames","FPS","Seconds","Tracks"});
    tree->setColumnWidth(0,365);
    layout->addWidget(tree);
    auto save=new QPushButton("Export selected clip as CSV…");
    save->setEnabled(false);
    layout->addWidget(save);
    auto watcher=new QFutureWatcher<QVector<Clip>>(dialog);
    QObject::connect(watcher,&QFutureWatcherBase::finished,dialog,[=]{
        const auto clips=watcher->result();
        dialog->setWindowTitle(QString("AC EVO animations — %1 clips").arg(clips.size()));
        if(clips.isEmpty())new QTreeWidgetItem(tree,QStringList{"No compatible clips in this vehicle folder"});
        for(const auto &clip:clips){
            auto item=new QTreeWidgetItem(tree,{QFileInfo(clip.path).completeBaseName(),QString::number(clip.frames),
                QString::number(clip.fps),QString::number((clip.frames-1)/clip.fps,'f',3),QString::number(clip.tracks.size())});
            item->setData(0,Qt::UserRole,clip.path);
            item->setToolTip(0,clip.path);
            for(const auto &track:clip.tracks)new QTreeWidgetItem(item,QStringList{track.node});
        }
        tree->sortItems(0,Qt::AscendingOrder);
        save->setEnabled(!clips.isEmpty());
        if(!clips.isEmpty())tree->setCurrentItem(tree->topLevelItem(0));
    });
    QObject::connect(save,&QPushButton::clicked,dialog,[=]{
        auto item=tree->currentItem();
        if(!item)return;
        if(item->parent())item=item->parent();
        auto src=item->data(0,Qt::UserRole).toString();
        auto dest=QFileDialog::getSaveFileName(dialog,"Export animation",item->text(0)+".csv","CSV (*.csv)");
        if(dest.isEmpty())return;
        save->setEnabled(false);
        auto job=new QFutureWatcher<bool>(dialog);
        QObject::connect(job,&QFutureWatcherBase::finished,dialog,[=]{
            save->setEnabled(true);
            if(!job->result())QMessageBox::warning(dialog,"Animation","Could not export this clip.");
            job->deleteLater();
        });
        job->setFuture(QtConcurrent::run([src,dest]{return exportClip(src,dest);}));
    });
    watcher->setFuture(QtConcurrent::run([path]{return catalog(path);}));
    dialog->show();
}
}
