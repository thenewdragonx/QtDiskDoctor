#pragma once
#include <QtCore>
#include "native.hpp"
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winioctl.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <cstdlib>
#ifdef Q_OS_LINUX
#include <linux/fs.h>
#else
#include <sys/disk.h>
#endif
#endif
struct Physical {
 QString path; quint64 capacity=0; unsigned sector=0, physicalSector=0; void *buffer=nullptr; unsigned bufferSize=0;
#ifdef Q_OS_WIN
 HANDLE fd=INVALID_HANDLE_VALUE;
#else
 int fd=-1;
#endif
 Physical()=default; Physical(const Physical&)=delete; Physical& operator=(const Physical&)=delete;
 ~Physical(){
#ifdef Q_OS_WIN
 if(buffer) VirtualFree(buffer,0,MEM_RELEASE);
 if(fd!=INVALID_HANDLE_VALUE) CloseHandle(fd);
#else
 free(buffer);
 if(fd>=0) ::close(fd);
#endif
 }
 bool open(const QString &p){path=p;
#ifdef Q_OS_WIN
 fd=CreateFileW(reinterpret_cast<LPCWSTR>(p.utf16()),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_NO_BUFFERING,nullptr); if(fd==INVALID_HANDLE_VALUE)return false;
 DISK_GEOMETRY_EX g{}; DWORD n=0; if(!DeviceIoControl(fd,IOCTL_DISK_GET_DRIVE_GEOMETRY_EX,nullptr,0,&g,sizeof(g),&n,nullptr))return false; capacity=g.DiskSize.QuadPart;sector=g.Geometry.BytesPerSector; STORAGE_PROPERTY_QUERY query{};query.PropertyId=StorageAccessAlignmentProperty;query.QueryType=PropertyStandardQuery; STORAGE_ACCESS_ALIGNMENT_DESCRIPTOR alignment{};if(DeviceIoControl(fd,IOCTL_STORAGE_QUERY_PROPERTY,&query,sizeof(query),&alignment,sizeof(alignment),&n,nullptr))physicalSector=alignment.BytesPerPhysicalSector;
#else
 fd=::open(QFile::encodeName(p).constData(),O_RDONLY
#ifdef Q_OS_LINUX
 |O_DIRECT
#endif
 );if(fd<0)return false;
#ifdef Q_OS_LINUX
 if(ioctl(fd,BLKGETSIZE64,&capacity)<0||ioctl(fd,BLKSSZGET,&sector)<0)return false;
 if(ioctl(fd,BLKPBSZGET,&physicalSector)<0)physicalSector=0;
#else
 uint64_t count=0;if(fcntl(fd,F_NOCACHE,1)<0||ioctl(fd,DKIOCGETBLOCKSIZE,&sector)<0||ioctl(fd,DKIOCGETBLOCKCOUNT,&count)<0||!sector||count>UINT64_MAX/sector)return false;capacity=count*sector;
#endif
#endif
 return capacity>0&&sector>0;
 }
 bool read(quint64 offset,unsigned length){if(!disk::validRange(capacity,offset,length,sector)||offset>INT64_MAX)return false;
#ifdef Q_OS_WIN
 if(bufferSize<length){if(buffer)VirtualFree(buffer,0,MEM_RELEASE);buffer=VirtualAlloc(nullptr,length,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);bufferSize=buffer?length:0;}if(!buffer)return false; LARGE_INTEGER pos;pos.QuadPart=offset;DWORD n=0;bool ok=SetFilePointerEx(fd,pos,nullptr,FILE_BEGIN)&&ReadFile(fd,buffer,length,&n,nullptr)&&n==length;return ok;
#else
 if(bufferSize<length){free(buffer);buffer=nullptr;bufferSize=0;if(posix_memalign(&buffer,qMax(4096u,qMax(sector,physicalSector)),length))return false;bufferSize=length;}auto n=pread(fd,buffer,length,static_cast<off_t>(offset));return n>=0&&static_cast<unsigned long long>(n)==length;
#endif
 }
 static QStringList candidates(){QStringList out;
#ifdef Q_OS_WIN
 for(int i=0;i<64;++i){QString p=QStringLiteral("\\\\.\\PhysicalDrive%1").arg(i); Physical d;if(d.open(p))out<<p;}
#elif defined(Q_OS_LINUX)
 QDir dir("/sys/block");for(auto s:dir.entryList(QDir::Dirs|QDir::NoDotAndDotDot))if(!s.startsWith("loop")&&!s.startsWith("ram"))out<<"/dev/"+s;
#else
 QDir dir("/dev");for(auto s:dir.entryList({"rdisk*"},QDir::System|QDir::Files))if(QRegularExpression("^rdisk[0-9]+$").match(s).hasMatch())out<<"/dev/"+s;
#endif
 return out;}
};
