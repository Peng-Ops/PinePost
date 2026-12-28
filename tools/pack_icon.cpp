#include <QImage>
#include <QBuffer>
#include <QDataStream>
#include <QFile>
#include <QPainter>
#include <array>
#include <vector>

// Windows resource packing. The source is the character's portrait in the art preview.
int main(int argc,char **argv) {
    if(argc!=3)return 1;
    QImage sheet(QString::fromLocal8Bit(argv[1]));
    if(sheet.isNull())return 2;
    const auto tile=sheet;
    const std::array<int,7> sizes{16,24,32,48,64,128,256};
    std::vector<QByteArray> blobs;
    QFile out(QString::fromLocal8Bit(argv[2]));
    if(!out.open(QIODevice::WriteOnly))return 3;
    QDataStream io(&out);io.setByteOrder(QDataStream::LittleEndian);
    io<<quint16(0)<<quint16(1)<<quint16(sizes.size());
    int offset=6+16*int(sizes.size());
    for(auto size:sizes){
        QImage icon=tile.scaled(size,size,Qt::KeepAspectRatio,size<40?Qt::SmoothTransformation:Qt::FastTransformation);
        QBuffer buffer;buffer.open(QIODevice::WriteOnly);
        if(!icon.save(&buffer,"PNG"))return 4;
        blobs.push_back(buffer.data());int bytes=int(blobs.back().size());
        io<<quint8(size%256)<<quint8(size%256)<<quint16(0)<<quint16(1)<<quint16(32)<<quint32(bytes)<<quint32(offset);
        offset+=bytes;
    }
    for(auto &data:blobs)out.write(data);
}
