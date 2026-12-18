#pragma once
#include <QDialog>
#include <QFile>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QTableWidget>
#include <QVBoxLayout>

inline void showGameSupport(QWidget *owner){
    if(auto *open=owner->findChild<QDialog *>("gameSupportDialog")){
        open->showNormal();open->raise();open->activateWindow();return;
    }
    auto *dialog=new QDialog(owner);
    dialog->setObjectName("gameSupportDialog");
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle("Game Support · 9XD");
    auto *layout=new QVBoxLayout(dialog);
    auto *search=new QLineEdit;
    search->setPlaceholderText("Search games, formats, motion, status or next checks…");
    layout->addWidget(search);
    auto *summary=new QLabel;
    summary->setWordWrap(true);
    layout->addWidget(summary);
    auto *table=new QTableWidget(0,6);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->verticalHeader()->hide();
    layout->addWidget(table);
    QFile file(":/docs/game-support.md");
    QString date,legend;
    if(file.open(QIODevice::ReadOnly)){
        while(!file.atEnd()){
            auto line=QString::fromUtf8(file.readLine()).trimmed();
            if(line.startsWith("Reviewed "))date=line;
            if(line.startsWith("**Tested"))legend=line.remove("**");
            if(!line.startsWith("| ")||!line.endsWith('|'))continue;
            auto fields=line.mid(1,line.size()-2).split('|');
            if(fields.size()!=6)continue;
            for(auto &field:fields)field=field.trimmed();
            if(fields.first()=="Game or sample"){table->setHorizontalHeaderLabels(fields);continue;}
            int row=table->rowCount();table->insertRow(row);
            for(int i=0;i<6;++i){
                auto *cell=new QTableWidgetItem(fields[i]);cell->setToolTip(fields[i]);table->setItem(row,i,cell);
            }
        }
    }
    auto *key=new QLabel(legend);
    key->setWordWrap(true);layout->addWidget(key);
    table->horizontalHeader()->setMinimumSectionSize(130);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    const int widths[]={190,130,155,240,195,220};
    for(int i=0;i<6;++i)table->setColumnWidth(i,widths[i]);
    table->resizeRowsToContents();
    table->sortItems(0);table->setSortingEnabled(true);
    auto filter=[=]{
        int visible=0;
        for(int row=0;row<table->rowCount();++row){
            bool match=false;
            for(int i=0;i<6;++i)match|=table->item(row,i)->text().contains(search->text().trimmed(),Qt::CaseInsensitive);
            table->setRowHidden(row,!match);visible+=match;
        }
        summary->setText(table->rowCount()?QString("%1 of %2 entries   •   %3").arg(visible).arg(table->rowCount()).arg(date):QString("Game support data unavailable."));
    };
    QObject::connect(search,&QLineEdit::textChanged,dialog,filter);
    QObject::connect(table->model(),&QAbstractItemModel::layoutChanged,dialog,[=]{filter();table->resizeRowsToContents();});
    filter();dialog->resize(1200,690);dialog->show();search->setFocus();
}
