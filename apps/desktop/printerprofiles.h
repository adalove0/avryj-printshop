#pragma once
#include <avryj-printshop/printlayout.h>
#include <QSettings>
#include <QVariantMap>
#include <QList>
#include <QStringList>
#include <cmath>

namespace desktop {
// Application-side placement presets, not serialized printer-driver state.
struct PrinterProfile {
    QString name;
    avryj_printshop::OutputArea area=avryj_printshop::OutputArea::Canvas;
    avryj_printshop::PrintPlacement placement;
    QString driverNotes;
};
inline bool validProfile(const PrinterProfile &p) {
    using namespace avryj_printshop;
    const auto x=p.placement.offsetMm.x(),y=p.placement.offsetMm.y();
    return !p.name.trimmed().isEmpty() && p.name.size()<=120 && p.driverNotes.size()<=4096 &&
        (p.area==OutputArea::Canvas || p.area==OutputArea::Paper) &&
        (p.placement.anchor==PrintAnchor::CenterPrintable || p.placement.anchor==PrintAnchor::TopLeftPrintable || p.placement.anchor==PrintAnchor::Custom) &&
        std::isfinite(x)&&std::isfinite(y)&&std::abs(x)<=5000&&std::abs(y)<=5000 && std::isfinite(p.placement.scale) && p.placement.scale>0 && p.placement.scale<=100;
}
inline QList<PrinterProfile> readPrinterProfiles(QSettings &settings) {
    using namespace avryj_printshop;
    QList<PrinterProfile> profiles;
    const auto entries=settings.value("printing/profilesV1").toList();
    for(const auto &entry:entries) {
        if(profiles.size()>=128)break;
        const auto m=entry.toMap();bool aok=false,bok=false,xok=false,yok=false;
        const int area=m.value("area").toInt(&aok),anchor=m.value("anchor").toInt(&bok);
        const double x=m.value("xMm").toDouble(&xok),y=m.value("yMm").toDouble(&yok);
        bool scaleOk=false;const double scale=m.value("scale",1.0).toDouble(&scaleOk);
        if(!scaleOk)continue;
        if(!aok||!bok||!xok||!yok||area<0||area>1||anchor<0||anchor>2)continue;
        PrinterProfile p{m.value("name").toString().trimmed(),area==0?OutputArea::Canvas:OutputArea::Paper,
            {anchor==0?PrintAnchor::CenterPrintable:anchor==1?PrintAnchor::TopLeftPrintable:PrintAnchor::Custom,{x,y},scale},m.value("driverNotes").toString()};
        if(!validProfile(p))continue;
        bool duplicate=false;for(const auto &existing:profiles)if(existing.name==p.name)duplicate=true;
        if(!duplicate)profiles.append(p);
    }
    return profiles;
}
inline bool writePrinterProfiles(QSettings &settings,const QList<PrinterProfile> &profiles) {
    using namespace avryj_printshop;
    if(profiles.size()>128)return false;
    QVariantList entries;QStringList names;
    for(const auto &p:profiles) {
        if(!validProfile(p)||p.name!=p.name.trimmed()||names.contains(p.name))return false;
        names<<p.name;
        entries.append(QVariantMap{{"name",p.name},{"area",p.area==OutputArea::Canvas?0:1},
            {"anchor",p.placement.anchor==PrintAnchor::CenterPrintable?0:p.placement.anchor==PrintAnchor::TopLeftPrintable?1:2},
            {"xMm",p.placement.offsetMm.x()},{"yMm",p.placement.offsetMm.y()},{"driverNotes",p.driverNotes},{"scale",p.placement.scale}});
    }
    settings.setValue("printing/profilesV1",entries);settings.sync();return settings.status()==QSettings::NoError;
}
}
