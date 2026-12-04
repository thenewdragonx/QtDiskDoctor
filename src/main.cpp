#include <QtWidgets>
#include <QStorageInfo>
#include <QTemporaryFile>
#include <QElapsedTimer>
#include <QThread>
#include <atomic>
#include "core.hpp"
#include "physical.hpp"
#include "statistics.hpp"
class Map: public QWidget {
 QVector<int> cells; QVector<double> speeds;
public:
 Map(){setMinimumSize(420,300); reset();}
 void reset(){cells.fill(-1,480);speeds.clear();update();}
 void sample(int i,int ms,double speed){cells[i%480]=qMax(cells[i%480],ms);speeds.append(speed);if(speeds.size()>120)speeds.removeFirst();update();}
 void paintEvent(QPaintEvent*) override {QPainter p(this);p.fillRect(rect(),palette().base());int h=height()*3/4;for(int i=0;i<cells.size();++i){int v=cells[i];QColor c=v<0?Qt::lightGray:v<1?QColor("#dce7df"):v<5?QColor("#559778"):v<20?QColor("#b2cb65"):v<100?QColor("#df9b42"):Qt::red; p.fillRect(QRect(i%24*width()/24,i/24*h/20,qMax(1,width()/24-2),qMax(1,h/20-2)),c);}double max=1;for(double s:speeds)max=qMax(max,s);p.setPen(QPen(QColor("#559778"),2));for(int i=1;i<speeds.size();++i)p.drawLine(QPointF((i-1)*width()/120.,height()-speeds[i-1]/max*(height()-h-5)),QPointF(i*width()/120.,height()-speeds[i]/max*(height()-h-5)));}
};
class Worker: public QThread { Q_OBJECT
public:
 QString root; bool physical=false; quint64 first=0; std::atomic_bool paused=false; bool random=false,write=false; int mib=128,block=4096; std::atomic_bool stop=false;
signals: void sample(int index,int ms,double speed,double iops,int percent); void message(QString text);
 void latency(QString text);
protected:
 void run() override {
 if(physical){
 Physical d;if(write||!d.open(root)){emit message(tr("Physical read unavailable"));return;}
 quint64 length=quint64(mib)*1024*1024;if(!disk::validRange(d.capacity,first,length,d.sector)||block%d.sector){emit message(tr("Invalid aligned range"));return;}
 disk::Address addr(length,block);QElapsedTimer timer;timer.start();quint64 count=length/block; disk::Latency lat; qint64 pauseNs=0;for(quint64 i=0;i<count&&!stop;++i){if(paused){QElapsedTimer pt;pt.start();while(paused&&!stop)msleep(20);pauseNs+=pt.nsecsElapsed();}if(stop)break;QElapsedTimer op;op.start();auto pos=addr.take(random)*block;if(!d.read(first+pos,block)){emit message(tr("Physical read failed"));return;}auto us=op.nsecsElapsed()/1000;lat.add(us);if(i%128==0||i+1==count){double sec=qMax<qint64>(1,timer.nsecsElapsed()-pauseNs)/1e9;emit sample(disk::mapCell(pos,length),int(us/1000),(i+1)*double(block)/sec/1e6,(i+1)/sec,int((i+1)*100/count));}}emit latency(QString("P50/P95/P99/P99.9 (~us): %1 / %2 / %3 / %4").arg(lat.percentile(50)).arg(lat.percentile(95)).arg(lat.percentile(99)).arg(lat.percentile(99.9)));emit message(stop?tr("Cancelled"):tr("Physical read completed"));return;}
 // Создаём уникальный файл; никогда не открываем физический диск на запись.
 QTemporaryFile f(QDir(root).filePath(".qtdiskdoctor-XXXXXX")); if(!f.open()){emit message(f.errorString());return;}
 const qint64 size=qint64(mib)*1024*1024; QByteArray data(block,Qt::Uninitialized);std::mt19937 rng(42);for(auto &c:data)c=char(rng());
 emit message(tr("Preparing test file")); for(qint64 n=0;n<size;n+=block){while(paused&&!stop)msleep(20);if(stop)return;if(f.write(data)!=block){emit message(f.errorString());return;}}if(!f.flush()){emit message(f.errorString());return;}
 disk::Address addr(size,block); QElapsedTimer total, batch;total.start();batch.start();qint64 count=size/block,done=0;int last=0; qint64 pauseNs=0; disk::Latency lat;
 for(qint64 i=0;i<count&&!stop;++i){if(paused){QElapsedTimer pt;pt.start();while(paused&&!stop)msleep(20);pauseNs+=pt.nsecsElapsed();}if(stop)break;QElapsedTimer op;op.start();auto pos=qint64(addr.take(random))*block;if(!f.seek(pos)){emit message(f.errorString());return;}qint64 n=write?f.write(data):f.read(data.data(),block);if(n!=block){emit message(tr("Short I/O: %1").arg(f.errorString()));return;}++done;auto us=op.nsecsElapsed()/1000;lat.add(us);last=int(us/1000);if(batch.elapsed()>=100||i+1==count){double sec=qMax<qint64>(1,total.nsecsElapsed()-pauseNs)/1e9;emit sample(disk::mapCell(pos,size),last,done*double(block)/sec/1e6,done/sec,int(done*100/count));batch.restart();}}
 emit latency(QString("P50/P95/P99/P99.9 (~us): %1 / %2 / %3 / %4").arg(lat.percentile(50)).arg(lat.percentile(95)).arg(lat.percentile(99)).arg(lat.percentile(99.9)));if(write&&!f.flush()){emit message(f.errorString());return;}emit message(stop?tr("Cancelled"):tr("Completed (buffered I/O; not durable media speed)"));
 }
};
class Window: public QMainWindow { Q_OBJECT
 QComboBox *drives,*mode,*blocks; QSpinBox *size; QPushButton *start,*stop,*pause; QLineEdit *offset; QLabel *stats; QProgressBar *progress; QPlainTextEdit *log; Map *map; Worker *worker=nullptr;
public:
 Window(){setWindowTitle("QtDiskDoctor 0.2.1");resize(900,650);auto *central=new QWidget;setCentralWidget(central);auto *layout=new QVBoxLayout(central);drives=new QComboBox;layout->addWidget(drives);for(const auto &s:QStorageInfo::mountedVolumes())if(s.isValid()&&s.isReady()&&!s.isReadOnly())drives->addItem(s.displayName()+" — "+s.rootPath(),s.rootPath());for(const auto &p:Physical::candidates()) {drives->addItem(tr("Physical (read only): ")+p,p);drives->setItemData(drives->count()-1,true,Qt::UserRole+1);}auto *tabs=new QTabWidget;layout->addWidget(tabs,1);auto *page=new QWidget;tabs->addTab(page,tr("Tests"));auto *row=new QHBoxLayout(page);map=new Map;row->addWidget(map,2);auto *form=new QFormLayout;row->addLayout(form,1);mode=new QComboBox;mode->addItems({tr("Sequential read"),tr("Sequential write"),tr("Random read"),tr("Random write")});form->addRow(tr("Mode"),mode);blocks=new QComboBox;for(int n:{4096,16384,65536,131072,1048576})blocks->addItem(QString::number(n/1024)+" KiB",n);form->addRow(tr("Block"),blocks);size=new QSpinBox;size->setRange(16,4096);size->setValue(128);size->setSuffix(" MiB");form->addRow(tr("Test size"),size);offset=new QLineEdit("0");form->addRow(tr("Physical byte offset"),offset);stats=new QLabel("—");form->addRow(stats);progress=new QProgressBar;form->addRow(progress);start=new QPushButton(tr("Start"));stop=new QPushButton(tr("Stop"));stop->setEnabled(false);form->addRow(start,stop);pause=new QPushButton(tr("Pause / resume"));form->addRow(pause);connect(pause,&QPushButton::clicked,this,[this]{if(worker)worker->paused=!worker->paused.load();});log=new QPlainTextEdit;log->setReadOnly(true);layout->addWidget(log);connect(start,&QPushButton::clicked,this,&Window::launch);connect(stop,&QPushButton::clicked,this,[this]{if(worker)worker->stop=true;});}
 ~Window(){if(worker){worker->stop=true;worker->wait();}}
 void launch(){if(worker||drives->currentIndex()<0)return;auto root=drives->currentData().toString();bool physical=drives->currentData(Qt::UserRole+1).toBool();bool ok=false;auto first=offset->text().toULongLong(&ok);if(physical&&(!ok||mode->currentIndex()%2)){log->appendPlainText(tr("Physical read only; valid offset required"));return;}if(!physical&&QStorageInfo(root).bytesAvailable()<qint64(size->value()+64)*1024*1024){log->appendPlainText(tr("Insufficient free space"));return;}worker=new Worker;worker->setParent(this);worker->root=root;worker->physical=physical;worker->first=first;worker->mib=size->value();worker->block=blocks->currentData().toInt();worker->random=mode->currentIndex()>=2;worker->write=mode->currentIndex()%2;map->reset();progress->setValue(0);start->setEnabled(false);stop->setEnabled(true);connect(worker,&Worker::latency,log,&QPlainTextEdit::appendPlainText);connect(worker,&Worker::message,log,&QPlainTextEdit::appendPlainText);connect(worker,&Worker::sample,this,[this](int i,int ms,double speed,double iops,int percent){map->sample(i,ms,speed);stats->setText(QString("%1 MB/s\n%2 IOPS").arg(speed,0,'f',2).arg(iops,0,'f',0));progress->setValue(percent);});connect(worker,&QThread::finished,this,[this]{worker->deleteLater();worker=nullptr;start->setEnabled(true);stop->setEnabled(false);});worker->start();}
};
int main(int argc,char **argv){QApplication app(argc,argv);Window w;w.show();return app.exec();}
#include "main.moc"
