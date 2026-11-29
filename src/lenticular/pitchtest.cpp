#include <avryj-printshop/pitchtest.h>
#include <QPainter>
#include <QFont>
#include <QPrinter>
#include <QPageLayout>
#include <QColorSpace>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QXmlStreamReader>
#include <QMap>
#include <cmath>
#include <algorithm>
#include <stdexcept>
#include <utility>
namespace avryj_printshop {
namespace {
void require(bool v,const char *m){if(!v)throw std::runtime_error(m);}
QSize dimensions(const PitchSettings &s){
    require(s.dpiX>=72&&s.dpiX<=2400&&s.dpiY>=72&&s.dpiY<=2400,"Sampling DPI must be between 72 and 2400 per axis");
    require(std::isfinite(s.sizeMm.width())&&std::isfinite(s.sizeMm.height())&&s.sizeMm.width()>=25&&s.sizeMm.height()>=25&&s.sizeMm.width()<=1000&&s.sizeMm.height()<=1000,"Target dimensions must be 25–1000 mm per axis");
    const double w=std::round(s.sizeMm.width()*s.dpiX/25.4),h=std::round(s.sizeMm.height()*s.dpiY/25.4);
    require(w*h<=32.0*1024*1024,"Pitch target exceeds 32 megapixels (128 MiB)");return {int(w),int(h)};
}
}
QList<double> pitchCandidates(const PitchSettings &s){
    require(std::isfinite(s.start)&&std::isfinite(s.end)&&s.start>=1&&s.end<=300&&s.end>=s.start,"Pitch range must be ascending and within 1–300 LPI");
    require(s.candidates>=1&&s.candidates<=61,"Choose 1–61 candidates");
    require(s.candidates==1?s.start==s.end:s.end>s.start,"Use a single candidate for a zero-width range");
    require(s.candidates==1||(s.end-s.start)/(s.candidates-1)>=0.000001-1e-12,"Candidate spacing below six-decimal label resolution");
    QList<double> values; for(int i=0;i<s.candidates;++i) values.append(s.candidates==1?s.start:s.start+(s.end-s.start)*i/(s.candidates-1));return values;
}
PitchTarget generatePitchTarget(const PitchSettings &s){
    PitchTarget t;t.pitches=pitchCandidates(s);const auto size=dimensions(s);
    const int acrossDpi=s.horizontal?s.dpiY:s.dpiX, alongDpi=s.horizontal?s.dpiX:s.dpiY;
    const int across=s.horizontal?size.height():size.width(), along=s.horizontal?size.width():size.height();
    require(acrossDpi/s.end>=(s.color&&!s.mechanical?6.0:4.0),"Too few samples per lenticule; increase sampling DPI or reduce pitch");
    const int label=qRound(22.0*acrossDpi/25.4), gap=std::max(1,qRound(0.5*alongDpi/25.4));
    const int header=qRound(7.0*alongDpi/25.4);
    require(across-label>=acrossDpi/2,"Target too short across lenses for labels and pattern");
    require((along-header)/s.candidates>=qRound(2.0*alongDpi/25.4)+gap,"Not enough height per candidate; use fewer candidates or a larger target");
    // Generate stripes at sample centers from absolute phase, not repeated rounded periods.
    // No antialias or blended edges. Mechanical mode is a thin registration-line candidate.
    QImage image(across,along,QImage::Format_RGB32);require(!image.isNull(),"Cannot allocate pitch target");image.fill(Qt::white);
    t.patternPixels=across-label;
    const QRgb colors[]={qRgb(255,0,0),qRgb(0,170,0),qRgb(0,0,255)};
    for(int i=0;i<s.candidates;++i){
        const int top=header+(along-header)*i/s.candidates,bottom=header+(along-header)*(i+1)/s.candidates-gap;
        QRgb *row=reinterpret_cast<QRgb*>(image.scanLine(top));
        for(int x=label;x<across;++x){
            const double cycles=(x-label+0.5)*t.pitches[i]/acrossDpi;
            const double phase=cycles-std::floor(cycles);
            if(s.mechanical)row[x]=phase<t.pitches[i]/acrossDpi?(s.color?qRgb(210,0,0):qRgb(0,0,0)):qRgb(255,255,255);
            else if(s.color)row[x]=colors[std::min(2,int(phase*3))];
            else row[x]=phase<0.5?qRgb(0,0,0):qRgb(255,255,255);
        }
        if(i>0){const int previous=header+(along-header)*(i-1)/s.candidates;const auto *last=reinterpret_cast<const QRgb*>(image.constScanLine(previous));if(std::equal(row+label,row+across,last+label))++t.identicalAdjacentBands;}
        for(int y=top+1;y<bottom;++y)std::copy(row+label,row+across,reinterpret_cast<QRgb*>(image.scanLine(y))+label);
    }
    {QPainter p(&image);p.setPen(Qt::black);p.scale(acrossDpi/25.4,alongDpi/25.4);QFont f=p.font();f.setPixelSize(3);p.setFont(f);
        p.drawText(QRectF(1,0,across*25.4/acrossDpi-2,7),Qt::AlignVCenter|Qt::AlignLeft,QString("%1 pitch | %2–%3 LPI | %4 × %5 DPI").arg(s.mechanical?"Mechanical (experimental)":"Optical").arg(s.start,0,'f',6).arg(s.end,0,'f',6).arg(s.dpiX).arg(s.dpiY));
        f.setPixelSize(2);p.setFont(f);
        for(int i=0;i<s.candidates;++i){const double top=(header+(along-header)*i/s.candidates)*25.4/alongDpi;const double height=(along-header)*25.4/alongDpi/s.candidates;p.drawText(QRectF(0,top,21,height),Qt::AlignCenter,QString::number(t.pitches[i],'f',6));}
    }
    if(s.horizontal){QImage rotated(size,QImage::Format_RGB32);require(!rotated.isNull(),"Cannot allocate rotated pitch target");for(int y=0;y<along;++y){const auto *row=reinterpret_cast<const QRgb*>(image.constScanLine(y));for(int x=0;x<across;++x)reinterpret_cast<QRgb*>(rotated.scanLine(x))[along-1-y]=row[x];}image=std::move(rotated);}
    image.setDotsPerMeterX(qRound(s.dpiX/0.0254));image.setDotsPerMeterY(qRound(s.dpiY/0.0254));image.setColorSpace(QColorSpace(QColorSpace::SRgb));
    t.sizeMm={size.width()*25.4/s.dpiX,size.height()*25.4/s.dpiY};t.image=std::move(image);return t;
}
QRectF pitchPlacement(const QSizeF &s,const QRectF &printable){
    require(s.width()>0&&s.height()>0&&std::isfinite(s.width())&&std::isfinite(s.height())&&printable.isValid()&&s.width()<=printable.width()+1e-7&&s.height()<=printable.height()+1e-7,"Pitch target does not fit printable area at actual size; change target dimensions or driver paper");
    return {printable.center()-QPointF(s.width()/2,s.height()/2),s};
}
void printPitchTarget(QPrinter &printer,const PitchTarget &t){
    require(!t.image.isNull(),"Generate a pitch target first");auto layout=printer.pageLayout();layout.setUnits(QPageLayout::Millimeter);layout.setMode(QPageLayout::StandardMode);const auto r=pitchPlacement(t.sizeMm,layout.paintRect());
    require(printer.isValid()&&(printer.outputFormat()==QPrinter::PdfFormat?!printer.outputFileName().trimmed().isEmpty():!printer.printerName().trimmed().isEmpty()),"Choose a print destination");
    printer.setDocName("Avryj Printshop - pitch test");printer.setFullPage(true);QPainter p(&printer);require(p.isActive(),"Cannot start pitch print job");p.setRenderHint(QPainter::SmoothPixmapTransform,false);p.scale(printer.logicalDpiX()/25.4,printer.logicalDpiY()/25.4);p.drawImage(r,t.image);require(p.end(),"Cannot finalize pitch print");require(printer.printerState()!=QPrinter::Error&&printer.printerState()!=QPrinter::Aborted,"Print engine reported error or abort");
}
QJsonObject pitchSettingsJson(const PitchSettings &s){return {{"start",s.start},{"end",s.end},{"candidates",s.candidates},{"widthMm",s.sizeMm.width()},{"heightMm",s.sizeMm.height()},{"dpiX",s.dpiX},{"dpiY",s.dpiY},{"mechanical",s.mechanical},{"color",s.color},{"horizontal",s.horizontal}};}
PitchSettings pitchSettingsFromJson(const QJsonObject &o){
    for(const auto *k:{"start","end","candidates","widthMm","heightMm","dpiX","dpiY"})require(o.value(k).isDouble(),"Invalid saved pitch settings");
    for(const auto *k:{"mechanical","color","horizontal"})require(o.value(k).isBool(),"Invalid saved pitch settings");
    PitchSettings s;s.start=o.value("start").toDouble();s.end=o.value("end").toDouble();s.candidates=o.value("candidates").toInt(-1);s.sizeMm={o.value("widthMm").toDouble(),o.value("heightMm").toDouble()};s.dpiX=o.value("dpiX").toInt(-1);s.dpiY=o.value("dpiY").toInt(-1);s.mechanical=o.value("mechanical").toBool();s.color=o.value("color").toBool();s.horizontal=o.value("horizontal").toBool();pitchCandidates(s);dimensions(s);return s;
}
LentigramInfo inspectLentigram(const QString &path){
    QFile f(path);require(f.open(QIODevice::ReadOnly)&&f.size()<=1024*1024,"Cannot read Lentigram XML or exceeds 1 MiB limit");QXmlStreamReader xml(f.readAll());LentigramInfo info;QStringList stack;QString value,enabled;bool root=false;int nodes=0;QJsonObject *section=nullptr;
    const QStringList fields{"type","startPitch","endPitch","horizontalResolution","verticalResolution","width","height","lensOrientation","opticalPitch","mechanicalPitch","marginWidth","marginHeight","marginsPosition"};
    while(!xml.atEnd()){
        auto token=xml.readNext();require(token!=QXmlStreamReader::DTD&&token!=QXmlStreamReader::EntityReference,"DTD and entities are not allowed in Lentigram inspection");
        if(token==QXmlStreamReader::StartElement){require(++nodes<=10000&&stack.size()<32,"Lentigram XML nesting/node limit exceeded");stack<<xml.name().toString();if(stack.size()==1){require(stack.first()=="project","Not a Lentigram project root");root=true;}value.clear();if(stack.last()=="file")enabled=xml.attributes().value("enabled").toString();}
        else if(token==QXmlStreamReader::Characters){if(!stack.isEmpty()){value+=xml.text().toString();require(value.size()<=65536,"Lentigram text limit exceeded");}}
        else if(token==QXmlStreamReader::EndElement){
            if(stack.size()==3&&fields.contains(stack.last())){section=stack[1]=="opticalPitchTest"?&info.optical:stack[1]=="mechanicalPitchTest"?&info.mechanical:stack[1]=="print"?&info.print:nullptr;if(section)section->insert(stack.last(),value.trimmed());}
            if(stack.join('/')=="project/print/image/files/file"||stack.join('/')=="project/simulation/inputImageFileName"){
                const auto ref=value.trimmed();const QDir dir(QFileInfo(path).absolutePath());const auto cleaned=QDir::cleanPath(ref);QString state="not checked (external or unsafe reference)";
                if(!ref.isEmpty()&&!QDir::isAbsolutePath(ref)&&!ref.contains('\\')&&!ref.contains(':')&&cleaned!=".."&&!cleaned.startsWith("../")){
                    const QFileInfo asset(dir.filePath(cleaned));const auto canonical=asset.canonicalFilePath();const auto base=QFileInfo(dir.absolutePath()).canonicalFilePath();if(canonical.isEmpty())state="missing";else if(!base.isEmpty()&&canonical.startsWith(base+"/",Qt::CaseSensitive)&&asset.isFile())state="present";}
                info.assets<<QString("%1 [%2; %3]").arg(ref,stack.last()=="file"?"enabled="+enabled:QString("simulation"),state);
            }
            if(!stack.isEmpty())stack.removeLast();value.clear();
        }
    }
    require(root&&!xml.hasError(),"Invalid Lentigram XML");QStringList lines{"Read-only Lentigram project (observed schema; no interlacing)"};for(const auto &entry:{std::pair<QString,QJsonObject>{"Optical test",info.optical},{"Mechanical test",info.mechanical},{"Print settings",info.print}}){lines<<"\n"+entry.first;for(auto it=entry.second.begin();it!=entry.second.end();++it)lines<<it.key()+": "+it.value().toString();}lines<<"\nLinked assets (not decoded)"<<info.assets;info.report=lines.join('\n');return info;
}
PitchSettings settingsFromLentigram(const LentigramInfo &info,bool mechanical){
    const auto o=mechanical?info.mechanical:info.optical;auto number=[&](const char *k){bool ok=false;const double n=o.value(k).toString().toDouble(&ok);require(ok&&std::isfinite(n),"Missing or invalid Lentigram test setting");return n;};
    PitchSettings s;s.mechanical=mechanical;s.color=o.value("type").toString()=="COLOR";s.start=number("startPitch");s.end=number("endPitch");s.candidates=s.start==s.end?1:11;s.sizeMm={number("width")*25.4,number("height")*25.4};const double dx=number("horizontalResolution"),dy=number("verticalResolution");require(dx>=72&&dx<=2400&&dy>=72&&dy<=2400&&std::floor(dx)==dx&&std::floor(dy)==dy,"Unsupported Lentigram resolution");s.dpiX=int(dx);s.dpiY=int(dy);s.horizontal=info.print.value("lensOrientation").toString()=="HORIZONTAL";pitchCandidates(s);dimensions(s);return s;
}
}
