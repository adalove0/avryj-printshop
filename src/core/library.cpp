#include <QString>
#include <gsf/gsf.h>

namespace avryj_printshop {

QString libraryVersion()
{
    return QStringLiteral("0.1.0");
}

void initialize()
{
    gsf_init();
}

} // namespace avryj_printshop
